#pragma once

// The viewport of the tab Family Tree (docs/user_interface.md#tab-family-tree): a drag with the
// left mouse button moves the Family Tree wherever it starts, a click without moving selects the
// Person of a card, and the wheel and Ctrl with plus or minus zoom, no further in than the size of
// the cards and no further out than the whole Family Tree fits.

#include "person.hpp"

#include <QGraphicsView>
#include <QPoint>
#include <functional>

class QKeyEvent;
class QMouseEvent;
class QWheelEvent;

class FamilyTreeView : public QGraphicsView {
public:
	// aClicked is told the Person of a card that was clicked.
	explicit FamilyTreeView(std::function<void(PersonId)> aClicked);

	// Back to the size of the cards.
	void ResetZoom();
	// Zooms in as far as needed to keep within the limits, e.g. for a smaller Family Tree.
	void KeepZoomWithinLimits();

protected:
	void mousePressEvent(QMouseEvent* aEvent) override;
	void mouseMoveEvent(QMouseEvent* aEvent) override;
	void mouseReleaseEvent(QMouseEvent* aEvent) override;
	void wheelEvent(QWheelEvent* aEvent) override;
	void keyPressEvent(QKeyEvent* aEvent) override;

private:
	// Multiplies the zoom by aFactor, within the limits, around the anchor.
	void PrivZoom(double aFactor, ViewportAnchor aAnchor);
	[[nodiscard]] double PrivSmallestZoom() const;

	std::function<void(PersonId)> myClicked;
	bool myIsPressed = false;
	bool myIsDragging = false;
	QPoint myPressedAt;
	QPoint myLastAt;
};
