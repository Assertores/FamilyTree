// Unit tests of opening a Data Folder in the window of the Browsing Application
// (docs/features/ftr_0001.md), with the fake user questions.

#include "opening_tests.hpp"

#include "disk_folder.hpp"
#include "window_test_support.hpp"

#include <check.hpp>
#include <person.hpp>
#include <user_questions.hpp>

#include <QWidget>
#include <optional>
#include <string>
#include <vector>

namespace {

using Strings = std::vector<std::string>;
using Ids = std::vector<PersonId>;

constexpr const char* theNotice = "Not everything in the Data Folder could be read.";

void
FillWithThree(DiskFolder& aFolder) {
	aFolder.AddPerson(1, "1_Anna")
		.AddPerson(2, "2_Bernd")
		.AddPerson(3, "3_Clara")
		.SetRelations({"1,3,StrictlyLower"});
}

// docs/user_interface.md#start: never opens a Data Folder by itself.
bool
StartsWithOnlyTheButtonThatOpensADataFolder() {
	Browser browser;
	CHECK(browser.Window().isVisible(), true);
	CHECK(browser.Button("Open Data Folder …") != nullptr, true);
	CHECK(browser.Button("Search") == nullptr, true);
	CHECK(browser.Labels().empty(), true);
	CHECK(browser.questions.log.empty(), true);
	browser.Press("Open Data Folder …");
	CHECK(browser.questions.log, (Strings{"ChooseDataFolder", "unexpected: no scripted answer"}));
	return true;
}

// docs/requirements/req_0026.md, docs/features/ftr_0001.md#opening-a-data-folder
bool
ShowsTheDataFolderThatWasChosen() {
	DiskFolder folder("three");
	FillWithThree(folder);
	Browser browser;
	browser.Open(folder);
	CHECK(browser.questions.log, (Strings{"ChooseDataFolder", "DataFolderOpened three"}));
	CHECK(browser.Button("Open Data Folder …") == nullptr, true);
	CHECK(browser.Window().focusWidget() == browser.Field("Title:"), true);
	CHECK(browser.OpenTab(), "Search");
	CHECK(browser.Shows(theNotice), false);
	browser.Press("Search");
	CHECK(browser.CardPersons(), (Ids{1, 2, 3}));
	return true;
}

// docs/user_interface.md#main-window-1
bool
CancellingTheDialogChangesNothing() {
	Browser browser;
	browser.questions.dataFolders.emplace_back(std::nullopt);
	browser.Trigger("Open Data Folder …");
	CHECK(browser.questions.log, (Strings{"ChooseDataFolder"}));
	CHECK(browser.Button("Open Data Folder …") != nullptr, true);
	return true;
}

// docs/features/ftr_0001.md#without-a-relations-file,
// docs/features/ftr_0001.md#a-malformed-person-file
bool
TheNoticeShowsTheWarnings() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna");
	Browser browser;
	browser.Open(folder);
	CHECK(browser.Shows(theNotice), true);
	browser.questions.log.clear();
	browser.Press("Show …");
	CHECK(browser.questions.log, (Strings{"ShowWarnings"}));
	CHECK(browser.questions.warnings.size(), 1U);
	CHECK(browser.questions.warnings.at(0).path, "relations.csv");
	CHECK(browser.questions.warnings.at(0).trace.empty(), false);
	return true;
}

// docs/user_interface.md#main-window-1: until × closes it.
bool
TheNoticeCanBeClosed() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna");
	Browser browser;
	browser.Open(folder);
	browser.Press("×");
	CHECK(browser.Shows(theNotice), false);
	CHECK(browser.Button("Show …") == nullptr, true);
	return true;
}

// docs/user_interface.md#main-window-1: or another Data Folder is opened.
bool
TheNoticeGoesWithItsDataFolder() {
	DiskFolder warns("warns");
	warns.AddPerson(1, "1_Anna");
	DiskFolder clean("clean");
	FillWithThree(clean);
	Browser browser;
	browser.Open(warns);
	browser.Open(clean);
	CHECK(browser.Shows(theNotice), false);
	browser.Open(warns);
	CHECK(browser.Shows(theNotice), true);
	return true;
}

// docs/features/ftr_0001.md#conflicting-generations,
// docs/features/ftr_0001.md#seeing-what-conflicts
bool
ConflictingRelationsAreNotOpenedAndCanBeSeen() {
	DiskFolder folder("conflict");
	folder.AddPerson(1, "1_Anna")
		.AddPerson(2, "2_Bernd")
		.SetRelations({"1,2,StrictlyLower", "2,1,StrictlyLower"});
	Browser browser;
	browser.questions.failureAnswers = {FailureAnswer::Show};
	browser.Open(folder);
	CHECK(
		browser.questions.log,
		(Strings{
			"ChooseDataFolder",
			"ShowConflictingRelations conflict with reports",
			"ShowWarnings",
		}));
	CHECK(browser.questions.warnings.back().path, "relations.csv");
	CHECK(browser.Button("Open Data Folder …") != nullptr, true);
	return true;
}

// docs/features/ftr_0001.md#a-folder-that-cannot-be-read
bool
AFolderThatCannotBeReadIsNotOpened() {
	const DiskFolder folder;
	Browser browser;
	browser.questions.failureAnswers = {FailureAnswer::Ok};
	browser.questions.dataFolders.emplace_back(folder.Path() / "missing");
	browser.Trigger("Open Data Folder …");
	CHECK(
		browser.questions.log,
		(Strings{"ChooseDataFolder", "ShowNotReadable missing with reports"}));
	CHECK(browser.Button("Open Data Folder …") != nullptr, true);
	return true;
}

// docs/features/ftr_0001.md#a-folder-without-persons, docs/user_interface.md#messages-1
bool
AFolderWithoutPersonsLetsTheUserChooseAnother() {
	const DiskFolder empty("empty");
	DiskFolder onlyRelations("only_relations");
	onlyRelations.SetRelations({});
	DiskFolder three("three");
	FillWithThree(three);
	Browser browser;
	browser.questions.failureAnswers = {FailureAnswer::ChooseAnother, FailureAnswer::ChooseAnother};
	browser.questions.dataFolders = {empty.Path(), onlyRelations.Path(), three.Path()};
	browser.Trigger("Open Data Folder …");
	CHECK(
		browser.questions.log,
		(Strings{
			"ChooseDataFolder",
			"ShowNoPersons empty with reports",
			"ChooseDataFolder",
			"ShowNoPersons only_relations",
			"ChooseDataFolder",
			"DataFolderOpened three",
		}));
	return true;
}

// docs/features/ftr_0001.md#keeping-the-open-data-folder
bool
AFailedOpeningKeepsTheOpenDataFolder() {
	DiskFolder warns("warns");
	warns.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"])");
	const DiskFolder empty("empty");
	Browser browser;
	browser.Open(warns);
	browser.Press("Search");
	browser.Click(1);
	browser.Type("Last Names:", "Huber", true);
	browser.ShowTab("Relations");
	browser.questions.failureAnswers = {FailureAnswer::Ok};
	browser.Open(empty);
	CHECK(browser.Shows("Anna"), true);
	CHECK(browser.Shows(theNotice), true);
	CHECK(browser.OpenTab(), "Relations");
	browser.ShowTab("Search");
	CHECK(browser.Shows("Huber"), true);
	CHECK(browser.CardPersons(), (Ids{1}));
	browser.Press("Search");
	CHECK(browser.CardPersons().empty(), true);
	return true;
}

// docs/features/ftr_0002.md#searching-in-another-data-folder, docs/decisions/adr_0043.md
bool
AnotherDataFolderStartsAnew() {
	DiskFolder first("first");
	first.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"])").SetRelations({});
	DiskFolder second("second");
	FillWithThree(second);
	Browser browser;
	browser.Open(first);
	browser.Press("Search");
	browser.Click(1);
	browser.Type("First Names:", "Anna", true);
	browser.Type("Title:", "Dr.");
	browser.ShowTab("Relations");
	browser.Open(second);
	CHECK(browser.OpenTab(), "Search");
	CHECK(browser.Cards().empty(), true);
	CHECK(browser.Shows("Anna"), false);
	CHECK(browser.Shows("1 person(s) found"), false);
	CHECK(browser.Button("Back")->isEnabled(), false);
	browser.ShowTab("Relations");
	CHECK(browser.Cards().empty(), true);
	browser.ShowTab("Search");
	browser.Press("Search");
	CHECK(browser.CardPersons(), (Ids{1, 2, 3}));
	return true;
}

// docs/requirements/req_0059.md
bool
TheMenuHelpShowsAbout() {
	Browser browser;
	browser.Trigger("About …");
	CHECK(browser.questions.log, (Strings{"ShowAbout"}));
	return true;
}

} // namespace

bool
OpeningSuite() {
	auto result = SUITE("Opening");
	result &= RUN(StartsWithOnlyTheButtonThatOpensADataFolder);
	result &= RUN(ShowsTheDataFolderThatWasChosen);
	result &= RUN(CancellingTheDialogChangesNothing);
	result &= RUN(TheNoticeShowsTheWarnings);
	result &= RUN(TheNoticeCanBeClosed);
	result &= RUN(TheNoticeGoesWithItsDataFolder);
	result &= RUN(ConflictingRelationsAreNotOpenedAndCanBeSeen);
	result &= RUN(AFolderThatCannotBeReadIsNotOpened);
	result &= RUN(AFolderWithoutPersonsLetsTheUserChooseAnother);
	result &= RUN(AFailedOpeningKeepsTheOpenDataFolder);
	result &= RUN(AnotherDataFolderStartsAnew);
	result &= RUN(TheMenuHelpShowsAbout);
	return result;
}
