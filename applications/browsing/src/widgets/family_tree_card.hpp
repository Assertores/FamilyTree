#pragma once

// A card of a Person in the Family Tree (docs/user_interface.md#browsing-application): drawn like
// the other cards, as an item of a graphics scene, so that it zooms with the Family Tree and Tab
// reaches it within the scene. A click on it is handled by the view, which tells it from a drag.

#include "card_content.hpp"
#include "person.hpp"

#include <QGraphicsWidget>
#include <functional>

class QGraphicsSceneHoverEvent;
class QKeyEvent;
class QPainter;
class QStyleOptionGraphicsItem;
class QWidget;

class FamilyTreeCard : public QGraphicsWidget {
public:
	// aActivated is told when Enter is pressed while the card has the focus.
	FamilyTreeCard(CardContent aContent, std::function<void(PersonId)> aActivated);

	[[nodiscard]] PersonId ShownPerson() const;
	[[nodiscard]] const CardContent& Content() const;
	void Highlight(bool aIsHighlighted);
	[[nodiscard]] bool IsHighlighted() const;

	void paint(QPainter* aPainter, const QStyleOptionGraphicsItem* aOption, QWidget* aWidget)
		override;

protected:
	void keyPressEvent(QKeyEvent* aEvent) override;
	void hoverEnterEvent(QGraphicsSceneHoverEvent* aEvent) override;
	void hoverLeaveEvent(QGraphicsSceneHoverEvent* aEvent) override;

private:
	CardContent myContent;
	std::function<void(PersonId)> myActivated;
	bool myIsHighlighted = false;
	bool myIsHovered = false;
};
