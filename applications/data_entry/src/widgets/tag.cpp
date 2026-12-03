#include "tag.hpp"

#include "remove_button.hpp"

#include <QApplication>
#include <QByteArray>
#include <QColor>
#include <QDrag>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMimeData>
#include <QMouseEvent>
#include <QObject>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QRectF>
#include <QSize>
#include <QSizePolicy>
#include <QString>
#include <QToolButton>
#include <QWidget>
#include <Qt>
#include <QtTypes>
#include <functional>
#include <utility>

namespace {

// As wide as the label with the same text, so that nothing moves when one takes the place of the
// other: closing the editor within a click on something beside it would take it away from under
// the mouse, and the click would be lost.
class TextEditor : public QLineEdit {
public:
	explicit TextEditor(const QLabel& aLabel)
		: myLabel(aLabel) {}

	[[nodiscard]] QSize sizeHint() const override {
		return {myLabel.sizeHint().width(), QLineEdit::sizeHint().height()};
	}
	// A text longer than the field is scrolled.
	[[nodiscard]] QSize minimumSizeHint() const override {
		return {1, QLineEdit::minimumSizeHint().height()};
	}

private:
	const QLabel& myLabel;
};

} // namespace

Tag::Tag(const QString& aText, Actions aActions)
	: myActions(std::move(aActions))
	, myText(aText)
	, myLabel(new QLabel(aText))
	, myEditor(new TextEditor(*myLabel))
	, myRemoveButton(NewRemoveButton(this)) {
	setForegroundRole(QPalette::ButtonText);
	// Entered texts are never formatted, e.g. one that looks like HTML.
	myLabel->setTextFormat(Qt::PlainText);
	// The whole tag is dragged and double clicked.
	myLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
	// A text longer than the field is cut off.
	myLabel->setMinimumWidth(1);
	// The space the editor needs around its text, and for the cursor.
	constexpr int leftMargin = 2;
	constexpr int rightMargin = 4;
	myLabel->setContentsMargins(leftMargin, 0, rightMargin, 0);
	myEditor->hide();
	myEditor->setFrame(false);
	myEditor->installEventFilter(this);
	auto* layout = new QHBoxLayout(this);
	constexpr int margin = 2;
	// Leaves the outline visible.
	layout->setContentsMargins(margin, 1, 1, 1);
	layout->setSpacing(margin);
	layout->addWidget(myLabel);
	layout->addWidget(myEditor);
	layout->addWidget(myRemoveButton);
	// Fills the tag, so that the height of the tag alone decides.
	for (QWidget* part : {static_cast<QWidget*>(myEditor), static_cast<QWidget*>(myRemoveButton)}) {
		part->setMinimumHeight(0);
		part->setSizePolicy(part->sizePolicy().horizontalPolicy(), QSizePolicy::Ignored);
	}
	myEditor->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Ignored);
	connect(myEditor, &QLineEdit::textChanged, this, [this](const QString& aNewText) {
		myLabel->setText(aNewText);
		myEditor->updateGeometry();
	});
	connect(myEditor, &QLineEdit::editingFinished, this, [this] { CommitPendingInput(); });
	connect(myRemoveButton, &QToolButton::clicked, this, [this] { myActions.onRemove(this); });
}

void
Tag::CommitPendingInput() {
	if (!myIsEditing) {
		return;
	}
	const QString text = myEditor->text();
	// Only the × removes a tag, so an empty text keeps the old one.
	const bool isChanged = !text.isEmpty() && text != myText;
	if (isChanged) {
		myText = text;
	}
	PrivStopEditing();
	if (isChanged) {
		myActions.onChange(this, text);
	}
}

QWidget*
Tag::Editor() {
	return myEditor;
}

QWidget*
Tag::RemoveButton() {
	return myRemoveButton;
}

QString
Tag::MimeType() {
	return QStringLiteral("application/x-family-tree-tag");
}

// Draws the outline itself, as some styles draw none around a frame, and the tags then look like
// one text.
void
Tag::paintEvent(QPaintEvent* /*aEvent*/) {
	constexpr float outlineOpacity = 0.4F;
	constexpr qreal radius = 4;
	constexpr qreal halfALine = 0.5;
	QColor outline = palette().color(QPalette::ButtonText);
	outline.setAlphaF(outlineOpacity);
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(outline);
	painter.setBrush(palette().color(QPalette::Button));
	painter.drawRoundedRect(
		QRectF(rect()).adjusted(halfALine, halfALine, -halfALine, -halfALine),
		radius,
		radius);
}

void
Tag::mousePressEvent(QMouseEvent* aEvent) {
	myPressedAt = aEvent->position().toPoint();
}

void
Tag::mouseMoveEvent(QMouseEvent* aEvent) {
	const bool isPressed = aEvent->buttons().testFlag(Qt::LeftButton);
	const int distance = (aEvent->position().toPoint() - myPressedAt).manhattanLength();
	if (!isPressed || distance < QApplication::startDragDistance()) {
		return;
	}
	// Both belong to Qt, which deletes them after the drag.
	auto* drag = new QDrag(this);
	auto* data = new QMimeData;
	data->setData(MimeType(), QByteArray());
	drag->setMimeData(data);
	drag->setPixmap(grab());
	drag->exec(Qt::MoveAction);
}

void
Tag::mouseDoubleClickEvent(QMouseEvent* aEvent) {
	if (myIsEditing || aEvent->button() != Qt::LeftButton) {
		return;
	}
	myIsEditing = true;
	myEditor->setText(myText);
	myLabel->hide();
	myEditor->show();
	myEditor->selectAll();
	myEditor->setFocus();
}

bool
Tag::eventFilter(QObject* aObject, QEvent* aEvent) {
	if (aEvent->type() == QEvent::KeyPress) {
		const auto* key = dynamic_cast<QKeyEvent*>(aEvent);
		if (key != nullptr && key->key() == Qt::Key_Escape) {
			PrivStopEditing();
			return true;
		}
	}
	return QFrame::eventFilter(aObject, aEvent);
}

void
Tag::PrivStopEditing() {
	// Before the editor loses the focus, which finishes editing again.
	myIsEditing = false;
	// Otherwise hiding it would move the focus on to the ×, which Space presses. The focus of the
	// window, as the editor also keeps it while another window is in use.
	if (window()->focusWidget() == myEditor) {
		myActions.onGiveUpFocus();
	}
	myEditor->hide();
	myLabel->setText(myText);
	myLabel->show();
}
