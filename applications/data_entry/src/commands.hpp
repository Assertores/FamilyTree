#pragma once

// The commands of the Data Entry Tool (docs/decisions/adr_0038.md): one action of the user each,
// carrying its data, run by the Mediator on the current Person File document. A document command is
// written once as a template over its field, and named per field.

#include "command.hpp"
#include "person_file_document.hpp"
#include "user_questions.hpp"

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>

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
	[[nodiscard]] bool SaveFlow(PersonFileDocument& aDocument, bool aChooseFolder);
	// Commits the pending input, and asks about unsaved changes if the document is dirty. Returns
	// whether the action goes on.
	[[nodiscard]] bool LeaveCurrentPerson(PersonFileDocument& aDocument);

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

// Shows which software the Data Entry Tool uses. A file command, as it shows a message.
class AboutCommand : public FileCommand {
public:
	AboutCommand(FileActions& aActions, UserQuestions& aQuestions);
	void Execute(PersonFileDocument& aDocument) override;
};

// The base of the commands that put a chosen Media file into the Person File.
class MediaCommand : public FileCommand {
protected:
	MediaCommand(FileActions& aActions, UserQuestions& aQuestions);

	// The path of the file the user chooses, as the Person File refers to it. Nothing if none was
	// chosen, or one outside the Person Folder, which the user is told.
	std::optional<std::string> ChooseReference();
};

class ChooseRecording : public MediaCommand {
public:
	ChooseRecording(FileActions& aActions, UserQuestions& aQuestions);
	void Execute(PersonFileDocument& aDocument) override;
};

class AddPicture : public MediaCommand {
public:
	AddPicture(FileActions& aActions, UserQuestions& aQuestions);
	void Execute(PersonFileDocument& aDocument) override;
};

class SetPersonId : public Command {
public:
	explicit SetPersonId(std::optional<long long> aPersonId);
	void Execute(PersonFileDocument& aDocument) override;

private:
	std::optional<long long> myPersonId;
};

// Enters a text; an empty one leaves the field not entered.
template <TextField Field>
class EnterText : public Command {
public:
	explicit EnterText(std::string aText)
		: myText(std::move(aText)) {}
	void Execute(PersonFileDocument& aDocument) override { aDocument.SetText(Field, myText); }

private:
	std::string myText;
};
using EnterTitle = EnterText<TextField::Title>;
using EnterTitleOfNobility = EnterText<TextField::TitleOfNobility>;
using EnterGender = EnterText<TextField::Gender>;
using EnterDateOfBirth = EnterText<TextField::DateOfBirth>;
using EnterPlaceOfBirth = EnterText<TextField::PlaceOfBirth>;
using EnterDateOfDeath = EnterText<TextField::DateOfDeath>;
using EnterPlaceOfDeath = EnterText<TextField::PlaceOfDeath>;
using EnterRemarks = EnterText<TextField::Remarks>;

// Marks a Detail, a text or a list, as known not to exist.
template <auto Field>
class MarkNotExisting : public Command {
public:
	void Execute(PersonFileDocument& aDocument) override {
		aDocument.SetState(Field, DetailState::KnownNotToExist);
	}
};

// Takes the mark back, which leaves the Detail not entered.
template <auto Field>
class UnmarkNotExisting : public Command {
public:
	void Execute(PersonFileDocument& aDocument) override {
		aDocument.SetState(Field, DetailState::NotEntered);
	}
};

class ClearRecording : public Command {
public:
	void Execute(PersonFileDocument& aDocument) override;
};

// Appends an entry with a text to a list of texts.
void AppendText(PersonFileDocument& aDocument, ListField aField, const std::string& aText);

// Commits a tag.
template <ListField Field>
class CommitTag : public Command {
public:
	explicit CommitTag(std::string aText)
		: myText(std::move(aText)) {}
	void Execute(PersonFileDocument& aDocument) override { AppendText(aDocument, Field, myText); }

private:
	std::string myText;
};
using CommitFirstName = CommitTag<ListField::FirstNames>;
using CommitLastName = CommitTag<ListField::LastNames>;
using CommitProfession = CommitTag<ListField::Professions>;

template <ListField Field>
class ChangeTag : public Command {
public:
	ChangeTag(std::size_t aIndex, std::string aText)
		: myIndex(aIndex)
		, myText(std::move(aText)) {}
	void Execute(PersonFileDocument& aDocument) override {
		aDocument.SetEntry(Field, myIndex, myText);
	}

private:
	std::size_t myIndex;
	std::string myText;
};

// Removes an entry of any list, e.g. a tag or a Place of Residence.
template <ListField Field>
class RemoveEntry : public Command {
public:
	explicit RemoveEntry(std::size_t aIndex)
		: myIndex(aIndex) {}
	void Execute(PersonFileDocument& aDocument) override { aDocument.RemoveEntry(Field, myIndex); }

private:
	std::size_t myIndex;
};
using RemoveResidence = RemoveEntry<ListField::PlacesOfResidence>;
using RemovePicture = RemoveEntry<ListField::Pictures>;

// Moves an entry of any list to the index it has afterwards.
template <ListField Field>
class MoveEntry : public Command {
public:
	MoveEntry(std::size_t aFrom, std::size_t aTo)
		: myFrom(aFrom)
		, myTo(aTo) {}
	void Execute(PersonFileDocument& aDocument) override {
		aDocument.MoveEntry(Field, myFrom, myTo);
	}

private:
	std::size_t myFrom;
	std::size_t myTo;
};
using MoveResidence = MoveEntry<ListField::PlacesOfResidence>;
using MovePicture = MoveEntry<ListField::Pictures>;

class AddResidence : public Command {
public:
	void Execute(PersonFileDocument& aDocument) override;
};

template <ResidencePart Part>
class EnterResidencePart : public Command {
public:
	EnterResidencePart(std::size_t aIndex, std::string aText)
		: myIndex(aIndex)
		, myText(std::move(aText)) {}
	void Execute(PersonFileDocument& aDocument) override {
		aDocument.SetResidencePart(myIndex, Part, myText);
	}

private:
	std::size_t myIndex;
	std::string myText;
};
using EnterResidenceName = EnterResidencePart<ResidencePart::Name>;
using EnterResidenceStart = EnterResidencePart<ResidencePart::StartDate>;
using EnterResidenceEnd = EnterResidencePart<ResidencePart::EndDate>;
