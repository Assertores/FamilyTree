#pragma once

// The tab Relations (docs/user_interface.md#main-window-1): the cards and lines of the Relations of
// the selected Person.

#include "card_content.hpp"
#include "selection.hpp"

#include <QScrollArea>
#include <optional>

class Card;
class Mediator;
class QScrollBar;
class RelationsCanvas;

class RelationsPart : public QScrollArea {
public:
	explicit RelationsPart(Mediator& aMediator);

	// Nothing while nobody is selected.
	void Show(const std::optional<SelectedPerson>& aSelected);

private:
	Card* PrivNewCard(const CardContent& aContent);
	// Returns the card of the selected Person.
	Card* PrivShowRelations(const SelectedPerson& aSelected);
	// Scrolls to the selected Person.
	void PrivScrollToMiddle();
	// When the canvas or the tab changes its size, what is in the middle stays there.
	void PrivKeepPlace(QScrollBar& aBar, int& aFromMiddle);

	Mediator& myMediator;
	RelationsCanvas* myCanvas;
	// How far the user scrolled away from the selected Person.
	int myAcrossFromMiddle = 0;
	int myDownFromMiddle = 0;
};
