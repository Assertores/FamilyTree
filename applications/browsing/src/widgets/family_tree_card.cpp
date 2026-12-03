#include "family_tree_card.hpp"

#include "card.hpp"
#include "card_content.hpp"
#include "person.hpp"

#include <QFontMetrics>
#include <QGraphicsSceneHoverEvent>
#include <QGraphicsWidget>
#include <QKeyEvent>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QWidget>
#include <Qt>
#include <functional>
#include <utility>

FamilyTreeCard::FamilyTreeCard(CardContent aContent, std::function<void(PersonId)> aActivated)
	: myContent(std::move(aContent))
	, myActivated(std::move(aActivated)) {
	setFocusPolicy(Qt::StrongFocus);
	setAcceptHoverEvents(true);
	setCursor(Qt::PointingHandCursor);
}

PersonId
FamilyTreeCard::ShownPerson() const {
	return myContent.person;
}

const CardContent&
FamilyTreeCard::Content() const {
	return myContent;
}

void
FamilyTreeCard::Highlight(bool aIsHighlighted) {
	if (myIsHighlighted != aIsHighlighted) {
		myIsHighlighted = aIsHighlighted;
		update();
	}
}

bool
FamilyTreeCard::IsHighlighted() const {
	return myIsHighlighted;
}

void
FamilyTreeCard::paint(
	QPainter* aPainter,
	const QStyleOptionGraphicsItem* /*aOption*/,
	QWidget* aWidget) {
	CardLook look;
	look.isHighlighted = myIsHighlighted;
	look.isHovered = myIsHovered;
	// Only for the keyboard, as with the other cards; aWidget is the viewport it is drawn into.
	const bool isKeyboardUsed =
		aWidget != nullptr && aWidget->window()->testAttribute(Qt::WA_KeyboardFocusChange);
	look.showsFocus = hasFocus() && isKeyboardUsed;
	aPainter->setFont(font());
	PaintCard(*aPainter, rect(), myContent, palette(), QFontMetrics(font()), look);
}

void
FamilyTreeCard::keyPressEvent(QKeyEvent* aEvent) {
	if (aEvent->key() == Qt::Key_Return || aEvent->key() == Qt::Key_Enter) {
		myActivated(myContent.person);
		return;
	}
	QGraphicsWidget::keyPressEvent(aEvent);
}

void
FamilyTreeCard::hoverEnterEvent(QGraphicsSceneHoverEvent* aEvent) {
	myIsHovered = true;
	update();
	QGraphicsWidget::hoverEnterEvent(aEvent);
}

void
FamilyTreeCard::hoverLeaveEvent(QGraphicsSceneHoverEvent* aEvent) {
	myIsHovered = false;
	update();
	QGraphicsWidget::hoverLeaveEvent(aEvent);
}
