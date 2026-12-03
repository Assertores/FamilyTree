#pragma once

// Back and Forward, and the name of the selected Person (docs/user_interface.md#main-window-1).

#include "selection.hpp"

#include <QCoreApplication>
#include <QWidget>

class ElidedLabel;
class Mediator;
class QToolButton;

class NavigationPart : public QWidget {
	Q_DECLARE_TR_FUNCTIONS(NavigationPart)

public:
	explicit NavigationPart(Mediator& aMediator);

	void Show(const Selection& aSelection);

private:
	QToolButton* myBack;
	QToolButton* myForward;
	ElidedLabel* myName;
};
