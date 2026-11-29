#pragma once

// What the tab Relations scrolls: holds the cards and the texts of the Relations at their places
// around its center, and draws the lines.

#include "relations_layout.hpp"

#include <QPointF>
#include <QRectF>
#include <QWidget>
#include <vector>

class QPaintEvent;
class QResizeEvent;

class RelationsCanvas : public QWidget {
public:
	RelationsCanvas();

	// Deletes its parts, once the event that is handled is over.
	void Clear();
	// aLayout is about the parts added since Clear.
	void Show(const RelationsLayout& aLayout);
	// Takes over aPart, to be shown at aPlace.
	void Add(QWidget* aPart, const QRectF& aPlace);

protected:
	void paintEvent(QPaintEvent* aEvent) override;
	void resizeEvent(QResizeEvent* aEvent) override;

private:
	struct Part {
		QWidget* widget = nullptr;
		QRectF place;
	};

	[[nodiscard]] QPointF PrivCenter() const;
	void PrivPlace(const Part& aPart) const;

	RelationsLayout myLayout;
	std::vector<Part> myParts;
};
