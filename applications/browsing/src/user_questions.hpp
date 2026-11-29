#pragma once

// The folder dialog, the message boxes and the window Warnings of the Browsing Application
// (docs/decisions/adr_0043.md), one function each, with what its text names
// (docs/user_interface.md#messages-1). Implemented with the dialogs of Qt, and by a fake with
// scripted answers in the tests.

#include "context_adapter.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

// What the user chose in a message about a Data Folder that was not opened.
enum class FailureAnswer : std::uint8_t { Ok, Show, ChooseAnother };

class UserQuestions {
public:
	UserQuestions() = default;
	UserQuestions(const UserQuestions&) = delete;
	UserQuestions& operator=(const UserQuestions&) = delete;
	UserQuestions(UserQuestions&&) = delete;
	UserQuestions& operator=(UserQuestions&&) = delete;
	virtual ~UserQuestions() = default;

	// Nothing if the user cancelled the dialog.
	virtual std::optional<std::filesystem::path> ChooseDataFolder() = 0;
	// The next folder dialog starts there, and the window Warnings, about another one, closes.
	virtual void DataFolderOpened(const std::filesystem::path& aDataFolder) = 0;

	// Each offers to show the reports only if there are any.
	virtual FailureAnswer ShowNotReadable(
		const std::filesystem::path& aDataFolder,
		bool aHasReports) = 0;
	virtual FailureAnswer ShowConflictingRelations(
		const std::filesystem::path& aDataFolder,
		bool aHasReports) = 0;
	virtual FailureAnswer ShowOpeningFailed(
		const std::filesystem::path& aDataFolder,
		bool aHasReports) = 0;
	// The only one that offers to choose another folder.
	virtual FailureAnswer ShowNoPersons(
		const std::filesystem::path& aDataFolder,
		bool aHasReports) = 0;

	// Returns at once, while the window stays open.
	virtual void ShowWarnings(const std::vector<QuestionReport>& aReports) = 0;
	virtual void ShowAbout() = 0;
};
