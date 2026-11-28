#pragma once

// The commands of the Data Entry Tool (docs/decisions/adr_0038.md): one action of the user each,
// carrying its data, run by the Mediator on the current Person File document. Stub: only what the
// tests of the work package Data Entry Form call is declared so far; the implementation adds the
// other commands and the factories.

#include "person_file_document.hpp"
#include "user_questions.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <utility>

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

// What the file commands need from the Mediator, which implements it.
class FileActions {
public:
	FileActions() = default;
	FileActions(const FileActions&) = delete;
	FileActions& operator=(const FileActions&) = delete;
	FileActions(FileActions&&) = delete;
	FileActions& operator=(FileActions&&) = delete;
	virtual ~FileActions() = default;

	// The path of the current Person File; nothing for a Person never saved.
	[[nodiscard]] virtual std::optional<std::filesystem::path> PersonFile() const = 0;
	// Replaces the document with an empty one.
	virtual void New() = 0;
	// Opens the Person File into the document, which stays as it was unless it opened.
	virtual OpenResult Open(const std::filesystem::path& aPersonFile) = 0;
	// The document was written to aPersonFile, which becomes the current Person File.
	virtual void SavedTo(const std::filesystem::path& aPersonFile) = 0;
	// Ends the application once the current event is handled.
	virtual void Close() = 0;
	// A file command, not a widget, changed the Media.
	virtual void MediaChanged() = 0;
	// The focused widget commits what it holds.
	virtual void CommitPendingInput() = 0;
};

// The base of every command that asks the user or calls back into the Mediator.
class FileCommand : public Command {
protected:
	FileCommand(FileActions& aActions, UserQuestions& aQuestions);

	// The whole save, with every message in the order of docs/user_interface.md#messages; a
	// folder dialog for a Person never saved, or always if aChooseFolder. Returns whether the
	// Person File was written.
	bool SaveFlow(PersonFileDocument& aDocument, bool aChooseFolder);
	// Commits the pending input, and asks about unsaved changes if the document is dirty. Returns
	// whether the action goes on.
	bool LeaveCurrentPerson(PersonFileDocument& aDocument);

	[[nodiscard]] FileActions& Actions() const { return myActions; }
	[[nodiscard]] UserQuestions& Questions() const { return myQuestions; }

private:
	FileActions& myActions;
	UserQuestions& myQuestions;
};

class NewCommand : public FileCommand {
public:
	NewCommand(FileActions& aActions, UserQuestions& aQuestions);
	void Execute(PersonFileDocument& aDocument) override;
};

class OpenCommand : public FileCommand {
public:
	OpenCommand(FileActions& aActions, UserQuestions& aQuestions);
	void Execute(PersonFileDocument& aDocument) override;
};

class SaveCommand : public FileCommand {
public:
	SaveCommand(FileActions& aActions, UserQuestions& aQuestions);
	void Execute(PersonFileDocument& aDocument) override;
};

class SaveAsCommand : public FileCommand {
public:
	SaveAsCommand(FileActions& aActions, UserQuestions& aQuestions);
	void Execute(PersonFileDocument& aDocument) override;
};

class CloseCommand : public FileCommand {
public:
	CloseCommand(FileActions& aActions, UserQuestions& aQuestions);
	void Execute(PersonFileDocument& aDocument) override;
};

class SetPersonId : public Command {
public:
	explicit SetPersonId(std::optional<long long> aPersonId);
	void Execute(PersonFileDocument& aDocument) override;

private:
	std::optional<long long> myPersonId;
};

// Commits a tag: appends an entry, and sets it to the text.
template <ListField Field>
class CommitTag : public Command {
public:
	explicit CommitTag(std::string aText)
		: myText(std::move(aText)) {}
	void Execute(PersonFileDocument& aDocument) override;

private:
	std::string myText;
};
using CommitFirstName = CommitTag<ListField::FirstNames>;
using CommitLastName = CommitTag<ListField::LastNames>;
using CommitProfession = CommitTag<ListField::Professions>;

// Enters the text of a field with "does not exist".
template <TextField Field>
class EnterText : public Command {
public:
	explicit EnterText(std::string aText)
		: myText(std::move(aText)) {}
	void Execute(PersonFileDocument& aDocument) override;

private:
	std::string myText;
};
using EnterTitle = EnterText<TextField::Title>;
using EnterDateOfDeath = EnterText<TextField::DateOfDeath>;

template <ListField Field>
void
CommitTag<Field>::Execute(PersonFileDocument& /*aDocument*/) {
	// Stub of the work package Data Entry Form.
}

template <TextField Field>
void
EnterText<Field>::Execute(PersonFileDocument& /*aDocument*/) {
	// Stub of the work package Data Entry Form.
}
