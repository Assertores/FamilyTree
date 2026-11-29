#include "relations_canvas.hpp"

#include "colors.hpp"
#include "relations_layout.hpp"

#include <QColor>
#include <QLineF>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QPointF>
#include <QPolygonF>
#include <QRectF>
#include <QResizeEvent>
#include <QSize>
#include <QWidget>
#include <QtTypes>
#include <algorithm>
#include <cmath>
#include <vector>

namespace {

// Between the outermost part and the edge.
constexpr qreal theMargin = 16;

void
PrivDrawArrow(QPainter& aPainter, const QLineF& aArrow) {
	constexpr qreal widthOfLength = 0.4;
	const QPointF along = aArrow.p2() - aArrow.p1();
	const QPointF across(-along.y() * widthOfLength, along.x() * widthOfLength);
	const QPolygonF head{aArrow.p2(), aArrow.p1() + across, aArrow.p1() - across};
	aPainter.drawPolygon(head);
}

} // namespace

RelationsCanvas::RelationsCanvas() = default;

void
RelationsCanvas::Clear() {
	for (const Part& part : myParts) {
		// Not at once, as this may run within the click on one of the cards.
		part.widget->hide();
		part.widget->deleteLater();
	}
	myParts.clear();
	Show({});
}

void
RelationsCanvas::Show(const RelationsLayout& aLayout) {
	myLayout = aLayout;
	// The same on both sides, so that the selected Person is in the middle.
	const QRectF& bounds = myLayout.bounds;
	const qreal across = std::max(-bounds.left(), bounds.right()) + theMargin;
	const qreal down = std::max(-bounds.top(), bounds.bottom()) + theMargin;
	setMinimumSize(static_cast<int>(std::ceil(2 * across)), static_cast<int>(std::ceil(2 * down)));
	update();
}

void
RelationsCanvas::Add(QWidget* aPart, const QRectF& aPlace) {
	aPart->setParent(this);
	myParts.push_back({aPart, aPlace});
	PrivPlace(myParts.back());
	aPart->show();
}

void
RelationsCanvas::paintEvent(QPaintEvent* /*aEvent*/) {
	constexpr float linePart = 0.6F;
	const QColor color =
		Mixed(palette().color(QPalette::WindowText), palette().color(QPalette::Window), linePart);
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.translate(PrivCenter());
	painter.setPen(QPen(color, 1));
	for (const RelationsLayout::Line& line : myLayout.lines) {
		painter.drawPolyline(QPolygonF(line.points.begin(), line.points.end()));
	}
	painter.setBrush(color);
	for (const RelationsLayout::Line& line : myLayout.lines) {
		PrivDrawArrow(painter, line.arrow);
	}
}

void
RelationsCanvas::resizeEvent(QResizeEvent* /*aEvent*/) {
	for (const Part& part : myParts) {
		PrivPlace(part);
	}
}

QPointF
RelationsCanvas::PrivCenter() const {
	return QRectF(rect()).center();
}

void
RelationsCanvas::PrivPlace(const Part& aPart) const {
	const QSize size(
		static_cast<int>(std::ceil(aPart.place.width())),
		static_cast<int>(std::ceil(aPart.place.height())));
	aPart.widget->resize(size);
	aPart.widget->move((PrivCenter() + aPart.place.topLeft()).toPoint());
}
