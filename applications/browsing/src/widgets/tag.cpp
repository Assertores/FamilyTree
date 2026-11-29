#include "tag.hpp"

#include "colors.hpp"
#include "remove_button.hpp"

#include <QColor>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QRectF>
#include <QSizePolicy>
#include <QString>
#include <QToolButton>
#include <Qt>
#include <QtTypes>
#include <functional>
#include <utility>

Tag::Tag(const QString& aText, std::function<void(Tag*)> aOnRemove)
	: myText(aText)
	, myOnRemove(std::move(aOnRemove)) {
	setForegroundRole(QPalette::ButtonText);
	auto* label = new QLabel(aText);
	// Entered texts are never formatted, e.g. one that looks like HTML.
	label->setTextFormat(Qt::PlainText);
	// A text longer than the field is cut off.
	label->setMinimumWidth(1);
	QToolButton* remove = NewRemoveButton(this);
	// Fills the tag, so that the height of the tag alone decides.
	remove->setMinimumHeight(0);
	remove->setSizePolicy(remove->sizePolicy().horizontalPolicy(), QSizePolicy::Ignored);
	auto* layout = new QHBoxLayout(this);
	constexpr int margin = 4;
	// Leaves the outline visible.
	layout->setContentsMargins(margin, 1, 1, 1);
	layout->setSpacing(2);
	layout->addWidget(label);
	layout->addWidget(remove);
	connect(remove, &QToolButton::clicked, this, [this] { myOnRemove(this); });
}

QString
Tag::Text() const {
	return myText;
}

// Draws the outline itself, as some styles draw none around a frame, and the tags then look like
// one text.
void
Tag::paintEvent(QPaintEvent* /*aEvent*/) {
	constexpr float outlinePart = 0.4F;
	constexpr qreal radius = 4;
	constexpr qreal halfALine = 0.5;
	const QColor text = palette().color(QPalette::ButtonText);
	const QColor button = palette().color(QPalette::Button);
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(Mixed(text, button, outlinePart));
	painter.setBrush(button);
	painter.drawRoundedRect(
		QRectF(rect()).adjusted(halfALine, halfALine, -halfALine, -halfALine),
		radius,
		radius);
}
