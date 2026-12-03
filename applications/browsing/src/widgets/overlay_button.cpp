#include "overlay_button.hpp"

#include "colors.hpp"

#include <QAbstractButton>
#include <QColor>
#include <QFont>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QRect>
#include <QSize>
#include <QString>
#include <QWidget>
#include <Qt>
#include <QtTypes>

OverlayButton::OverlayButton(const QString& aSign, QWidget* aParent)
	: QAbstractButton(aParent) {
	setText(aSign);
	setFocusPolicy(Qt::StrongFocus);
	setCursor(Qt::PointingHandCursor);
	QFont larger = font();
	constexpr qreal scale = 1.6;
	larger.setPointSizeF(larger.pointSizeF() * scale);
	setFont(larger);
}

void
OverlayButton::Reveal(bool aIsRevealed) {
	if (myIsRevealed != aIsRevealed) {
		myIsRevealed = aIsRevealed;
		update();
	}
}

bool
OverlayButton::IsRevealed() const {
	return myIsRevealed;
}

QSize
OverlayButton::sizeHint() const {
	constexpr int padding = 8;
	return {fontMetrics().horizontalAdvance(text()) + (2 * padding), fontMetrics().height()};
}

void
OverlayButton::paintEvent(QPaintEvent* /*aEvent*/) {
	if (!myIsRevealed) {
		return;
	}
	constexpr float hoverPart = 0.3F;
	constexpr int halfTransparent = 160;
	const QPalette& colors = palette();
	QColor background = colors.color(QPalette::Button);
	if (underMouse() || isDown()) {
		background = Mixed(colors.color(QPalette::Highlight), background, hoverPart);
	}
	background.setAlpha(halfTransparent);
	QPainter painter(this);
	painter.fillRect(rect(), background);
	painter.setPen(colors.color(QPalette::ButtonText));
	painter.drawText(rect(), Qt::AlignCenter, text());
	if (hasFocus()) {
		constexpr int focusInset = 2;
		painter.setPen(QPen(colors.color(QPalette::ButtonText), 1, Qt::DotLine));
		painter.drawRect(rect().adjusted(focusInset, focusInset, -focusInset - 1, -focusInset - 1));
	}
}
