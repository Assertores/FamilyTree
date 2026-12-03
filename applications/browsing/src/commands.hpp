#pragma once

// The commands of the Browsing Application (docs/decisions/adr_0043.md).

#include "card_content.hpp"
#include "command.hpp"
#include "context_adapter.hpp"
#include "family_tree_layout.hpp"
#include "person.hpp"
#include "user_questions.hpp"

#include <QFuture>
#include <QPointer>
#include <QSizeF>
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

class QObject;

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

// What the Family Tree shows: the layout, and the content of the card of each of its Persons.
struct FamilyTreeAnswer {
	FamilyTreeLayout layout;
	std::vector<CardContent> cards;
};

// Lays out the Family Tree of a Person up to a Distance in the thread pool of Qt
// (docs/decisions/adr_0047.md).
class FamilyTreeCommand : public Command {
public:
	// How large the card of a Person is; called while the command runs.
	using Measure = std::function<QSizeF(const CardContent&)>;
	// Takes the running request, to cancel it; called while the command runs.
	using Running = std::function<void(QFuture<FamilyTreeLayout>)>;
	// Takes what the Family Tree shows, in the thread of the guard, once the layout is done; never
	// if the request was cancelled or the guard destroyed before.
	using Answer = std::function<void(const FamilyTreeAnswer&)>;

	FamilyTreeCommand(
		PersonId aPerson,
		std::size_t aDistance,
		Measure aMeasure,
		QObject& aGuard,
		Running aRunning,
		Answer aAnswer);
	void Execute(const ContextAdapter& aContext, Actions& aActions, UserQuestions& aQuestions)
		override;

private:
	PersonId myPerson;
	std::size_t myDistance;
	Measure myMeasure;
	QPointer<QObject> myGuard;
	Running myRunning;
	Answer myAnswer;
};

// Hands the Recording of a Person to the player (docs/decisions/adr_0048.md).
class ListenCommand : public Command {
public:
	// Plays the Recording at the path, which belongs to the Person of the card; called while the
	// command runs.
	using Play = std::function<void(const CardContent&, const std::string&)>;

	ListenCommand(PersonId aPerson, Play aPlay);
	void Execute(const ContextAdapter& aContext, Actions& aActions, UserQuestions& aQuestions)
		override;

private:
	PersonId myPerson;
	Play myPlay;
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
