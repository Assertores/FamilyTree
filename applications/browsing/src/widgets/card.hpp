#pragma once

// A card of a Person (docs/user_interface.md#browsing-application): a button that does not know
// what a click on it does.

#include "card_content.hpp"
#include "person.hpp"

#include <QAbstractButton>
#include <QSize>

class QKeyEvent;
class QPaintEvent;
class QWidget;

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
