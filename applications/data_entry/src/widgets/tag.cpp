#include "tag.hpp"

#include "remove_button.hpp"

#include <QApplication>
#include <QByteArray>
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
#include <QString>
#include <QToolButton>
#include <QWidget>
#include <Qt>
#include <functional>
#include <utility>

Tag::Tag(
	const QString& aText,
	std::function<void(Tag*, const QString&)> aOnChange,
	std::function<void(Tag*)> aOnRemove)
	: myOnChange(std::move(aOnChange))
	, myLabel(new QLabel(aText))
	, myEditor(new QLineEdit)
	, myRemoveButton(NewRemoveButton(this)) {
	setFrameShape(QFrame::StyledPanel);
	setFrameShadow(QFrame::Raised);
	setAutoFillBackground(true);
	// Entered texts are never formatted, e.g. one that looks like HTML.
	myLabel->setTextFormat(Qt::PlainText);
	// The whole tag is dragged and double clicked.
	myLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
	// A text longer than the field is cut off.
	myLabel->setMinimumWidth(1);
	myEditor->hide();
	myEditor->installEventFilter(this);
	auto* layout = new QHBoxLayout(this);
	constexpr int margin = 2;
	layout->setContentsMargins(margin * 2, 0, 0, 0);
	layout->setSpacing(margin);
	layout->addWidget(myLabel);
	layout->addWidget(myEditor);
	layout->addWidget(myRemoveButton);
	connect(myEditor, &QLineEdit::editingFinished, this, [this] { CommitPendingInput(); });
	connect(myRemoveButton, &QToolButton::clicked, this, [this, onRemove = std::move(aOnRemove)] {
		onRemove(this);
	});
}

void
Tag::CommitPendingInput() {
	if (!myIsEditing) {
		return;
	}
	const QString text = myEditor->text();
	PrivStopEditing();
	// Only the × removes a tag, so an empty text keeps the old one.
	if (text.isEmpty() || text == myLabel->text()) {
		return;
	}
	myLabel->setText(text);
	myOnChange(this, text);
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

void
Tag::mousePressEvent(QMouseEvent* aEvent) {
	myPressedAt = aEvent->position().toPoint();
}

void
Tag::mouseMoveEvent(QMouseEvent* aEvent) {
	const bool isPressed = (aEvent->buttons() & Qt::LeftButton) != 0;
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
Tag::mouseDoubleClickEvent(QMouseEvent* /*aEvent*/) {
	myIsEditing = true;
	myEditor->setText(myLabel->text());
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
	// Before hiding the editor, which takes the focus from it and so finishes editing again.
	myIsEditing = false;
	myEditor->hide();
	myLabel->show();
}
