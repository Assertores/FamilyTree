#pragma once

// The user questions as dialogs of the operating system and message boxes
// (docs/user_interface.md#messages).

#include "person_file_document.hpp"
#include "user_questions.hpp"

#include <QCoreApplication>
#include <QString>
#include <filesystem>
#include <optional>

class DialogQuestions : public UserQuestions {
	Q_DECLARE_TR_FUNCTIONS(DialogQuestions)

public:
	std::optional<std::filesystem::path> ChoosePersonFile() override;
	std::optional<std::filesystem::path> ChoosePersonFolder() override;
	std::optional<std::filesystem::path> ChooseMedia(
		const std::filesystem::path& aPersonFolder) override;

	UnsavedAnswer AskUnsavedChanges(
		const std::optional<std::filesystem::path>& aPersonFile) override;
	bool AskPersonFileExists(const std::filesystem::path& aPersonFile) override;
	bool AskPersonIdAlreadyUsed(long long aPersonId, const std::filesystem::path& aOtherPersonFile)
		override;
	bool AskPersonFileChanged(const std::filesystem::path& aPersonFile) override;

	void ShowOtherFormatVersion(const std::filesystem::path& aPersonFile) override;
	void ShowNoPersonFile(const std::filesystem::path& aPersonFile) override;
	void ShowFileNotReadable(const std::filesystem::path& aPersonFile) override;
	void ShowHiddenFields(const std::filesystem::path& aPersonFile, const HiddenFields& aHidden)
		override;
	void ShowPersonIdMissing() override;
	void ShowSavingFailed(const std::filesystem::path& aPersonFile) override;
	void ShowMediaOutsidePersonFolder(
		const std::filesystem::path& aMedia,
		const std::filesystem::path& aPersonFolder) override;
	void ShowAbout() override;

private:
	// The name of a field, as its label shows it.
	static QString PrivName(TextField aField);
	static QString PrivName(ListField aField);
};
