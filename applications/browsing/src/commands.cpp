#include "commands.hpp"

#include "card_content.hpp"
#include "command.hpp"
#include "context_adapter.hpp"
#include "person.hpp"
#include "user_questions.hpp"

#include <cstddef>
#include <filesystem>
#include <optional>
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
			cards.push_back(MakeCardContent(*person));
		}
	}
	SortCards(cards);
	myAnswer(cards);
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
