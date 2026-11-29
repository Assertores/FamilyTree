#pragma once

// The user questions as dialogs of the operating system, message boxes and the window Warnings
// (docs/user_interface.md#messages-1).

#include "context_adapter.hpp"
#include "user_questions.hpp"

#include <QCoreApplication>
#include <QPointer>
#include <QString>
#include <QWidget>
#include <filesystem>
#include <optional>
#include <vector>

// Remembers the Data Folder in the settings of the application, so that it has to have a name.
class DialogQuestions : public UserQuestions {
	Q_DECLARE_TR_FUNCTIONS(DialogQuestions)

public:
	std::optional<std::filesystem::path> ChooseDataFolder() override;
	void DataFolderOpened(const std::filesystem::path& aDataFolder) override;

	FailureAnswer ShowNotReadable(const std::filesystem::path& aDataFolder, bool aHasReports)
		override;
	FailureAnswer ShowConflictingRelations(
		const std::filesystem::path& aDataFolder,
		bool aHasReports) override;
	FailureAnswer ShowOpeningFailed(const std::filesystem::path& aDataFolder, bool aHasReports)
		override;
	FailureAnswer ShowNoPersons(const std::filesystem::path& aDataFolder, bool aHasReports)
		override;

	void ShowWarnings(const std::vector<QuestionReport>& aReports) override;
	void ShowAbout() override;

private:
	static FailureAnswer
	PrivShowFailure(const QString& aText, bool aHasReports, bool aOffersAnother);

	// Nothing after the user closed it.
	QPointer<QWidget> myWarnings;
};
