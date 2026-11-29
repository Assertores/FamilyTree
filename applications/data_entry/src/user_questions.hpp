#pragma once

// The file dialogs and message boxes of the Data Entry Tool (docs/decisions/adr_0038.md), one
// function each, with what its text names (docs/user_interface.md#messages). Implemented with the
// dialogs of Qt, and by a fake with scripted answers in the tests.

#include "person_file_document.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>

enum class UnsavedAnswer : std::uint8_t { Save, Discard, Cancel };

class UserQuestions {
public:
	UserQuestions() = default;
	UserQuestions(const UserQuestions&) = delete;
	UserQuestions& operator=(const UserQuestions&) = delete;
	UserQuestions(UserQuestions&&) = delete;
	UserQuestions& operator=(UserQuestions&&) = delete;
	virtual ~UserQuestions() = default;

	// Each returns nothing if the user cancelled the dialog.
	virtual std::optional<std::filesystem::path> ChoosePersonFile() = 0;
	virtual std::optional<std::filesystem::path> ChoosePersonFolder() = 0;
	virtual std::optional<std::filesystem::path> ChooseMedia(
		const std::filesystem::path& aPersonFolder) = 0;

	// Without a Person File, the message Unsaved New Person.
	virtual UnsavedAnswer AskUnsavedChanges(
		const std::optional<std::filesystem::path>& aPersonFile) = 0;
	// Whether the user chose Replace.
	virtual bool AskPersonFileExists(const std::filesystem::path& aPersonFile) = 0;
	// Whether the user chose Save Anyway.
	virtual bool AskPersonIdAlreadyUsed(
		long long aPersonId,
		const std::filesystem::path& aOtherPersonFile) = 0;
	// Whether the user chose Replace.
	virtual bool AskPersonFileChanged(const std::filesystem::path& aPersonFile) = 0;

	virtual void ShowOtherFormatVersion(const std::filesystem::path& aPersonFile) = 0;
	virtual void ShowNoPersonFile(const std::filesystem::path& aPersonFile) = 0;
	virtual void ShowFileNotReadable(const std::filesystem::path& aPersonFile) = 0;
	virtual void ShowHiddenFields(
		const std::filesystem::path& aPersonFile,
		const HiddenFields& aHidden) = 0;
	virtual void ShowPersonIdMissing() = 0;
	virtual void ShowSavingFailed(const std::filesystem::path& aPersonFile) = 0;
	virtual void ShowMediaOutsidePersonFolder(
		const std::filesystem::path& aMedia,
		const std::filesystem::path& aPersonFolder) = 0;
	virtual void ShowAbout() = 0;
};
