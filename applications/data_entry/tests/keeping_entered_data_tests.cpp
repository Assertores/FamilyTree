// Unit tests of the form of the Data Entry Tool for keeping entered data. They run the commands
// through the Mediator with scripted answers to the user questions (docs/decisions/adr_0038.md).

#include "keeping_entered_data_tests.hpp"

#include "fake_user_questions.hpp"
#include "form_test_support.hpp"

#include <check.hpp>
#include <commands.hpp>
#include <mediator.hpp>
#include <person_file_document.hpp>
#include <qtestkeyboard.h>
#include <qtestsupport_widgets.h>
#include <support/test_support.hpp>
#include <user_questions.hpp>

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <QWidget>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace {

using Strings = std::vector<std::string>;

// A Data Folder in the temporary folder of the operating system, removed again afterwards.
class DiskFolder {
public:
	DiskFolder()
		: myPath(std::filesystem::temp_directory_path() / "family_tree_data_entry_form_test") {
		std::filesystem::remove_all(myPath);
		std::filesystem::create_directories(myPath);
	}
	DiskFolder(const DiskFolder&) = delete;
	DiskFolder& operator=(const DiskFolder&) = delete;
	DiskFolder(DiskFolder&&) = delete;
	DiskFolder& operator=(DiskFolder&&) = delete;
	// Only running out of memory can still throw here, which may end the run.
	// NOLINTNEXTLINE(bugprone-exception-escape)
	~DiskFolder() {
		// A folder that cannot be removed is left behind; the next run removes it.
		std::error_code ignored;
		std::filesystem::remove_all(myPath, ignored);
	}

	std::filesystem::path operator/(const std::string& aRelativePath) const {
		// In the separators of the system, as the paths the form builds itself.
		return (myPath / std::filesystem::u8path(aRelativePath)).lexically_normal();
	}

	void Write(const std::string& aRelativePath, const std::string& aContent) const {
		const auto path = *this / aRelativePath;
		std::filesystem::create_directories(path.parent_path());
		std::ofstream(path, std::ios::binary) << aContent;
	}

	[[nodiscard]] std::string Read(const std::string& aRelativePath) const {
		const std::ifstream file(*this / aRelativePath, std::ios::binary);
		std::stringstream content;
		content << file.rdbuf();
		return content.str();
	}

private:
	std::filesystem::path myPath;
};

// Enters a Person the way the user would, through the commands of the widgets.
void
EnterAnna(Form& aForm) {
	aForm.Execute(SetPersonId(19));
	aForm.Execute(CommitFirstName("Anna"));
}

// A Person File on disk, opened in the form: "Anna" with the Person Id 19.
void
OpenAnna(const DiskFolder& aDisk, Form& aForm) {
	aDisk.Write("19_Anna/data.json", test::PersonFile(19, R"("FirstNames": ["Anna"])"));
	aForm.questions.personFiles.emplace_back(aDisk / "19_Anna/data.json");
	aForm.Run<OpenCommand>();
	aForm.questions.log.clear();
}

std::optional<PersonFileDetails>
Reopen(const std::filesystem::path& aPath) {
	PersonFileDocument document;
	if (PersonFileDocument::Open(aPath, document) != OpenResult::Opened) {
		return std::nullopt;
	}
	return document.Details();
}

// The input widget that a label of the main window names, through the label's buddy.
QWidget*
InputLabelled(const QWidget& aWindow, const QString& aLabel) {
	for (const QLabel* label : aWindow.findChildren<QLabel*>()) {
		if (label->text() == aLabel) {
			return label->buddy();
		}
	}
	return nullptr;
}

// docs/requirements/req_0056.md, docs/features/ftr_0008.md#leaving-unsaved-changes
bool
ClosingAsksBeforeDiscardingANewPerson() {
	Form form;
	EnterAnna(form);
	form.questions.unsavedAnswers.push_back(UnsavedAnswer::Cancel);
	form.Run<CloseCommand>();
	CHECK(form.questions.log, Strings{"AskUnsavedChanges new person"});
	CHECK(form.ended, false);
	CHECK(form.Details().firstNames, TextList(Strings{"Anna"}));
	CHECK(form.IsDirty(), true);
	return true;
}

// docs/requirements/req_0056.md, docs/features/ftr_0008.md#leaving-unsaved-changes
bool
CancellingTheQuestionKeepsTheChangesOfAnOpenedPersonFile() {
	const DiskFolder disk;
	Form form;
	OpenAnna(disk, form);
	const std::string before = disk.Read("19_Anna/data.json");
	form.Execute(EnterDateOfDeath("1921"));
	form.questions.unsavedAnswers.push_back(UnsavedAnswer::Cancel);
	form.Run<CloseCommand>();
	CHECK(
		form.questions.log,
		(Strings{"AskUnsavedChanges " + (disk / "19_Anna/data.json").u8string()}));
	CHECK(form.ended, false);
	CHECK(form.Details().dateOfDeath, Text("1921"));
	CHECK(disk.Read("19_Anna/data.json"), before);
	return true;
}

// docs/requirements/req_0056.md, docs/features/ftr_0008.md#leaving-unsaved-changes
bool
DiscardingLeavesThePersonFileAsItWas() {
	const DiskFolder disk;
	Form form;
	OpenAnna(disk, form);
	const std::string before = disk.Read("19_Anna/data.json");
	form.Execute(EnterDateOfDeath("1921"));
	form.questions.unsavedAnswers.push_back(UnsavedAnswer::Discard);
	form.Run<CloseCommand>();
	CHECK(form.ended, true);
	CHECK(disk.Read("19_Anna/data.json"), before);
	return true;
}

// docs/requirements/req_0056.md, docs/features/ftr_0008.md#leaving-unsaved-changes
bool
SavingWhenClosingWritesTheChanges() {
	const DiskFolder disk;
	Form form;
	OpenAnna(disk, form);
	form.Execute(EnterDateOfDeath("1921"));
	form.questions.unsavedAnswers.push_back(UnsavedAnswer::Save);
	form.Run<CloseCommand>();
	CHECK(
		form.questions.log,
		(Strings{"AskUnsavedChanges " + (disk / "19_Anna/data.json").u8string()}));
	CHECK(form.ended, true);
	const auto saved = Reopen(disk / "19_Anna/data.json");
	CHECK(saved.has_value(), true);
	CHECK(saved->dateOfDeath, Text("1921"));
	CHECK(saved->firstNames, TextList(Strings{"Anna"}));
	return true;
}

// docs/requirements/req_0056.md
bool
ClosingWithoutChangesDoesNotAsk() {
	const DiskFolder disk;
	Form form;
	OpenAnna(disk, form);
	form.Run<CloseCommand>();
	CHECK(form.questions.log, (Strings{}));
	CHECK(form.ended, true);
	return true;
}

// docs/requirements/req_0056.md
bool
NewKeepsThePersonWhenTheFolderDialogIsCancelled() {
	Form form;
	EnterAnna(form);
	form.questions.unsavedAnswers.push_back(UnsavedAnswer::Save);
	form.questions.personFolders.emplace_back(std::nullopt);
	form.Run<NewCommand>();
	CHECK(form.questions.log, (Strings{"AskUnsavedChanges new person", "ChoosePersonFolder"}));
	CHECK(form.Details().firstNames, TextList(Strings{"Anna"}));
	CHECK(form.IsDirty(), true);
	return true;
}

// docs/requirements/req_0056.md, docs/decisions/adr_0038.md
bool
DiscardingAndCancellingTheOpenDialogKeepsTheForm() {
	Form form;
	EnterAnna(form);
	form.questions.unsavedAnswers.push_back(UnsavedAnswer::Discard);
	form.questions.personFiles.emplace_back(std::nullopt);
	form.Run<OpenCommand>();
	CHECK(form.questions.log, (Strings{"AskUnsavedChanges new person", "ChoosePersonFile"}));
	CHECK(form.Details().firstNames, TextList(Strings{"Anna"}));
	CHECK(form.IsDirty(), true);
	return true;
}

// docs/requirements/req_0056.md, docs/features/ftr_0008.md#opening-a-file-that-is-no-person-file
bool
AFailedOpenKeepsTheForm() {
	const DiskFolder disk;
	disk.Write("1_Karl/data.json", "[1, 2]");
	Form form;
	EnterAnna(form);
	form.questions.unsavedAnswers.push_back(UnsavedAnswer::Discard);
	form.questions.personFiles.emplace_back(disk / "1_Karl/data.json");
	form.Run<OpenCommand>();
	CHECK(
		form.questions.log,
		(Strings{
			"AskUnsavedChanges new person",
			"ChoosePersonFile",
			"ShowNoPersonFile " + (disk / "1_Karl/data.json").u8string()}));
	CHECK(form.Details().firstNames, TextList(Strings{"Anna"}));
	CHECK(form.mediator.PersonFile().has_value(), false);
	return true;
}

// docs/requirements/req_0056.md, docs/features/ftr_0008.md#opening-a-file-that-cannot-be-read
bool
AnUnreadableFileKeepsTheForm() {
	const DiskFolder disk;
	Form form;
	EnterAnna(form);
	form.questions.unsavedAnswers.push_back(UnsavedAnswer::Discard);
	form.questions.personFiles.emplace_back(disk / "missing/data.json");
	form.Run<OpenCommand>();
	CHECK(
		form.questions.log,
		(Strings{
			"AskUnsavedChanges new person",
			"ChoosePersonFile",
			"ShowFileNotReadable " + (disk / "missing/data.json").u8string()}));
	CHECK(form.Details().firstNames, TextList(Strings{"Anna"}));
	return true;
}

// docs/requirements/req_0056.md, docs/features/ftr_0007.md#saving-without-a-person-id
bool
SavingWithoutAPersonIdKeepsTheForm() {
	Form form;
	form.Execute(CommitFirstName("Anna"));
	form.Run<SaveCommand>();
	CHECK(form.questions.log, (Strings{"ShowPersonIdMissing"}));
	CHECK(form.Details().firstNames, TextList(Strings{"Anna"}));
	CHECK(form.IsDirty(), true);
	CHECK(form.mediator.PersonFile().has_value(), false);
	return true;
}

// docs/requirements/req_0056.md, docs/features/ftr_0007.md#saving-fails
bool
AFailedSaveKeepsTheForm() {
	const DiskFolder disk;
	// A file where the Person Folder would have to be, so that writing into it fails.
	disk.Write("19_Anna", "not a folder");
	Form form;
	EnterAnna(form);
	form.questions.personFolders.emplace_back(disk / "19_Anna");
	form.Run<SaveCommand>();
	CHECK(
		form.questions.log,
		(Strings{
			"ChoosePersonFolder",
			"ShowSavingFailed " + (disk / "19_Anna/data.json").u8string()}));
	CHECK(form.Details().firstNames, TextList(Strings{"Anna"}));
	CHECK(form.IsDirty(), true);
	CHECK(form.mediator.PersonFile().has_value(), false);
	return true;
}

// docs/requirements/req_0056.md, docs/features/ftr_0007.md#saving-with-a-person-id-already-in-use
bool
CancellingAtAPersonIdAlreadyUsedKeepsTheForm() {
	const DiskFolder disk;
	disk.Write("7_Karl_Huber/data.json", test::PersonFile(19));
	Form form;
	EnterAnna(form);
	form.questions.personFolders.emplace_back(disk / "19_Anna");
	form.questions.personIdAlreadyUsedAnswers.push_back(false);
	form.Run<SaveCommand>();
	CHECK(
		form.questions.log,
		(Strings{
			"ChoosePersonFolder",
			"AskPersonIdAlreadyUsed 19 " + (disk / "7_Karl_Huber/data.json").u8string()}));
	CHECK(std::filesystem::exists(disk / "19_Anna/data.json"), false);
	CHECK(form.Details().firstNames, TextList(Strings{"Anna"}));
	CHECK(form.IsDirty(), true);
	return true;
}

// docs/requirements/req_0056.md, docs/features/ftr_0007.md#saving-with-a-person-id-already-in-use
bool
SavingAnywayWritesThePersonFile() {
	const DiskFolder disk;
	disk.Write("7_Karl_Huber/data.json", test::PersonFile(19));
	Form form;
	EnterAnna(form);
	form.questions.personFolders.emplace_back(disk / "19_Anna");
	form.questions.personIdAlreadyUsedAnswers.push_back(true);
	form.Run<SaveCommand>();
	const auto saved = Reopen(disk / "19_Anna/data.json");
	CHECK(saved.has_value(), true);
	CHECK(saved->firstNames, TextList(Strings{"Anna"}));
	CHECK(form.IsDirty(), false);
	CHECK(form.mediator.PersonFile(), std::optional(disk / "19_Anna/data.json"));
	return true;
}

// docs/requirements/req_0056.md,
// docs/features/ftr_0007.md#saving-into-a-person-folder-that-is-already-used
bool
CancellingAtAPersonFileThatExistsKeepsIt() {
	const DiskFolder disk;
	disk.Write("7_Karl_Huber/data.json", test::PersonFile(7));
	const std::string before = disk.Read("7_Karl_Huber/data.json");
	Form form;
	EnterAnna(form);
	form.questions.personFolders.emplace_back(disk / "7_Karl_Huber");
	form.questions.personFileExistsAnswers.push_back(false);
	form.Run<SaveCommand>();
	CHECK(
		form.questions.log,
		(Strings{
			"ChoosePersonFolder",
			"AskPersonFileExists " + (disk / "7_Karl_Huber/data.json").u8string()}));
	CHECK(disk.Read("7_Karl_Huber/data.json"), before);
	CHECK(form.Details().firstNames, TextList(Strings{"Anna"}));
	CHECK(form.IsDirty(), true);
	CHECK(form.mediator.PersonFile().has_value(), false);
	return true;
}

// docs/requirements/req_0056.md,
// docs/features/ftr_0007.md#saving-into-a-person-folder-that-is-already-used
bool
ReplacingWritesThePersonFile() {
	const DiskFolder disk;
	disk.Write("7_Karl_Huber/data.json", test::PersonFile(7));
	Form form;
	EnterAnna(form);
	form.questions.personFolders.emplace_back(disk / "7_Karl_Huber");
	form.questions.personFileExistsAnswers.push_back(true);
	form.Run<SaveCommand>();
	const auto saved = Reopen(disk / "7_Karl_Huber/data.json");
	CHECK(saved.has_value(), true);
	CHECK(saved->id, std::optional<long long>(19));
	CHECK(form.IsDirty(), false);
	return true;
}

// docs/requirements/req_0056.md, docs/decisions/adr_0038.md
bool
SavingIntoItsOwnPersonFolderDoesNotAsk() {
	const DiskFolder disk;
	Form form;
	OpenAnna(disk, form);
	form.Execute(EnterDateOfDeath("1921"));
	form.questions.personFolders.emplace_back(disk / "19_Anna");
	form.Run<SaveAsCommand>();
	CHECK(form.questions.log, (Strings{"ChoosePersonFolder"}));
	CHECK(form.IsDirty(), false);
	return true;
}

// docs/requirements/req_0056.md, docs/decisions/adr_0038.md
bool
ATagTypedWithoutEnterIsSavedWhenClosing() {
	const DiskFolder disk;
	Form form;
	form.Execute(SetPersonId(19));
	QWidget& window = form.mediator.Window();
	window.show();
	window.activateWindow();
	CHECK(QTest::qWaitForWindowActive(&window), true);
	QWidget* firstNames = InputLabelled(window, QStringLiteral("First Names:"));
	CHECK(firstNames != nullptr, true);
	firstNames->setFocus();
	QTest::keyClicks(firstNames, QStringLiteral("Rosa"));
	form.questions.unsavedAnswers.push_back(UnsavedAnswer::Save);
	form.questions.personFolders.emplace_back(disk / "19_Rosa");
	form.Run<CloseCommand>();
	CHECK(form.questions.log, (Strings{"AskUnsavedChanges new person", "ChoosePersonFolder"}));
	const auto saved = Reopen(disk / "19_Rosa/data.json");
	CHECK(saved.has_value(), true);
	CHECK(saved->firstNames, TextList(Strings{"Rosa"}));
	return true;
}

// The editor of the cell of the table that is being changed.
QWidget*
CellEditor(const QWidget& aTable) {
	for (QLineEdit* editor : aTable.findChildren<QLineEdit*>()) {
		if (!editor->isHidden()) {
			return editor;
		}
	}
	return nullptr;
}

// Saving must not mistake the closed editor of another cell for the one being changed.
// docs/requirements/req_0056.md, docs/decisions/adr_0038.md
bool
ACellTypedWithoutEnterIsSavedWhenClosing() {
	const DiskFolder disk;
	Form form;
	form.Execute(SetPersonId(19));
	QWidget& window = form.mediator.Window();
	window.activateWindow();
	CHECK(QTest::qWaitForWindowActive(&window), true);
	const QWidget* table = InputLabelled(window, QStringLiteral("Places of Residence:"));
	CHECK(table != nullptr, true);
	auto* add = table->parentWidget()->findChild<QPushButton*>();
	CHECK(add != nullptr, true);
	for (const char* place : {"Bonn", "Hamburg"}) {
		// Leaves the cell typed before, and starts the next one.
		add->setFocus();
		add->click();
		QWidget* editor = CellEditor(*table);
		CHECK(editor != nullptr, true);
		QTest::keyClicks(editor, QString::fromLatin1(place));
	}
	form.questions.unsavedAnswers.push_back(UnsavedAnswer::Save);
	form.questions.personFolders.emplace_back(disk / "19_Rosa");
	form.Run<CloseCommand>();
	const auto saved = Reopen(disk / "19_Rosa/data.json");
	CHECK(saved.has_value(), true);
	CHECK(saved->placesOfResidence.has_value(), true);
	CHECK(saved->placesOfResidence->size(), 2U);
	CHECK(saved->placesOfResidence->at(0).name, std::string("Bonn"));
	CHECK(saved->placesOfResidence->at(1).name, std::string("Hamburg"));
	return true;
}

// docs/requirements/req_0056.md, docs/user_interface.md#messages
bool
OpeningTellsWhichFieldsHoldWhatTheFormCannotShow() {
	const DiskFolder disk;
	Form form;
	disk.Write("19_Anna/data.json", test::PersonFile(19, R"("Title": 5, "FirstNames": [3])"));
	disk.Write("20_Karl/data.json", test::PersonFile(20, R"("FirstNames": ["Karl"])"));
	form.questions.personFiles.emplace_back(disk / "19_Anna/data.json");
	form.questions.personFiles.emplace_back(disk / "20_Karl/data.json");
	form.Run<OpenCommand>();
	form.Run<OpenCommand>();
	CHECK(
		form.questions.log,
		(Strings{
			"ChoosePersonFile",
			"ShowHiddenFields " + (disk / "19_Anna/data.json").u8string() + " 1 texts, 1 lists",
			"ChoosePersonFile"}));
	return true;
}

// docs/features/ftr_0011.md, docs/requirements/req_0056.md
bool
CancellingAtAPersonFileChangedMeanwhileKeepsBoth() {
	const DiskFolder disk;
	Form form;
	OpenAnna(disk, form);
	form.Execute(CommitFirstName("Maria"));
	const std::string changed = test::PersonFile(19, R"("Title": "Dr.")");
	disk.Write("19_Anna/data.json", changed);
	form.questions.personFileChangedAnswers.push_back(false);
	form.Run<SaveCommand>();
	CHECK(
		form.questions.log,
		Strings{"AskPersonFileChanged " + (disk / "19_Anna/data.json").u8string()});
	CHECK(disk.Read("19_Anna/data.json"), changed);
	CHECK(form.Details().firstNames, TextList(Strings{"Anna", "Maria"}));
	CHECK(form.IsDirty(), true);
	return true;
}

// Save As into another Person Folder replaces no change, so it does not ask.
// docs/features/ftr_0011.md, docs/requirements/req_0034.md
bool
SavingAPersonFileChangedMeanwhileElsewhereDoesNotAsk() {
	const DiskFolder disk;
	Form form;
	OpenAnna(disk, form);
	// Not a Person File, so that its Person Id is not found as already used.
	disk.Write("19_Anna/data.json", "changed");
	form.questions.personFolders.emplace_back(disk / "20_Anna");
	form.Run<SaveAsCommand>();
	CHECK(form.questions.log, Strings{"ChoosePersonFolder"});
	CHECK(disk.Read("19_Anna/data.json"), std::string("changed"));
	CHECK(Reopen(disk / "20_Anna/data.json").has_value(), true);
	return true;
}

} // namespace

bool
KeepingEnteredDataSuite() {
	auto result = SUITE("KeepingEnteredData");
	result &= RUN(ClosingAsksBeforeDiscardingANewPerson);
	result &= RUN(CancellingTheQuestionKeepsTheChangesOfAnOpenedPersonFile);
	result &= RUN(DiscardingLeavesThePersonFileAsItWas);
	result &= RUN(SavingWhenClosingWritesTheChanges);
	result &= RUN(ClosingWithoutChangesDoesNotAsk);
	result &= RUN(NewKeepsThePersonWhenTheFolderDialogIsCancelled);
	result &= RUN(DiscardingAndCancellingTheOpenDialogKeepsTheForm);
	result &= RUN(AFailedOpenKeepsTheForm);
	result &= RUN(AnUnreadableFileKeepsTheForm);
	result &= RUN(SavingWithoutAPersonIdKeepsTheForm);
	result &= RUN(AFailedSaveKeepsTheForm);
	result &= RUN(CancellingAtAPersonIdAlreadyUsedKeepsTheForm);
	result &= RUN(SavingAnywayWritesThePersonFile);
	result &= RUN(CancellingAtAPersonFileThatExistsKeepsIt);
	result &= RUN(ReplacingWritesThePersonFile);
	result &= RUN(SavingIntoItsOwnPersonFolderDoesNotAsk);
	result &= RUN(ATagTypedWithoutEnterIsSavedWhenClosing);
	result &= RUN(ACellTypedWithoutEnterIsSavedWhenClosing);
	result &= RUN(OpeningTellsWhichFieldsHoldWhatTheFormCannotShow);
	result &= RUN(CancellingAtAPersonFileChangedMeanwhileKeepsBoth);
	result &= RUN(SavingAPersonFileChangedMeanwhileElsewhereDoesNotAsk);
	return result;
}
