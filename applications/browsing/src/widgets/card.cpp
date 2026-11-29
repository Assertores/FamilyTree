#include "card.hpp"

#include "card_content.hpp"
#include "colors.hpp"
#include "person.hpp"
#include "qt_conversions.hpp"

#include <QAbstractButton>
#include <QColor>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QPoint>
#include <QRectF>
#include <QSize>
#include <QString>
#include <QWidget>
#include <Qt>
#include <QtContainerFwd>
#include <QtTypes>
#include <algorithm>

namespace {

constexpr int thePadding = 8;

// The lines under the name.
QStringList
PrivEvents(const CardContent& aContent) {
	QStringList lines;
	for (const QString& line : {ToQtText(aContent.birth), ToQtText(aContent.death)}) {
		if (!line.isEmpty()) {
			lines.append(line);
		}
	}
	return lines;
}

} // namespace

Card::Card(const CardContent& aContent, QWidget* aParent)
	: QAbstractButton(aParent)
	, myContent(aContent) {
	setFocusPolicy(Qt::StrongFocus);
	setCursor(Qt::PointingHandCursor);
	// For a screen reader, as everything is drawn.
	QStringList lines{CardTexts::Name(aContent)};
	lines.append(PrivEvents(aContent));
	setAccessibleName(lines.join(QStringLiteral("\n")));
}

PersonId
Card::ShownPerson() const {
	return myContent.person;
}

void
Card::Highlight(bool aIsHighlighted) {
	if (myIsHighlighted != aIsHighlighted) {
		myIsHighlighted = aIsHighlighted;
		update();
	}
}

bool
Card::IsHighlighted() const {
	return myIsHighlighted;
}

QSize
Card::sizeHint() const {
	const QFontMetrics metrics = fontMetrics();
	const QStringList events = PrivEvents(myContent);
	int width = metrics.horizontalAdvance(CardTexts::Name(myContent));
	for (const QString& line : events) {
		width = std::max(width, metrics.horizontalAdvance(line));
	}
	const int lines = 1 + static_cast<int>(events.size());
	// One more, as the width of a text is rounded.
	return {width + (2 * thePadding) + 1, (lines * metrics.lineSpacing()) + (2 * thePadding)};
}

QSize
Card::minimumSizeHint() const {
	return sizeHint();
}

void
Card::paintEvent(QPaintEvent* /*aEvent*/) {
	constexpr float highlightPart = 0.3F;
	constexpr float hoverPart = 0.12F;
	constexpr float outlinePart = 0.4F;
	constexpr float greyPart = 0.6F;
	constexpr qreal radius = 4;
	constexpr qreal thick = 2;
	const QColor text = palette().color(QPalette::ButtonText);
	const QColor button = palette().color(QPalette::Button);
	const QColor highlight = palette().color(QPalette::Highlight);
	// Faint, so that the text stays readable on it.
	QColor background = button;
	if (myIsHighlighted) {
		background = Mixed(highlight, button, highlightPart);
	} else if (underMouse() || isDown()) {
		background = Mixed(highlight, button, hoverPart);
	}
	// Draws the outline itself, as some styles draw none.
	const QPen outline(
		myIsHighlighted ? highlight : Mixed(text, button, outlinePart),
		myIsHighlighted ? thick : 1);
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(outline);
	painter.setBrush(background);
	const qreal inset = outline.widthF() / 2;
	painter.drawRoundedRect(QRectF(rect()).adjusted(inset, inset, -inset, -inset), radius, radius);

	// Unlike the highlight, so that it is not taken for the selection. Only for the keyboard, as a
	// card keeps the focus of a click, also when another Person is selected elsewhere.
	if (hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange)) {
		constexpr qreal focusInset = 3.5;
		painter.setPen(QPen(text, 1, Qt::DotLine));
		painter.setBrush(Qt::NoBrush);
		painter.drawRoundedRect(
			QRectF(rect()).adjusted(focusInset, focusInset, -focusInset, -focusInset),
			radius,
			radius);
	}

	// Drawn as it is, so that no text is formatted.
	QPoint start(thePadding, thePadding + fontMetrics().ascent());
	painter.setPen(text);
	if (myContent.name.empty()) {
		const QString unknown = CardTexts::UnknownName();
		painter.setPen(Mixed(text, background, greyPart));
		painter.drawText(start, unknown);
		painter.setPen(text);
		const QPoint rest(start.x() + fontMetrics().horizontalAdvance(unknown), start.y());
		painter.drawText(rest, CardTexts::Name(myContent).mid(unknown.size()));
	} else {
		painter.drawText(start, CardTexts::Name(myContent));
	}
	for (const QString& event : PrivEvents(myContent)) {
		start.ry() += fontMetrics().lineSpacing();
		painter.drawText(start, event);
	}
}

void
Card::keyPressEvent(QKeyEvent* aEvent) {
	if (aEvent->key() == Qt::Key_Return || aEvent->key() == Qt::Key_Enter) {
		click();
		return;
	}
	QAbstractButton::keyPressEvent(aEvent);
}
