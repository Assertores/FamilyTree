#pragma once

// One action of the user (docs/decisions/adr_0043.md), and what it may ask of the Mediator.

#include "context_adapter.hpp"
#include "person.hpp"

class UserQuestions;

// What the commands need from the Mediator, which implements it so that only they can reach it.
class Actions {
public:
	Actions() = default;
	Actions(const Actions&) = delete;
	Actions& operator=(const Actions&) = delete;
	Actions(Actions&&) = delete;
	Actions& operator=(Actions&&) = delete;
	virtual ~Actions() = default;

	virtual void Select(PersonId aPerson) = 0;
	virtual void Back() = 0;
	virtual void Forward() = 0;
	// Shows the Data Folder that was opened, instead of the one before.
	virtual void Replace(Opening aOpening) = 0;
};

class Command {
public:
	Command() = default;
	Command(const Command&) = delete;
	Command& operator=(const Command&) = delete;
	Command(Command&&) = delete;
	Command& operator=(Command&&) = delete;
	virtual ~Command() = default;

	// Runs the action. Keeps nothing it is handed.
	virtual void
	Execute(const ContextAdapter& aContext, Actions& aActions, UserQuestions& aQuestions) = 0;
};
