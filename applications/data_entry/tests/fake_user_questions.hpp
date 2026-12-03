#pragma once

// User questions with scripted answers, for the tests of the form (docs/decisions/adr_0038.md).
// Every question and message is written into a log, so that a test checks what the user was asked
// and shown, and in which order. A question without a scripted answer cancels, and is logged as
// unexpected.

#include <person_file_document.hpp>
#include <user_questions.hpp>

#include <deque>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

class FakeUserQuestions : public UserQuestions {
public:
	// The scripted answers, taken from the front; nothing in a path answer cancels its dialog.
	std::deque<std::optional<std::filesystem::path>> personFiles;
	std::deque<std::optional<std::filesystem::path>> personFolders;
	std::deque<std::optional<std::filesystem::path>> media;
	std::deque<UnsavedAnswer> unsavedAnswers;
	std::deque<bool> personFileExistsAnswers;
	std::deque<bool> personIdAlreadyUsedAnswers;
	std::deque<bool> personFileChangedAnswers;

	// What the user was asked and shown, in order.
	std::vector<std::string> log;

	std::optional<std::filesystem::path> ChoosePersonFile() override {
		log.emplace_back("ChoosePersonFile");
		return PrivTake(personFiles, std::optional<std::filesystem::path>());
	}

	std::optional<std::filesystem::path> ChoosePersonFolder() override {
		log.emplace_back("ChoosePersonFolder");
		return PrivTake(personFolders, std::optional<std::filesystem::path>());
	}

	std::optional<std::filesystem::path> ChooseMedia(
		const std::filesystem::path& aPersonFolder) override {
		log.push_back("ChooseMedia " + aPersonFolder.u8string());
		return PrivTake(media, std::optional<std::filesystem::path>());
	}

	UnsavedAnswer AskUnsavedChanges(
		const std::optional<std::filesystem::path>& aPersonFile) override {
		log.push_back(
			"AskUnsavedChanges " + (aPersonFile ? aPersonFile->u8string() : "new person"));
		return PrivTake(unsavedAnswers, UnsavedAnswer::Cancel);
	}

	bool AskPersonFileExists(const std::filesystem::path& aPersonFile) override {
		log.push_back("AskPersonFileExists " + aPersonFile.u8string());
		return PrivTake(personFileExistsAnswers, false);
	}

	bool AskPersonIdAlreadyUsed(long long aPersonId, const std::filesystem::path& aOtherPersonFile)
		override {
		log.push_back(
			"AskPersonIdAlreadyUsed " + std::to_string(aPersonId) + " "
			+ aOtherPersonFile.u8string());
		return PrivTake(personIdAlreadyUsedAnswers, false);
	}

	bool AskPersonFileChanged(const std::filesystem::path& aPersonFile) override {
		log.push_back("AskPersonFileChanged " + aPersonFile.u8string());
		return PrivTake(personFileChangedAnswers, false);
	}

	void ShowOtherFormatVersion(const std::filesystem::path& aPersonFile) override {
		log.push_back("ShowOtherFormatVersion " + aPersonFile.u8string());
	}

	void ShowNoPersonFile(const std::filesystem::path& aPersonFile) override {
		log.push_back("ShowNoPersonFile " + aPersonFile.u8string());
	}

	void ShowFileNotReadable(const std::filesystem::path& aPersonFile) override {
		log.push_back("ShowFileNotReadable " + aPersonFile.u8string());
	}

	void ShowHiddenFields(const std::filesystem::path& aPersonFile, const HiddenFields& aHidden)
		override {
		log.push_back(
			"ShowHiddenFields " + aPersonFile.u8string() + " "
			+ std::to_string(aHidden.texts.size()) + " texts, "
			+ std::to_string(aHidden.lists.size()) + " lists");
	}

	void ShowPersonIdMissing() override { log.emplace_back("ShowPersonIdMissing"); }

	void ShowSavingFailed(const std::filesystem::path& aPersonFile) override {
		log.push_back("ShowSavingFailed " + aPersonFile.u8string());
	}

	void ShowMediaOutsidePersonFolder(
		const std::filesystem::path& aMedia,
		const std::filesystem::path& aPersonFolder) override {
		log.push_back(
			"ShowMediaOutsidePersonFolder " + aMedia.u8string() + " " + aPersonFolder.u8string());
	}

	void ShowAbout() override { log.emplace_back("ShowAbout"); }

private:
	template <class T>
	T PrivTake(std::deque<T>& aAnswers, T aCancel) {
		if (aAnswers.empty()) {
			log.emplace_back("unexpected: no scripted answer");
			return aCancel;
		}
		T answer = aAnswers.front();
		aAnswers.pop_front();
		return answer;
	}
};
