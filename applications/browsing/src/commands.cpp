#include "commands.hpp"

#include "card_content.hpp"
#include "command.hpp"
#include "context_adapter.hpp"
#include "family_tree_layout.hpp"
#include "person.hpp"
#include "user_questions.hpp"

#include <QFuture>
#include <QObject>
#include <QPromise>
#include <QtConcurrentRun>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

// Shows the message about a Data Folder that was not opened.
FailureAnswer
PrivShowFailure(
	const Opening& aOpening,
	const std::filesystem::path& aDataFolder,
	UserQuestions& aQuestions) {
	const bool hasReports = !aOpening.reports.empty();
	switch (aOpening.result) {
	case OpenResult::Opened:
		return aQuestions.ShowNoPersons(aDataFolder, hasReports);
	case OpenResult::NotReadable:
		return aQuestions.ShowNotReadable(aDataFolder, hasReports);
	case OpenResult::ConflictingRelations:
		return aQuestions.ShowConflictingRelations(aDataFolder, hasReports);
	case OpenResult::Failed:
		return aQuestions.ShowOpeningFailed(aDataFolder, hasReports);
	}
	return FailureAnswer::Ok; // a value outside the enum
}

// The Persons of the Family Tree: the Person it is built around, and every member of its Families,
// each once.
std::vector<PersonId>
PrivPersonsOf(PersonId aPerson, const std::vector<Family>& aFamilies) {
	std::vector<PersonId> persons{aPerson};
	std::set<PersonId> seen{aPerson};
	for (const Family& family : aFamilies) {
		for (const std::vector<PersonId>* members : {&family.parents, &family.children}) {
			for (const PersonId member : *members) {
				if (seen.insert(member).second) {
					persons.push_back(member);
				}
			}
		}
	}
	return persons;
}

} // namespace

SelectCommand::SelectCommand(PersonId aPerson)
	: myPerson(aPerson) {}

void
SelectCommand::Execute(
	const ContextAdapter& /*aContext*/,
	Actions& aActions,
	UserQuestions& /*aQuestions*/) {
	aActions.Select(myPerson);
}

void
BackCommand::Execute(
	const ContextAdapter& /*aContext*/,
	Actions& aActions,
	UserQuestions& /*aQuestions*/) {
	aActions.Back();
}

void
ForwardCommand::Execute(
	const ContextAdapter& /*aContext*/,
	Actions& aActions,
	UserQuestions& /*aQuestions*/) {
	aActions.Forward();
}

SearchCommand::SearchCommand(Person aPrototype, std::size_t aMinimumMatches, Answer aAnswer)
	: myPrototype(std::move(aPrototype))
	, myMinimumMatches(aMinimumMatches)
	, myAnswer(std::move(aAnswer)) {}

void
SearchCommand::Execute(
	const ContextAdapter& aContext,
	Actions& /*aActions*/,
	UserQuestions& /*aQuestions*/) {
	std::vector<CardContent> cards;
	for (const PersonId found : aContext.Search(myPrototype, myMinimumMatches)) {
		const std::optional<Person> person = aContext.FindPerson(found);
		if (person.has_value()) {
			cards.push_back(MakeCardContent(*person, aContext.RecordingPath(found).has_value()));
		}
	}
	SortCards(cards);
	myAnswer(cards);
}

FamilyTreeCommand::FamilyTreeCommand(
	PersonId aPerson,
	std::size_t aDistance,
	Measure aMeasure,
	QObject& aGuard,
	Running aRunning,
	Answer aAnswer)
	: myPerson(aPerson)
	, myDistance(aDistance)
	, myMeasure(std::move(aMeasure))
	, myGuard(&aGuard)
	, myRunning(std::move(aRunning))
	, myAnswer(std::move(aAnswer)) {}

void
FamilyTreeCommand::Execute(
	const ContextAdapter& aContext,
	Actions& /*aActions*/,
	UserQuestions& /*aQuestions*/) {
	FamilyTreeInput tree;
	tree.families = aContext.FamilyTree(myPerson, myDistance);
	std::vector<CardContent> cards;
	for (const PersonId person : PrivPersonsOf(myPerson, tree.families)) {
		const std::optional<Person> found = aContext.FindPerson(person);
		if (!found.has_value()) {
			continue;
		}
		cards.push_back(MakeCardContent(*found, aContext.RecordingPath(person).has_value()));
		tree.persons.push_back(
			{person, aContext.RelativeGeneration(person, myPerson), myMeasure(cards.back())});
	}
	// Reads only its copy, so that the Context adapter may change meanwhile.
	QFuture<FamilyTreeLayout> running = QtConcurrent::run(
		[](QPromise<FamilyTreeLayout>& aPromise, const FamilyTreeInput& aTree) {
			std::optional<FamilyTreeLayout> layout =
				LayOutFamilyTree(aTree, [&aPromise] { return aPromise.isCanceled(); });
			if (layout.has_value()) {
				aPromise.addResult(std::move(*layout));
			}
		},
		std::move(tree));
	myRunning(running);
	running.then(
		myGuard.data(),
		[answer = myAnswer, cards = std::move(cards)](const QFuture<FamilyTreeLayout>& aDone) {
			// A layout that stopped early has no result.
			if (aDone.resultCount() > 0) {
				answer({aDone.result(), cards});
			}
		});
}

ListenCommand::ListenCommand(PersonId aPerson, Play aPlay)
	: myPerson(aPerson)
	, myPlay(std::move(aPlay)) {}

void
ListenCommand::Execute(
	const ContextAdapter& aContext,
	Actions& /*aActions*/,
	UserQuestions& /*aQuestions*/) {
	const std::optional<std::string> path = aContext.RecordingPath(myPerson);
	const std::optional<Person> person = aContext.FindPerson(myPerson);
	if (!path.has_value() || !person.has_value()) {
		return;
	}
	myPlay(MakeCardContent(*person, true), *path);
}

void
OpenCommand::Execute(
	const ContextAdapter& /*aContext*/,
	Actions& aActions,
	UserQuestions& aQuestions) {
	// Ends when the user stops choosing other folders.
	while (true) {
		const std::optional<std::filesystem::path> folder = aQuestions.ChooseDataFolder();
		if (!folder.has_value()) {
			return;
		}
		Opening opening = ContextAdapter::Open(folder->generic_u8string());
		if (opening.result == OpenResult::Opened && opening.context.PersonCount() > 0) {
			aActions.Replace(std::move(opening));
			aQuestions.DataFolderOpened(*folder);
			return;
		}
		switch (PrivShowFailure(opening, *folder, aQuestions)) {
		case FailureAnswer::Ok:
			return;
		case FailureAnswer::Show:
			aQuestions.ShowWarnings(opening.reports);
			return;
		case FailureAnswer::ChooseAnother:
			break;
		}
	}
}

ShowWarningsCommand::ShowWarningsCommand(std::vector<QuestionReport> aReports)
	: myReports(std::move(aReports)) {}

void
ShowWarningsCommand::Execute(
	const ContextAdapter& /*aContext*/,
	Actions& /*aActions*/,
	UserQuestions& aQuestions) {
	aQuestions.ShowWarnings(myReports);
}

void
AboutCommand::Execute(
	const ContextAdapter& /*aContext*/,
	Actions& /*aActions*/,
	UserQuestions& aQuestions) {
	aQuestions.ShowAbout();
}
