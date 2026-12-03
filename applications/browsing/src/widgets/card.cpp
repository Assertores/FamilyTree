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
#include <QPointF>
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

QSize
CardSize(const CardContent& aContent, const QFontMetrics& aMetrics) {
	const QStringList events = PrivEvents(aContent);
	int width = aMetrics.horizontalAdvance(CardTexts::FirstLine(aContent));
	for (const QString& line : events) {
		width = std::max(width, aMetrics.horizontalAdvance(line));
	}
	const int lines = 1 + static_cast<int>(events.size());
	// One more, as the width of a text is rounded.
	return {width + (2 * thePadding) + 1, (lines * aMetrics.lineSpacing()) + (2 * thePadding)};
}

void
PaintCard(
	QPainter& aPainter,
	const QRectF& aPlace,
	const CardContent& aContent,
	const QPalette& aPalette,
	const QFontMetrics& aMetrics,
	const CardLook& aLook) {
	constexpr float highlightPart = 0.3F;
	constexpr float hoverPart = 0.12F;
	constexpr float outlinePart = 0.4F;
	constexpr float greyPart = 0.6F;
	constexpr qreal radius = 4;
	constexpr qreal thick = 2;
	const QColor text = aPalette.color(QPalette::ButtonText);
	const QColor button = aPalette.color(QPalette::Button);
	const QColor highlight = aPalette.color(QPalette::Highlight);
	// Faint, so that the text stays readable on it.
	QColor background = button;
	if (aLook.isHighlighted) {
		background = Mixed(highlight, button, highlightPart);
	} else if (aLook.isHovered) {
		background = Mixed(highlight, button, hoverPart);
	}
	// Draws the outline itself, as some styles draw none.
	const QPen outline(
		aLook.isHighlighted ? highlight : Mixed(text, button, outlinePart),
		aLook.isHighlighted ? thick : 1);
	aPainter.save();
	aPainter.setRenderHint(QPainter::Antialiasing);
	aPainter.setPen(outline);
	aPainter.setBrush(background);
	const qreal inset = outline.widthF() / 2;
	aPainter.drawRoundedRect(aPlace.adjusted(inset, inset, -inset, -inset), radius, radius);

	// Unlike the highlight, so that it is not taken for the selection.
	if (aLook.showsFocus) {
		constexpr qreal focusInset = 3.5;
		aPainter.setPen(QPen(text, 1, Qt::DotLine));
		aPainter.setBrush(Qt::NoBrush);
		aPainter.drawRoundedRect(
			aPlace.adjusted(focusInset, focusInset, -focusInset, -focusInset),
			radius,
			radius);
	}

	// Drawn as it is, so that no text is formatted.
	QPointF start(aPlace.left() + thePadding, aPlace.top() + thePadding + aMetrics.ascent());
	aPainter.setPen(text);
	if (aContent.name.empty()) {
		const QString unknown = CardTexts::UnknownName();
		aPainter.setPen(Mixed(text, background, greyPart));
		aPainter.drawText(start, unknown);
		aPainter.setPen(text);
		const QPointF rest(start.x() + aMetrics.horizontalAdvance(unknown), start.y());
		aPainter.drawText(rest, CardTexts::FirstLine(aContent).mid(unknown.size()));
	} else {
		aPainter.drawText(start, CardTexts::FirstLine(aContent));
	}
	for (const QString& event : PrivEvents(aContent)) {
		start.ry() += aMetrics.lineSpacing();
		aPainter.drawText(start, event);
	}
	aPainter.restore();
}

Card::Card(const CardContent& aContent, QWidget* aParent)
	: QAbstractButton(aParent)
	, myContent(aContent) {
	setFocusPolicy(Qt::StrongFocus);
	setCursor(Qt::PointingHandCursor);
	// For a screen reader, as everything is drawn.
	QStringList lines{CardTexts::FirstLine(aContent)};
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
	return CardSize(myContent, fontMetrics());
}

QSize
Card::minimumSizeHint() const {
	return sizeHint();
}

void
Card::paintEvent(QPaintEvent* /*aEvent*/) {
	CardLook look;
	look.isHighlighted = myIsHighlighted;
	look.isHovered = underMouse() || isDown();
	// Only for the keyboard, as a card keeps the focus of a click, also when another Person is
	// selected elsewhere.
	look.showsFocus = hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange);
	QPainter painter(this);
	PaintCard(painter, QRectF(rect()), myContent, palette(), fontMetrics(), look);
}

void
Card::keyPressEvent(QKeyEvent* aEvent) {
	if (aEvent->key() == Qt::Key_Return || aEvent->key() == Qt::Key_Enter) {
		click();
		return;
	}
	QAbstractButton::keyPressEvent(aEvent);
}
