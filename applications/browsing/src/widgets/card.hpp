#pragma once

// A card of a Person (docs/user_interface.md#browsing-application): a button that does not know
// what a click on it does.

#include "card_content.hpp"
#include "person.hpp"

#include <QAbstractButton>
#include <QSize>

class QFontMetrics;
class QKeyEvent;
class QPaintEvent;
class QPainter;
class QPalette;
class QRectF;
class QWidget;

// How a card is drawn besides its content.
struct CardLook {
	bool isHighlighted = false;
	// Under the mouse, or pressed.
	bool isHovered = false;
	// Shows where the focus is, only while the keyboard is used.
	bool showsFocus = false;
};

// The size of a card with aContent in the font of aMetrics, wherever it is shown.
QSize CardSize(const CardContent& aContent, const QFontMetrics& aMetrics);

// Draws a card into aPlace, in the colors of aPalette and the font of the painter, which aMetrics
// measures.
void PaintCard(
	QPainter& aPainter,
	const QRectF& aPlace,
	const CardContent& aContent,
	const QPalette& aPalette,
	const QFontMetrics& aMetrics,
	const CardLook& aLook);

class Card : public QAbstractButton {
public:
	Card(const CardContent& aContent, QWidget* aParent);

	[[nodiscard]] PersonId ShownPerson() const;
	// The card of the selected Person is highlighted.
	void Highlight(bool aIsHighlighted);
	[[nodiscard]] bool IsHighlighted() const;

	[[nodiscard]] QSize sizeHint() const override;
	[[nodiscard]] QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent* aEvent) override;
	// Enter activates it, too.
	void keyPressEvent(QKeyEvent* aEvent) override;

private:
	CardContent myContent;
	bool myIsHighlighted = false;
};
