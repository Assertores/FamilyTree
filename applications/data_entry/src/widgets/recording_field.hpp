#pragma once

// The reference to the Recording (docs/user_interface.md#main-window).

#include "command_factories.hpp"
#include "field.hpp"

#include <QLineEdit>
#include <memory>
#include <string>

class Mediator;
class QToolButton;
class QWidget;

class RecordingField : public Field {
public:
	RecordingField(Mediator& aMediator, std::unique_ptr<RecordingFactory> aFactory);

	void Show(const std::string& aRecording);
	// Every action is a command at once.
	void CommitPendingInput() override {}
	[[nodiscard]] QWidget* Input() override { return myLine; }

private:
	Mediator& myMediator;
	std::unique_ptr<RecordingFactory> myFactory;
	QLineEdit* myLine;
	QToolButton* myClearButton;
};
