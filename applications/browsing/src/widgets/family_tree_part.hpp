#pragma once

// The tab Family Tree (docs/user_interface.md#tab-family-tree): the field of the Distance and the
// Family Tree of the selected Person, which it asks for whenever the Person or the Distance
// changes, and shows once its layout is done (docs/decisions/adr_0047.md).

#include "commands.hpp"
#include "family_tree_layout.hpp"
#include "person.hpp"

#include <QCoreApplication>
#include <QFuture>
#include <QSizeF>
#include <QWidget>
#include <optional>

class FamilyTreeCard;
class FamilyTreeView;
class Mediator;
class QEvent;
class QGraphicsScene;
class QSpinBox;
struct CardContent;

class FamilyTreePart : public QWidget {
	Q_DECLARE_TR_FUNCTIONS(FamilyTreePart)

public:
	explicit FamilyTreePart(Mediator& aMediator);
	~FamilyTreePart() override;
	FamilyTreePart(const FamilyTreePart&) = delete;
	FamilyTreePart& operator=(const FamilyTreePart&) = delete;
	FamilyTreePart(FamilyTreePart&&) = delete;
	FamilyTreePart& operator=(FamilyTreePart&&) = delete;

	// Nothing while nobody is selected.
	void Show(std::optional<PersonId> aSelected);
	// For another Data Folder: shows nothing, with the Distance and the zoom as at the start.
	void Clear();

protected:
	void changeEvent(QEvent* aEvent) override;

private:
	// Asks for the Family Tree of the selected Person, and drops the answers of earlier requests.
	void PrivRequest();
	void PrivCancel();
	void PrivDraw(const FamilyTreeAnswer& aAnswer);
	// Returns the card of the selected Person.
	FamilyTreeCard* PrivAddCards(const FamilyTreeAnswer& aAnswer);
	void PrivAddLines(const FamilyTreeLayout& aLayout);
	[[nodiscard]] QSizeF PrivMeasure(const CardContent& aContent) const;
	void PrivSelect(PersonId aPerson);
	// The scene takes the colors and the font of the tab.
	void PrivFollowTheLook();

	Mediator& myMediator;
	QSpinBox* myDistance;
	QGraphicsScene* myScene;
	FamilyTreeView* myView;
	std::optional<PersonId> mySelected;
	// Of the last request; earlier answers are dropped.
	unsigned long long myRequest = 0;
	QFuture<FamilyTreeLayout> myRunning;
	// Whether the card of the selected Person gets the focus once it is shown.
	bool myIsFocusMoving = false;
};
