// Unit tests of the tab Search of the Browsing Application (docs/features/ftr_0002.md), with
// simulated input.

#include "search_tests.hpp"

#include "disk_folder.hpp"
#include "window_test_support.hpp"

#include <check.hpp>
#include <person.hpp>
#include <qtestkeyboard.h>
#include <qtestsupport_widgets.h>

#include <QImage>
#include <QLineEdit>
#include <QObject>
#include <QPixmap>
#include <QSlider>
#include <QString>
#include <QWidget>
#include <Qt>
#include <string>
#include <vector>

namespace {

using Ids = std::vector<PersonId>;

// The Persons of the scenarios about the number of matches.
void
FillWithHubers(DiskFolder& aFolder) {
	aFolder
		.AddPerson(
			1,
			"1_Anna",
			R"("FirstNames": ["Anna"], "LastNames": ["Huber"], "PlaceOfBirth": "Würzburg")")
		.AddPerson(
			2,
			"2_Karl",
			R"("FirstNames": ["Karl"], "LastNames": ["Huber"], "PlaceOfBirth": "Hamburg")")
		.AddPerson(
			3,
			"3_Rosa",
			R"("FirstNames": ["Rosa"], "LastNames": ["Roth"], "PlaceOfBirth": "Würzburg")")
		.SetRelations({});
}

// The slider Must Match, and the text beside it.
QSlider&
Slider(Browser& aBrowser) {
	return *aBrowser.Window().findChild<QSlider*>();
}

// docs/features/ftr_0002.md#nothing-searched-yet
bool
NobodyIsListedBeforeTheFirstSearch() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	CHECK(browser.Cards().empty(), true);
	CHECK(browser.Shows("0 person(s) found"), false);
	return true;
}

// docs/features/ftr_0002.md#searching-without-any-entry
bool
ASearchWithoutEntriesListsEveryone() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	browser.Press("Search");
	CHECK(browser.CardPersons(), (Ids{1, 2, 3}));
	CHECK(browser.Shows("3 person(s) found"), true);
	return true;
}

// docs/features/ftr_0002.md#everything-must-match
bool
EverythingMustMatchAtFirst() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	browser.Type("Last Names:", "Huber", true);
	browser.Type("Place of Birth:", "Würzburg");
	CHECK(browser.Shows("everything"), true);
	browser.Press("Search");
	CHECK(browser.CardPersons(), (Ids{1}));
	return true;
}

// docs/features/ftr_0002.md#only-some-must-match
bool
TheSliderLowersHowManyMustMatch() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	browser.Type("Last Names:", "Huber", true);
	browser.Type("Place of Birth:", "Würzburg");
	Slider(browser).setValue(1);
	CHECK(browser.Shows("at least 1 of 2"), true);
	browser.Press("Search");
	CHECK(browser.CardPersons(), (Ids{1, 2, 3}));
	return true;
}

// docs/user_interface.md#main-window-1
bool
TheSliderFollowsTheNumberOfEntries() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	QSlider& slider = Slider(browser);
	CHECK(slider.isEnabled(), false);
	CHECK(browser.Shows("everything"), true);
	browser.Type("Title:", "Dr.");
	CHECK(slider.isEnabled(), false);
	browser.Type("First Names:", "Anna", true);
	browser.Type("First Names:", "Maria", true);
	CHECK(slider.isEnabled(), true);
	CHECK(slider.minimum(), 1);
	CHECK(slider.maximum(), 3);
	// It stays at the last step.
	CHECK(slider.value(), 3);
	// At a lower one, the number stays.
	slider.setValue(2);
	browser.Type("Remarks:", "Main");
	CHECK(slider.value(), 2);
	CHECK(browser.Shows("at least 2 of 4"), true);
	// Until there are too few entries. The × of the first tag is the first one.
	browser.Press("×");
	browser.Press("×");
	CHECK(slider.maximum(), 2);
	CHECK(browser.Shows("everything"), true);
	return true;
}

// docs/user_interface.md#main-window-1
bool
TheSliderRemembersTheNumberWhileThereAreTooFewEntries() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	const auto set = [&browser](const char* aLabel, const char* aText) {
		qobject_cast<QLineEdit*>(browser.Field(aLabel))->setText(QString::fromUtf8(aText));
	};
	QSlider& slider = Slider(browser);
	set("Title:", "Dr.");
	set("Gender:", "female");
	slider.setValue(1);
	set("Title:", "");
	CHECK(browser.Shows("everything"), true);
	CHECK(slider.isEnabled(), false);
	set("Title:", "Prof.");
	CHECK(browser.Shows("at least 1 of 2"), true);
	// Until the user chooses the last step.
	slider.setValue(2);
	set("Title:", "");
	set("Title:", "Dr.");
	CHECK(browser.Shows("everything"), true);
	// Until no entry is left.
	slider.setValue(1);
	set("Title:", "");
	set("Gender:", "");
	set("Title:", "Dr.");
	set("Gender:", "female");
	CHECK(browser.Shows("everything"), true);
	// Until another Data Folder is opened.
	slider.setValue(1);
	browser.Open(folder);
	set("Title:", "Dr.");
	set("Gender:", "female");
	CHECK(browser.Shows("everything"), true);
	return true;
}

// docs/user_interface.md#main-window-1: with Enter in a field, not while something is typed.
bool
EnterInATextFieldSearches() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	browser.Type("Place of Birth:", "Ham");
	CHECK(browser.Cards().empty(), true);
	browser.Type("Place of Birth:", "burg", true);
	CHECK(browser.CardPersons(), (Ids{2}));
	return true;
}

// docs/user_interface.md#main-window-1: Enter makes a tag, and searches only if there is no text.
bool
EnterInAFieldOfTagsMakesATagFirst() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	browser.Type("Last Names:", "Huber", true);
	CHECK(browser.Shows("Huber"), true);
	CHECK(browser.Cards().empty(), true);
	browser.Type("Last Names:", "", true);
	CHECK(browser.CardPersons(), (Ids{1, 2}));
	return true;
}

// docs/features/ftr_0002.md#a-name-without-enter
bool
TextThatIsNoTagYetIsSearchedForToo() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	browser.Type("First Names:", "Anna");
	CHECK(browser.Shows("Anna"), false);
	browser.Press("Search");
	CHECK(browser.CardPersons(), (Ids{1}));
	CHECK(browser.Shows("Anna"), true);
	return true;
}

// docs/features/ftr_0002.md#several-first-names
bool
EveryTagIsAnEntry() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Both", R"("FirstNames": ["Anna", "Maria"])")
		.AddPerson(2, "2_Anna", R"("FirstNames": ["Anna"])")
		.AddPerson(3, "3_Maria", R"("FirstNames": ["Maria"])")
		.SetRelations({});
	Browser browser;
	browser.Open(folder);
	browser.Type("First Names:", "Anna", true);
	browser.Type("First Names:", "Maria", true);
	browser.Press("Search");
	CHECK(browser.CardPersons(), (Ids{1}));
	return true;
}

// docs/requirements/req_0027.md, docs/features/ftr_0002.md#searching-for-a-place-of-residence
bool
EveryFieldSearchesItsDetail() {
	DiskFolder folder;
	folder
		.AddPerson(
			1,
			"1_Anna",
			R"("Title": "T1", "FirstNames": ["F1"], "TitleOfNobility": "N1", "LastNames": ["L1"],
			"Gender": "G1", "DateOfBirth": "DB1", "PlaceOfBirth": "PB1", "DateOfDeath": "DD1",
			"PlaceOfDeath": "PD1", "Profession": ["P1"],
			"PlaceOfResidence": [{"Name": "R1", "StartDate": "1871"}], "Remarks": ["M1", "M2"])")
		.AddPerson(2, "2_Berta")
		.SetRelations({});
	struct Entry {
		const char* label;
		const char* text;
	};
	const Entry entries[] = {
		{"Title:", "T1"},
		{"First Names:", "F1"},
		{"Title of Nobility:", "N1"},
		{"Last Names:", "L1"},
		{"Gender:", "G1"},
		{"Date of Birth:", "DB1"},
		{"Place of Birth:", "PB1"},
		{"Date of Death:", "DD1"},
		{"Place of Death:", "PD1"},
		{"Professions:", "P1"},
		{"Places of Residence:", "R1"},
		{"Remarks:", "M2"},
	};
	Browser browser;
	for (const Entry& entry : entries) {
		browser.Open(folder);
		browser.Type(entry.label, entry.text);
		browser.Press("Search");
		CHECK(browser.CardPersons(), (Ids{1}));
	}
	return true;
}

// docs/features/ftr_0002.md#nobody-found, docs/features/ftr_0002.md#a-missing-detail-does-not-match
bool
NobodyMayBeFound() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	browser.Press("Search");
	browser.Type("Place of Death:", "a", true);
	CHECK(browser.Cards().empty(), true);
	CHECK(browser.Shows("0 person(s) found"), true);
	return true;
}

// docs/features/ftr_0002.md#the-order-of-the-persons-found
bool
TheCardsAreShownInTheirOrder() {
	DiskFolder folder;
	folder.AddPerson(1, "1", R"("LastNames": ["Pohl"])")
		.AddPerson(2, "2", R"("LastNames": ["Öztürk"])")
		.AddPerson(3, "3", R"("LastNames": ["Müller"])")
		.SetRelations({});
	Browser browser;
	browser.Open(folder);
	browser.Press("Search");
	const int first = browser.CardOf(3)->y();
	const int second = browser.CardOf(2)->y();
	const int third = browser.CardOf(1)->y();
	CHECK(first < second && second < third, true);
	return true;
}

// docs/features/ftr_0002.md#changing-a-field-after-a-search
bool
ChangingAFieldKeepsTheList() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	browser.Press("Search");
	browser.Type("Title:", "Dr.");
	browser.Type("First Names:", "Karl", true);
	CHECK(browser.CardPersons(), (Ids{1, 2, 3}));
	return true;
}

// docs/features/ftr_0002.md#selecting-a-person-found, docs/user_interface.md#main-window-1
bool
SelectingAPersonFoundKeepsTheListAndHighlightsTheCard() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	browser.Press("Search");
	CHECK(browser.CardOf(2)->IsHighlighted(), false);
	browser.Click(2);
	CHECK(browser.CardPersons(), (Ids{1, 2, 3}));
	CHECK(browser.CardOf(2)->IsHighlighted(), true);
	CHECK(browser.CardOf(1)->IsHighlighted(), false);
	CHECK(browser.Shows("Hamburg"), true);
	CHECK(browser.OpenTab(), "Search");
	browser.Click(1);
	CHECK(browser.CardOf(1)->IsHighlighted(), true);
	CHECK(browser.CardOf(2)->IsHighlighted(), false);
	// Also when they are found again.
	browser.Press("Search");
	CHECK(browser.CardOf(1)->IsHighlighted(), true);
	return true;
}

// docs/user_interface.md#main-window-1: only the card of the selected Person is highlighted, also
// when another one kept the focus of the click that selected its Person before.
bool
ACardThatWasClickedDoesNotLookSelected() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna").AddPerson(2, "2_Berta").SetRelations({"1,2,Unrestricted"});
	Browser browser;
	browser.Open(folder);
	browser.Window().activateWindow();
	CHECK(QTest::qWaitForWindowActive(&browser.Window()), true);
	browser.Press("Search");
	const QImage before = browser.CardOf(1)->grab().toImage();
	browser.Click(1);
	CHECK(browser.CardOf(1)->grab().toImage() == before, false);
	browser.ShowTab("Relations");
	browser.Click(2);
	browser.ShowTab("Search");
	browser.CardOf(1)->setFocus();
	CHECK(browser.CardOf(1)->hasFocus(), true);
	CHECK(browser.CardOf(1)->grab().toImage() == before, true);
	return true;
}

// docs/requirements/req_0057.md: where the focus is can be seen, and is not taken for the
// selection.
bool
ACardReachedWithTabShowsTheFocus() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna").SetRelations({});
	Browser browser;
	browser.Open(folder);
	browser.Window().activateWindow();
	CHECK(QTest::qWaitForWindowActive(&browser.Window()), true);
	browser.Press("Search");
	const QImage before = browser.CardOf(1)->grab().toImage();
	browser.Button("Search")->setFocus();
	QTest::keyClick(browser.Button("Search"), Qt::Key_Tab);
	CHECK(browser.CardOf(1)->hasFocus(), true);
	const QImage focused = browser.CardOf(1)->grab().toImage();
	CHECK(focused == before, false);
	browser.CardOf(1)->Highlight(true);
	browser.CardOf(1)->clearFocus();
	CHECK(browser.CardOf(1)->grab().toImage() == focused, false);
	return true;
}

// docs/user_interface.md#browsing-application: a click, or Enter while it has the focus.
bool
EnterOnACardSelectsItsPerson() {
	DiskFolder folder;
	FillWithHubers(folder);
	Browser browser;
	browser.Open(folder);
	browser.Press("Search");
	QTest::keyClick(browser.CardOf(3), Qt::Key_Return);
	CHECK(browser.CardOf(3)->IsHighlighted(), true);
	QTest::keyClick(browser.CardOf(2), Qt::Key_Enter);
	CHECK(browser.CardOf(2)->IsHighlighted(), true);
	return true;
}

} // namespace

bool
SearchSuite() {
	auto result = SUITE("Search");
	result &= RUN(NobodyIsListedBeforeTheFirstSearch);
	result &= RUN(ASearchWithoutEntriesListsEveryone);
	result &= RUN(EverythingMustMatchAtFirst);
	result &= RUN(TheSliderLowersHowManyMustMatch);
	result &= RUN(TheSliderFollowsTheNumberOfEntries);
	result &= RUN(TheSliderRemembersTheNumberWhileThereAreTooFewEntries);
	result &= RUN(EnterInATextFieldSearches);
	result &= RUN(EnterInAFieldOfTagsMakesATagFirst);
	result &= RUN(TextThatIsNoTagYetIsSearchedForToo);
	result &= RUN(EveryTagIsAnEntry);
	result &= RUN(EveryFieldSearchesItsDetail);
	result &= RUN(NobodyMayBeFound);
	result &= RUN(TheCardsAreShownInTheirOrder);
	result &= RUN(ChangingAFieldKeepsTheList);
	result &= RUN(SelectingAPersonFoundKeepsTheListAndHighlightsTheCard);
	result &= RUN(ACardThatWasClickedDoesNotLookSelected);
	result &= RUN(ACardReachedWithTabShowsTheFocus);
	result &= RUN(EnterOnACardSelectsItsPerson);
	return result;
}
