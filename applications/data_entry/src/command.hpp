#pragma once

// One action of the user on the Person File document (docs/decisions/adr_0038.md).

class PersonFileDocument;

class Command {
public:
	Command() = default;
	Command(const Command&) = delete;
	Command& operator=(const Command&) = delete;
	Command(Command&&) = delete;
	Command& operator=(Command&&) = delete;
	virtual ~Command() = default;

	// Runs the action on the document it is handed, which it never keeps.
	virtual void Execute(PersonFileDocument& aDocument) = 0;
};
