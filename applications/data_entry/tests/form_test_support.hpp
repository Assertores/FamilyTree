#pragma once

// The form as the tests drive it (docs/decisions/adr_0038.md): the Mediator with scripted answers
// to the user questions, and a flag instead of ending the application.

#include "fake_user_questions.hpp"

#include <mediator.hpp>
#include <person_file_document.hpp>

// The Mediator with the document and the window made public, which only the tests may read.
class MediatorForTests : public Mediator {
public:
	using Mediator::Document;
	using Mediator::Mediator;
	using Mediator::Window;
};

struct Form {
	FakeUserQuestions questions;
	bool ended = false;
	MediatorForTests mediator{questions, [this] { ended = true; }};

	// For a file command, which is built with the Mediator and the user questions.
	template <class TCommand>
	void Run() {
		TCommand command(mediator, questions);
		mediator.Execute(command);
	}

	// For a command that carries the data of an action, as a widget creates it.
	template <class TCommand>
	void Execute(TCommand aCommand) {
		mediator.Execute(aCommand);
	}

	[[nodiscard]] PersonFileDetails Details() const { return mediator.Document().Details(); }
	[[nodiscard]] bool IsDirty() const { return mediator.Document().IsDirty(); }
};
