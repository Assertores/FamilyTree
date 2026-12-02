#include "family_tree_view.hpp"

#include "family_tree_card.hpp"
#include "person.hpp"

#include <QApplication>
#include <QFrame>
#include <QGraphicsItem>
#include <QGraphicsView>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPoint>
#include <QScrollBar>
#include <QTransform>
#include <QWheelEvent>
#include <Qt>
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <utility>

namespace {

// Of one step of the wheel, or of Ctrl and plus or minus.
constexpr double theZoomStep = 1.25;
// Of the angle of the wheel, in eighths of a degree.
constexpr double theWheelStep = 120;

} // namespace

FamilyTreeView::FamilyTreeView(std::function<void(PersonId)> aClicked)
	: myClicked(std::move(aClicked)) {
	setFrameShape(QFrame::NoFrame);
	setRenderHint(QPainter::Antialiasing);
	// Some styles give a tab another background than the window.
	viewport()->setAutoFillBackground(false);
	setBackgroundBrush(Qt::NoBrush);
	setDragMode(QGraphicsView::NoDrag);
}

void
FamilyTreeView::ResetZoom() {
	setTransform(QTransform());
}

void
FamilyTreeView::KeepZoomWithinLimits() {
	PrivZoom(1, QGraphicsView::AnchorViewCenter);
}

void
FamilyTreeView::mousePressEvent(QMouseEvent* aEvent) {
	if (aEvent->button() != Qt::LeftButton) {
		QGraphicsView::mousePressEvent(aEvent);
		return;
	}
	// Not handed to the cards, as a drag may start on them.
	myIsPressed = true;
	myIsDragging = false;
	myPressedAt = aEvent->position().toPoint();
	myLastAt = myPressedAt;
	aEvent->accept();
}

void
FamilyTreeView::mouseMoveEvent(QMouseEvent* aEvent) {
	if (!myIsPressed) {
		// For the cards under the mouse.
		QGraphicsView::mouseMoveEvent(aEvent);
		return;
	}
	const QPoint position = aEvent->position().toPoint();
	if (!myIsDragging
		&& (position - myPressedAt).manhattanLength() > QApplication::startDragDistance()) {
		myIsDragging = true;
		viewport()->setCursor(Qt::ClosedHandCursor);
	}
	if (myIsDragging) {
		const QPoint moved = position - myLastAt;
		horizontalScrollBar()->setValue(horizontalScrollBar()->value() - moved.x());
		verticalScrollBar()->setValue(verticalScrollBar()->value() - moved.y());
		myLastAt = position;
	}
	aEvent->accept();
}

void
FamilyTreeView::mouseReleaseEvent(QMouseEvent* aEvent) {
	if (aEvent->button() != Qt::LeftButton || !myIsPressed) {
		QGraphicsView::mouseReleaseEvent(aEvent);
		return;
	}
	myIsPressed = false;
	aEvent->accept();
	if (myIsDragging) {
		myIsDragging = false;
		viewport()->unsetCursor();
		return;
	}
	const auto* card = dynamic_cast<const FamilyTreeCard*>(itemAt(myPressedAt));
	if (card != nullptr) {
		// Taken before, as the card may be gone once its Person is selected.
		const PersonId person = card->ShownPerson();
		myClicked(person);
	}
}

void
FamilyTreeView::wheelEvent(QWheelEvent* aEvent) {
	const double steps = aEvent->angleDelta().y() / theWheelStep;
	PrivZoom(std::pow(theZoomStep, steps), QGraphicsView::AnchorUnderMouse);
	aEvent->accept();
}

void
FamilyTreeView::keyPressEvent(QKeyEvent* aEvent) {
	const bool hasControl = aEvent->modifiers().testFlag(Qt::ControlModifier);
	const int key = aEvent->key();
	// Plus also as it is typed without Shift on many keyboards.
	if (hasControl && (key == Qt::Key_Plus || key == Qt::Key_Equal)) {
		PrivZoom(theZoomStep, QGraphicsView::AnchorViewCenter);
		return;
	}
	if (hasControl && key == Qt::Key_Minus) {
		PrivZoom(1 / theZoomStep, QGraphicsView::AnchorViewCenter);
		return;
	}
	QGraphicsView::keyPressEvent(aEvent);
}

void
FamilyTreeView::PrivZoom(double aFactor, ViewportAnchor aAnchor) {
	const double zoom = transform().m11();
	const double wanted = std::clamp(zoom * aFactor, PrivSmallestZoom(), 1.0);
	if (std::abs(wanted - zoom) < std::numeric_limits<double>::epsilon()) {
		return;
	}
	const ViewportAnchor before = transformationAnchor();
	setTransformationAnchor(aAnchor);
	scale(wanted / zoom, wanted / zoom);
	setTransformationAnchor(before);
}

double
FamilyTreeView::PrivSmallestZoom() const {
	const QRectF all = sceneRect();
	if (all.isEmpty()) {
		return 1;
	}
	// Without the scroll bars, which go once everything fits.
	const QSize room = maximumViewportSize();
	const double fits = std::min(room.width() / all.width(), room.height() / all.height());
	return std::min(1.0, fits);
}
