#pragma once

// The commands of the Browsing Application (docs/decisions/adr_0043.md).

#include "card_content.hpp"
#include "command.hpp"
#include "context_adapter.hpp"
#include "person.hpp"
#include "user_questions.hpp"

#include <cstddef>
#include <functional>
#include <vector>

class SelectCommand : public Command {
public:
	explicit SelectCommand(PersonId aPerson);
	void Execute(const ContextAdapter& aContext, Actions& aActions, UserQuestions& aQuestions)
		override;

private:
	PersonId myPerson;
};

class BackCommand : public Command {
public:
	void Execute(const ContextAdapter& aContext, Actions& aActions, UserQuestions& aQuestions)
		override;
};

class ForwardCommand : public Command {
public:
	void Execute(const ContextAdapter& aContext, Actions& aActions, UserQuestions& aQuestions)
		override;
};

// Finds the Persons of whom enough of the given Details of a prototype match.
class SearchCommand : public Command {
public:
	// Takes the cards of the Persons found, sorted; only called while the command runs.
	using Answer = std::function<void(const std::vector<CardContent>&)>;

	SearchCommand(Person aPrototype, std::size_t aMinimumMatches, Answer aAnswer);
	void Execute(const ContextAdapter& aContext, Actions& aActions, UserQuestions& aQuestions)
		override;

private:
	Person myPrototype;
	std::size_t myMinimumMatches;
	Answer myAnswer;
};

// Lets the user choose a Data Folder, and opens it.
class OpenCommand : public Command {
public:
	void Execute(const ContextAdapter& aContext, Actions& aActions, UserQuestions& aQuestions)
		override;
};

class ShowWarningsCommand : public Command {
public:
	explicit ShowWarningsCommand(std::vector<QuestionReport> aReports);
	void Execute(const ContextAdapter& aContext, Actions& aActions, UserQuestions& aQuestions)
		override;

private:
	std::vector<QuestionReport> myReports;
};

class AboutCommand : public Command {
public:
	void Execute(const ContextAdapter& aContext, Actions& aActions, UserQuestions& aQuestions)
		override;
};
