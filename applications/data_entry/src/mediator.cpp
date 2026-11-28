// Stub of the work package Data Entry Form: the Mediator and the commands do nothing yet, so that
// the tests of the form build and fail (docs/workspace/implementers_notes.md).

#include "mediator.hpp"

#include "commands.hpp"
#include "person_file_document.hpp"
#include "user_questions.hpp"

#include <QWidget>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <utility>

Mediator::Mediator(UserQuestions& aQuestions, std::function<void()> aEndApplication)
	: myQuestions(aQuestions)
	, myEndApplication(std::move(aEndApplication))
	, myWindow(std::make_unique<QWidget>()) {}

Mediator::~Mediator() = default;

void
Mediator::Execute(Command& /*aCommand*/) {}

const PersonFileDocument&
Mediator::Document() const {
	return myDocument;
}

QWidget&
Mediator::Window() {
	return *myWindow;
}

std::optional<std::filesystem::path>
Mediator::PersonFile() const {
	return myPersonFile;
}

void
Mediator::New() {}

OpenResult
Mediator::Open(const std::filesystem::path& /*aPersonFile*/) {
	return OpenResult::Unreadable;
}

void
Mediator::SavedTo(const std::filesystem::path& /*aPersonFile*/) {}

void
Mediator::Close() {}

void
Mediator::MediaChanged() {}

void
Mediator::CommitPendingInput() {}

FileCommand::FileCommand(FileActions& aActions, UserQuestions& aQuestions)
	: myActions(aActions)
	, myQuestions(aQuestions) {}

bool
FileCommand::SaveFlow(PersonFileDocument& /*aDocument*/, bool /*aChooseFolder*/) {
	return false;
}

bool
FileCommand::LeaveCurrentPerson(PersonFileDocument& /*aDocument*/) {
	return false;
}

NewCommand::NewCommand(FileActions& aActions, UserQuestions& aQuestions)
	: FileCommand(aActions, aQuestions) {}

void
NewCommand::Execute(PersonFileDocument& /*aDocument*/) {}

OpenCommand::OpenCommand(FileActions& aActions, UserQuestions& aQuestions)
	: FileCommand(aActions, aQuestions) {}

void
OpenCommand::Execute(PersonFileDocument& /*aDocument*/) {}

SaveCommand::SaveCommand(FileActions& aActions, UserQuestions& aQuestions)
	: FileCommand(aActions, aQuestions) {}

void
SaveCommand::Execute(PersonFileDocument& /*aDocument*/) {}

SaveAsCommand::SaveAsCommand(FileActions& aActions, UserQuestions& aQuestions)
	: FileCommand(aActions, aQuestions) {}

void
SaveAsCommand::Execute(PersonFileDocument& /*aDocument*/) {}

CloseCommand::CloseCommand(FileActions& aActions, UserQuestions& aQuestions)
	: FileCommand(aActions, aQuestions) {}

void
CloseCommand::Execute(PersonFileDocument& /*aDocument*/) {}

SetPersonId::SetPersonId(std::optional<long long> aPersonId)
	: myPersonId(aPersonId) {}

void
SetPersonId::Execute(PersonFileDocument& /*aDocument*/) {}
