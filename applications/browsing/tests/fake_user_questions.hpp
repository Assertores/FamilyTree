#pragma once

// User questions with scripted answers, for the tests of the window (docs/decisions/adr_0043.md).
// Every question and message is written into a log, so that a test checks what the user was asked
// and shown, and in which order. A question without a scripted answer cancels, and is logged as
// unexpected.

#include <context_adapter.hpp>
#include <user_questions.hpp>

#include <deque>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

class FakeUserQuestions : public UserQuestions {
public:
	// The scripted answers, taken from the front; no folder cancels the dialog.
	std::deque<std::optional<std::filesystem::path>> dataFolders;
	std::deque<FailureAnswer> failureAnswers;

	// What the user was asked and shown, in order; a Data Folder by its name.
	std::vector<std::string> log;
	// What the window Warnings shows.
	std::vector<QuestionReport> warnings;

	std::optional<std::filesystem::path> ChooseDataFolder() override {
		log.emplace_back("ChooseDataFolder");
		if (dataFolders.empty()) {
			PrivLogUnexpected();
			return std::nullopt;
		}
		const std::optional<std::filesystem::path> answer = dataFolders.front();
		dataFolders.pop_front();
		return answer;
	}

	void DataFolderOpened(const std::filesystem::path& aDataFolder) override {
		log.push_back("DataFolderOpened " + aDataFolder.filename().u8string());
	}

	FailureAnswer ShowNotReadable(const std::filesystem::path& aDataFolder, bool aHasReports)
		override {
		return PrivAnswer("ShowNotReadable", aDataFolder, aHasReports);
	}

	FailureAnswer ShowConflictingRelations(
		const std::filesystem::path& aDataFolder,
		bool aHasReports) override {
		return PrivAnswer("ShowConflictingRelations", aDataFolder, aHasReports);
	}

	FailureAnswer ShowOpeningFailed(const std::filesystem::path& aDataFolder, bool aHasReports)
		override {
		return PrivAnswer("ShowOpeningFailed", aDataFolder, aHasReports);
	}

	FailureAnswer ShowNoPersons(const std::filesystem::path& aDataFolder, bool aHasReports)
		override {
		return PrivAnswer("ShowNoPersons", aDataFolder, aHasReports);
	}

	void ShowWarnings(const std::vector<QuestionReport>& aReports) override {
		log.emplace_back("ShowWarnings");
		warnings = aReports;
	}

	void ShowAbout() override { log.emplace_back("ShowAbout"); }

private:
	void PrivLogUnexpected() { log.emplace_back("unexpected: no scripted answer"); }

	FailureAnswer PrivAnswer(
		const std::string& aMessage,
		const std::filesystem::path& aDataFolder,
		bool aHasReports) {
		log.push_back(
			aMessage + " " + aDataFolder.filename().u8string()
			+ (aHasReports ? " with reports" : ""));
		if (failureAnswers.empty()) {
			PrivLogUnexpected();
			return FailureAnswer::Ok;
		}
		const FailureAnswer answer = failureAnswers.front();
		failureAnswers.pop_front();
		return answer;
	}
};
