#pragma once

// The Data Entry Tool as its user operates it, for the end-to-end tests: the German window with
// simulated input, and the real message boxes. Only the file dialogs of the operating system, which
// are no part of the Data Entry Tool, answer by themselves.

#include <dialog_questions.hpp>
#include <german_translations.hpp>
#include <mediator.hpp>

#include <QString>
#include <QTimer>
#include <Qt>
#include <cstddef>
#include <deque>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

class QCheckBox;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QToolButton;
class QWidget;

namespace end_to_end {

using Strings = std::vector<std::string>;

// A Data Folder in the temporary folder of the operating system, removed again afterwards.
class DiskFolder {
public:
	DiskFolder();
	DiskFolder(const DiskFolder&) = delete;
	DiskFolder& operator=(const DiskFolder&) = delete;
	DiskFolder(DiskFolder&&) = delete;
	DiskFolder& operator=(DiskFolder&&) = delete;
	~DiskFolder();

	[[nodiscard]] std::filesystem::path Path() const { return myPath; }
	std::filesystem::path operator/(const std::string& aRelativePath) const;
	// Writes a file, and the folders it is in.
	void Write(const std::string& aRelativePath, const std::string& aContent) const;
	[[nodiscard]] bool IsEmpty() const;
	[[nodiscard]] std::string Read(const std::string& aRelativePath) const;

private:
	std::filesystem::path myPath;
};

// The file dialogs of the operating system, with the answers of the user.
class FileDialogs : public DialogQuestions {
public:
	std::optional<std::filesystem::path> ChoosePersonFile() override;
	std::optional<std::filesystem::path> ChoosePersonFolder() override;
	std::optional<std::filesystem::path> ChooseMedia(
		const std::filesystem::path& aPersonFolder) override;

	// What the user chooses in the next dialog; nothing cancels it, as does a missing answer.
	std::deque<std::optional<std::filesystem::path>> answers;
	int shownCount = 0;

private:
	std::optional<std::filesystem::path> PrivAnswer();
};

class DataEntryTool {
public:
	DataEntryTool();
	DataEntryTool(const DataEntryTool&) = delete;
	DataEntryTool& operator=(const DataEntryTool&) = delete;
	DataEntryTool(DataEntryTool&&) = delete;
	DataEntryTool& operator=(DataEntryTool&&) = delete;
	~DataEntryTool();

	// The answers of the user to the next file dialog, and to the next message box, by the text of
	// its button; a message box without an answer is closed.
	void Choose(const std::optional<std::filesystem::path>& aPath);
	void Answer(const QString& aButton);
	// The texts of the message boxes shown so far, and how many file dialogs were shown.
	[[nodiscard]] const Strings& Messages() const { return myMessages; }
	[[nodiscard]] int FileDialogCount() const { return myDialogs.shownCount; }
	[[nodiscard]] bool HasEnded() const { return myHasEnded; }

	// The commands of the menu "Datei", through their shortcuts, and the close button.
	void New();
	void Open(const std::filesystem::path& aPersonFile);
	void Save();
	void SaveIn(const std::filesystem::path& aPersonFolder);
	void Close();
	// Chooses an entry of a menu.
	void ChooseInMenu(const QString& aMenu, const QString& aEntry);

	// Clicks into the field with this label.
	void ClickInto(const QString& aLabel);
	// Moves the focus into the field with this label, types and, for Enter, leaves with Enter.
	void Type(const QString& aLabel, const QString& aText);
	void Enter(const QString& aLabel, const QString& aText);
	// Types into, or presses a key in, the widget that has the focus.
	void TypeText(const QString& aText);
	void Press(Qt::Key aKey, Qt::KeyboardModifiers aModifiers = Qt::NoModifier);

	// The text of a field, also of one with tags that is empty, and whether it can be used.
	[[nodiscard]] std::string TextOf(const QString& aLabel) const;
	[[nodiscard]] std::string TextWhenEmpty(const QString& aLabel) const;
	[[nodiscard]] bool IsEnabled(const QString& aLabel) const;
	// Clicks the check box "gibt es nicht" beside a field.
	void ToggleNotExisting(const QString& aLabel);
	[[nodiscard]] bool IsMarkedNotExisting(const QString& aLabel) const;

	// The tags of a field, in the order they are shown.
	[[nodiscard]] Strings Tags(const QString& aLabel) const;
	// Starts changing a tag with a double click, and clicks its ×.
	void ChangeTag(const QString& aLabel, std::size_t aIndex);
	void RemoveTag(const QString& aLabel, std::size_t aIndex);

	// A table: its button below, the cell that is being changed, and the × beside a row.
	[[nodiscard]] QPushButton* ButtonBelow(const QString& aLabel) const;
	void Click(QPushButton* aButton);
	void RemoveRow(const QString& aLabel, std::size_t aRow);

private:
	[[nodiscard]] QWidget* PrivWindow() const;
	[[nodiscard]] QWidget* PrivField(const QString& aLabel) const;
	[[nodiscard]] QCheckBox* PrivBox(const QString& aLabel) const;
	[[nodiscard]] std::vector<QWidget*> PrivTags(const QString& aLabel) const;
	// Clicks on a place of the window, as a mouse does: the widget there gets the focus, and the
	// window reacts to the press before the release.
	void PrivClick(const QWidget& aWidget);
	// Answers the message box that is shown, if there is one.
	void PrivAnswerMessageBox();
	void PrivActivate();

	GermanTranslations myTranslations;
	FileDialogs myDialogs;
	bool myHasEnded = false;
	std::deque<QString> myAnswers;
	Strings myMessages;
	QTimer myAnswering;
	Mediator myMediator;
};

} // namespace end_to_end
