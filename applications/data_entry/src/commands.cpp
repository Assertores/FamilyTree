#include "commands.hpp"

#include "person_file_document.hpp"
#include "person_id_search.hpp"
#include "user_questions.hpp"

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>

namespace {

std::size_t
PrivCount(const TextList& aList) {
	return aList.has_value() ? aList->size() : 0;
}

std::size_t
PrivTextCount(const PersonFileDetails& aDetails, ListField aField) {
	switch (aField) {
	case ListField::FirstNames:
		return PrivCount(aDetails.firstNames);
	case ListField::LastNames:
		return PrivCount(aDetails.lastNames);
	case ListField::Professions:
		return PrivCount(aDetails.professions);
	case ListField::Pictures:
		return aDetails.pictures.size();
	case ListField::PlacesOfResidence:
		return 0; // no list of texts
	}
	return 0; // a value outside the enum
}

// The path of aMedia relative to aPersonFolder, with ".." and symbolic links resolved; nothing if
// it is not within the folder (docs/decisions/adr_0038.md).
std::optional<std::string>
PrivReference(const std::filesystem::path& aMedia, const std::filesystem::path& aPersonFolder) {
	std::error_code error;
	const auto media = std::filesystem::weakly_canonical(aMedia, error);
	if (error) {
		return std::nullopt;
	}
	const auto folder = std::filesystem::weakly_canonical(aPersonFolder, error);
	if (error) {
		return std::nullopt;
	}
	// Empty for another drive of Windows.
	const auto relative = media.lexically_relative(folder);
	if (relative.empty() || *relative.begin() == ".." || relative == ".") {
		return std::nullopt;
	}
	return relative.generic_u8string();
}

// Whether writing aPersonFile would replace a file other than the current Person File.
bool
PrivReplacesAnother(
	const std::filesystem::path& aPersonFile,
	const std::optional<std::filesystem::path>& aCurrent) {
	std::error_code error;
	if (!std::filesystem::exists(aPersonFile, error)) {
		return false;
	}
	if (!aCurrent.has_value()) {
		return true;
	}
	// The current one may have been deleted meanwhile; then it is another file.
	return !std::filesystem::equivalent(aPersonFile, *aCurrent, error);
}

} // namespace

FileCommand::FileCommand(FileActions& aActions, UserQuestions& aQuestions)
	: myActions(aActions)
	, myQuestions(aQuestions) {}

bool
FileCommand::SaveFlow(PersonFileDocument& aDocument, bool aChooseFolder) {
	myActions.CommitPendingInput();
	const auto personId = aDocument.Details().id;
	if (!personId.has_value()) {
		myQuestions.ShowPersonIdMissing();
		return false;
	}
	std::optional<std::filesystem::path> personFile = myActions.PersonFile();
	if (aChooseFolder || !personFile.has_value()) {
		const auto folder = myQuestions.ChoosePersonFolder();
		if (!folder.has_value()) {
			return false;
		}
		personFile = PersonFileIn(*folder);
		if (PrivReplacesAnother(*personFile, myActions.PersonFile())) {
			const bool replace = myQuestions.AskPersonFileExists(*personFile);
			if (!replace) {
				return false;
			}
		}
	}
	const auto other = FindOtherPersonFile(personFile->parent_path(), *personId);
	if (other.has_value()) {
		const bool saveAnyway = myQuestions.AskPersonIdAlreadyUsed(*personId, *other);
		if (!saveAnyway) {
			return false;
		}
	}
	// Last, so that as little time as possible passes until the file is written. Replacing another
	// Person File was asked about above.
	if (!PrivReplacesAnother(*personFile, myActions.PersonFile())
		&& aDocument.IsChangedOnDisk(*personFile)) {
		const bool replace = myQuestions.AskPersonFileChanged(*personFile);
		if (!replace) {
			return false;
		}
	}
	if (!aDocument.Save(*personFile)) {
		myQuestions.ShowSavingFailed(*personFile);
		return false;
	}
	myActions.SavedTo(*personFile);
	return true;
}

bool
FileCommand::LeaveCurrentPerson(PersonFileDocument& aDocument) {
	myActions.CommitPendingInput();
	if (!aDocument.IsDirty()) {
		return true;
	}
	switch (myQuestions.AskUnsavedChanges(myActions.PersonFile())) {
	case UnsavedAnswer::Save:
		return SaveFlow(aDocument, false);
	case UnsavedAnswer::Discard:
		return true;
	case UnsavedAnswer::Cancel:
		return false;
	}
	return false; // a value outside the enum discards nothing
}

NewCommand::NewCommand(FileActions& aActions, UserQuestions& aQuestions)
	: FileCommand(aActions, aQuestions) {}

void
NewCommand::Execute(PersonFileDocument& aDocument) {
	if (!LeaveCurrentPerson(aDocument)) {
		return;
	}
	Actions().New();
}

OpenCommand::OpenCommand(FileActions& aActions, UserQuestions& aQuestions)
	: FileCommand(aActions, aQuestions) {}

void
OpenCommand::Execute(PersonFileDocument& aDocument) {
	if (!LeaveCurrentPerson(aDocument)) {
		return;
	}
	const auto personFile = Questions().ChoosePersonFile();
	if (!personFile.has_value()) {
		return;
	}
	switch (Actions().Open(*personFile)) {
	case OpenResult::Opened: {
		// Entering something there would discard a value the user never saw
		// (docs/requirements/req_0056.md).
		const HiddenFields hidden = aDocument.Hidden();
		if (!hidden.IsEmpty()) {
			Questions().ShowHiddenFields(*personFile, hidden);
		}
		return;
	}
	case OpenResult::Unreadable:
		Questions().ShowFileNotReadable(*personFile);
		return;
	case OpenResult::NoPersonFile:
		Questions().ShowNoPersonFile(*personFile);
		return;
	case OpenResult::OtherFormatVersion:
		Questions().ShowOtherFormatVersion(*personFile);
		return;
	}
}

SaveCommand::SaveCommand(FileActions& aActions, UserQuestions& aQuestions)
	: FileCommand(aActions, aQuestions) {}

void
SaveCommand::Execute(PersonFileDocument& aDocument) {
	// The save flow told the user why nothing was written, and nothing follows from it here.
	(void)SaveFlow(aDocument, false);
}

SaveAsCommand::SaveAsCommand(FileActions& aActions, UserQuestions& aQuestions)
	: FileCommand(aActions, aQuestions) {}

void
SaveAsCommand::Execute(PersonFileDocument& aDocument) {
	// As in SaveCommand.
	(void)SaveFlow(aDocument, true);
}

CloseCommand::CloseCommand(FileActions& aActions, UserQuestions& aQuestions)
	: FileCommand(aActions, aQuestions) {}

void
CloseCommand::Execute(PersonFileDocument& aDocument) {
	if (!LeaveCurrentPerson(aDocument)) {
		return;
	}
	Actions().Close();
}

AboutCommand::AboutCommand(FileActions& aActions, UserQuestions& aQuestions)
	: FileCommand(aActions, aQuestions) {}

void
AboutCommand::Execute(PersonFileDocument& /*aDocument*/) {
	Questions().ShowAbout();
}

MediaCommand::MediaCommand(FileActions& aActions, UserQuestions& aQuestions)
	: FileCommand(aActions, aQuestions) {}

std::optional<std::string>
MediaCommand::ChooseReference() {
	const auto personFile = Actions().PersonFile();
	if (!personFile.has_value()) {
		return std::nullopt; // the Media are disabled until the first save
	}
	const std::filesystem::path personFolder = personFile->parent_path();
	const auto media = Questions().ChooseMedia(personFolder);
	if (!media.has_value()) {
		return std::nullopt;
	}
	const auto reference = PrivReference(*media, personFolder);
	if (!reference.has_value()) {
		Questions().ShowMediaOutsidePersonFolder(*media, personFolder);
	}
	return reference;
}

ChooseRecording::ChooseRecording(FileActions& aActions, UserQuestions& aQuestions)
	: MediaCommand(aActions, aQuestions) {}

void
ChooseRecording::Execute(PersonFileDocument& aDocument) {
	const auto reference = ChooseReference();
	if (!reference.has_value()) {
		return;
	}
	aDocument.SetText(TextField::Recording, *reference);
	Actions().MediaChanged();
}

AddPicture::AddPicture(FileActions& aActions, UserQuestions& aQuestions)
	: MediaCommand(aActions, aQuestions) {}

void
AddPicture::Execute(PersonFileDocument& aDocument) {
	const auto reference = ChooseReference();
	if (!reference.has_value()) {
		return;
	}
	AppendText(aDocument, ListField::Pictures, *reference);
	Actions().MediaChanged();
}

SetPersonId::SetPersonId(std::optional<long long> aPersonId)
	: myPersonId(aPersonId) {}

void
SetPersonId::Execute(PersonFileDocument& aDocument) {
	aDocument.SetId(myPersonId);
}

void
ClearRecording::Execute(PersonFileDocument& aDocument) {
	aDocument.SetText(TextField::Recording, std::string());
}

void
AddResidence::Execute(PersonFileDocument& aDocument) {
	aDocument.AppendEntry(ListField::PlacesOfResidence);
}

void
AppendText(PersonFileDocument& aDocument, ListField aField, const std::string& aText) {
	aDocument.AppendEntry(aField);
	const std::size_t count = PrivTextCount(aDocument.Details(), aField);
	if (count == 0) {
		return; // the Places of Residence, whose entries are no texts
	}
	aDocument.SetEntry(aField, count - 1, aText);
}
