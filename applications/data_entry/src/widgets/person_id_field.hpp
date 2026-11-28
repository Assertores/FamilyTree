#pragma once

// The Person Id, typed in by the user (docs/user_interface.md#main-window).

#include "command_factories.hpp"
#include "field.hpp"

#include <QLineEdit>
#include <memory>
#include <optional>

class Mediator;

class PersonIdField : public Field {
public:
	PersonIdField(Mediator& aMediator, std::unique_ptr<PersonIdFactory> aFactory);

	void Show(std::optional<long long> aPersonId);
	void CommitPendingInput() override;
	[[nodiscard]] QWidget* Input() override { return &myLine; }

private:
	Mediator& myMediator;
	std::unique_ptr<PersonIdFactory> myFactory;
	QLineEdit myLine;
	// What is shown for the Person Id of the document.
	std::optional<long long> myShown;
};
