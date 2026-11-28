#pragma once

// What the main window knows of every widget that shows a field.

#include <QWidget>

class Field : public QWidget {
public:
	Field() = default;

	// Hands what the user has entered, but not committed yet, to the Mediator as a command.
	virtual void CommitPendingInput() = 0;

	// The widget that its label names as its buddy.
	[[nodiscard]] virtual QWidget* Input() = 0;
};
