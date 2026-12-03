// Unit tests of what the window of the Browsing Application shows of the selected Person: the
// Details (docs/features/ftr_0003.md), the Relations (docs/features/ftr_0012.md), and Back and
// Forward, with simulated input.

#include "selected_person_tests.hpp"

#include "disk_folder.hpp"
#include "window_test_support.hpp"

#include <check.hpp>
#include <person.hpp>
#include <qtestkeyboard.h>
#include <qtestsupport_widgets.h>
#include <widgets/card.hpp>

#include <QAbstractScrollArea>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLayoutItem>
#include <QList>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QScrollBar>
#include <QString>
#include <QWidget>
#include <Qt>
#include <algorithm>
#include <string>
#include <vector>

namespace {

using Ids = std::vector<PersonId>;

// What the Details show beside a label; "-" if no Details are shown.
std::string
DetailShown(Browser& aBrowser, const char* aLabel) {
	const auto* details = aBrowser.Window().findChild<QGroupBox*>();
	const auto* layout = details->findChild<QGridLayout*>();
	for (int row = 0; row < layout->rowCount(); ++row) {
		const QLayoutItem* label = layout->itemAtPosition(row, 0);
		const QLayoutItem* value = layout->itemAtPosition(row, 1);
		if (label == nullptr || value == nullptr || !label->widget()->isVisible()) {
			continue;
		}
		const auto* text = qobject_cast<const QLabel*>(label->widget());
		const auto* shown = qobject_cast<const QLabel*>(value->widget());
		if (text->text() == QString::fromUtf8(aLabel)) {
			return shown->text().toStdString();
		}
	}
	return "-";
}

// Whether some label holds the text, and every one that does shows it unformatted.
bool
IsNeverFormatted(Browser& aBrowser, const char* aText) {
	const QList<QLabel*> labels = aBrowser.Window().findChildren<QLabel*>();
	const auto holds = [aText](const QLabel* aLabel) {
		return aLabel->text().contains(QString::fromUtf8(aText));
	};
	return std::any_of(labels.begin(), labels.end(), holds)
		   && std::all_of(labels.begin(), labels.end(), [&holds](const QLabel* aLabel) {
				  return !holds(aLabel) || aLabel->textFormat() == Qt::PlainText;
			  });
}

// Opens the Data Folder, and selects the Person through the search.
void
Select(Browser& aBrowser, const DiskFolder& aFolder, PersonId aPerson) {
	aBrowser.Open(aFolder);
	aBrowser.Press("Search");
	aBrowser.Click(aPerson);
}

// Where the card is in the window.
QRect
Place(Browser& aBrowser, const Card* aCard) {
	return {aCard->mapTo(&aBrowser.Window(), QPoint(0, 0)), aCard->size()};
}

// docs/features/ftr_0003.md#seeing-every-detail, docs/requirements/req_0028.md
bool
ShowsEveryDetail() {
	DiskFolder folder;
	folder
		.AddPerson(
			1,
			"1_Anna",
			R"("Title": "Dr.", "FirstNames": ["Anna", "Maria"], "TitleOfNobility": "von",
			"LastNames": ["Huber"], "Gender": "weiblich", "DateOfBirth": "um 1850",
			"PlaceOfBirth": "Würzburg", "DateOfDeath": "1920", "PlaceOfDeath": "Bonn",
			"Profession": ["Näherin", "Wäscherin"],
			"PlaceOfResidence": [
				{"Name": "Würzburg", "StartDate": "1850", "EndDate": "1870"},
				{"Name": "Hamburg", "StartDate": "um 1871"},
				{"Name": "Bonn", "EndDate": "1920"},
				{"Name": "Köln"},
				{"StartDate": "1921"}],
			"Remarks": ["Erzählte gern von", "ihrer Kindheit."])")
		.SetRelations({});
	Browser browser;
	Select(browser, folder, 1);
	CHECK(DetailShown(browser, "Title:"), "Dr.");
	CHECK(DetailShown(browser, "First Names:"), "Anna, Maria");
	CHECK(DetailShown(browser, "Title of Nobility:"), "von");
	CHECK(DetailShown(browser, "Last Names:"), "Huber");
	CHECK(DetailShown(browser, "Gender:"), "weiblich");
	CHECK(DetailShown(browser, "Date of Birth:"), "um 1850");
	CHECK(DetailShown(browser, "Place of Birth:"), "Würzburg");
	CHECK(DetailShown(browser, "Date of Death:"), "1920");
	CHECK(DetailShown(browser, "Place of Death:"), "Bonn");
	CHECK(DetailShown(browser, "Professions:"), "Näherin, Wäscherin");
	CHECK(
		DetailShown(browser, "Places of Residence:"),
		"Würzburg, 1850 to 1870\nHamburg, um 1871\nBonn, to 1920\nKöln\n1921");
	CHECK(DetailShown(browser, "Remarks:"), "Erzählte gern von\nihrer Kindheit.");
	return true;
}

// docs/features/ftr_0003.md#unknown-details, docs/features/ftr_0003.md#a-detail-known-not-to-exist
bool
TellsUnknownFromNotExisting() {
	DiskFolder folder;
	folder
		.AddPerson(
			1,
			"1_Anna",
			R"("TitleOfNobility": "", "Profession": [], "PlaceOfResidence": [], "Remarks": [""])")
		.SetRelations({});
	Browser browser;
	Select(browser, folder, 1);
	CHECK(DetailShown(browser, "Date of Death:"), "unknown");
	CHECK(DetailShown(browser, "First Names:"), "unknown");
	CHECK(DetailShown(browser, "Title of Nobility:"), "does not exist");
	CHECK(DetailShown(browser, "Professions:"), "does not exist");
	CHECK(DetailShown(browser, "Places of Residence:"), "does not exist");
	CHECK(DetailShown(browser, "Remarks:"), "");
	return true;
}

// docs/features/ftr_0003.md#nobody-selected
bool
WithoutASelectedPersonThereAreNoDetails() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna").SetRelations({});
	Browser browser;
	browser.Open(folder);
	CHECK(DetailShown(browser, "Title:"), "-");
	browser.ShowTab("Relations");
	CHECK(browser.Cards().empty(), true);
	return true;
}

// docs/requirements/req_0009.md: exactly as they are written, e.g. what looks like HTML.
bool
DetailsAreNeverFormatted() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna", R"("Title": "<b>Dr.</b>")").SetRelations({});
	Browser browser;
	Select(browser, folder, 1);
	CHECK(IsNeverFormatted(browser, "Dr."), true);
	return true;
}

// docs/features/ftr_0012.md#parents-above-and-children-below, docs/features/ftr_0012.md#a-marriage,
// docs/requirements/req_0060.md
bool
ShowsTheRelationsAroundTheSelectedPerson() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"])")
		.AddPerson(2, "2_Berta")
		.AddPerson(3, "3_Carl")
		.AddPerson(4, "4_Dora")
		.SetRelations({
			"2,1,StrictlyLower,Tochter,,",
			"1,3,StrictlyLower,,,",
			"1,4,Unrestricted,verheiratet,1872,",
		});
	Browser browser;
	Select(browser, folder, 1);
	browser.ShowTab("Relations");
	Ids persons = browser.CardPersons();
	std::sort(persons.begin(), persons.end());
	CHECK(persons, (Ids{1, 2, 3, 4}));
	const QRect anna = Place(browser, browser.CardOf(1));
	CHECK(Place(browser, browser.CardOf(2)).bottom() < anna.top(), true);
	CHECK(Place(browser, browser.CardOf(3)).top() > anna.bottom(), true);
	CHECK(Place(browser, browser.CardOf(4)).left() > anna.right(), true);
	CHECK(browser.CardOf(1)->IsHighlighted(), true);
	CHECK(browser.CardOf(2)->IsHighlighted(), false);
	CHECK(browser.Shows("Tochter"), true);
	CHECK(browser.Shows("verheiratet, 1872"), true);
	return true;
}

// docs/requirements/req_0060.md: the Relationship, the start date and the end date.
bool
TheTextOfARelationHoldsWhatIsGiven() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna")
		.AddPerson(2, "2_Berta")
		.SetRelations({
			"1,2,Unrestricted,Patin,1870,1880",
			"1,2,Unrestricted,Freundin,,1890",
			"1,2,Unrestricted,,1860,",
			"1,2,Unrestricted,<b>Muhme</b>,,",
		});
	Browser browser;
	Select(browser, folder, 1);
	browser.ShowTab("Relations");
	CHECK(browser.Shows("Patin, 1870 – 1880"), true);
	CHECK(browser.Shows("Freundin, – 1890"), true);
	CHECK(browser.Shows("1860"), true);
	CHECK(IsNeverFormatted(browser, "Muhme"), true);
	CHECK(browser.CardPersons().size(), 2U);
	return true;
}

// docs/features/ftr_0012.md#a-person-without-relations
bool
APersonWithoutRelationsIsShownAlone() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna").AddPerson(2, "2_Berta").SetRelations({});
	Browser browser;
	Select(browser, folder, 2);
	browser.ShowTab("Relations");
	CHECK(browser.CardPersons(), (Ids{2}));
	return true;
}

// The Data Folder of the scenario Walking from Person to Person.
void
FillWithAMarriage(DiskFolder& aFolder) {
	aFolder.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"])")
		.AddPerson(2, "2_Berta", R"("FirstNames": ["Berta"])")
		.AddPerson(3, "3_Carl", R"("FirstNames": ["Carl"])")
		.SetRelations({"1,2,Unrestricted,verheiratet,,", "2,3,StrictlyLower,Sohn,,"});
}

// docs/features/ftr_0012.md#walking-from-person-to-person
bool
AClickOnACardOfTheRelationsSelectsItsPerson() {
	DiskFolder folder;
	FillWithAMarriage(folder);
	Browser browser;
	Select(browser, folder, 1);
	browser.ShowTab("Relations");
	browser.Click(2);
	CHECK(browser.OpenTab(), "Relations");
	CHECK(DetailShown(browser, "First Names:"), "Berta");
	CHECK(browser.CardOf(2)->IsHighlighted(), true);
	CHECK(
		Place(browser, browser.CardOf(3)).top() > Place(browser, browser.CardOf(2)).bottom(),
		true);
	// A click on the selected one changes nothing.
	browser.Click(2);
	CHECK(browser.CardPersons().size(), 3U);
	browser.ShowTab("Search");
	CHECK(browser.CardOf(2)->IsHighlighted(), true);
	return true;
}

// docs/decisions/adr_0043.md: the Relations are drawn anew for each Person.
bool
NothingIsLeftOfTheRelationsBefore() {
	DiskFolder folder;
	FillWithAMarriage(folder);
	Browser browser;
	Select(browser, folder, 1);
	browser.ShowTab("Relations");
	const auto countParts = [&browser] {
		return browser.CardOf(1)->parentWidget()->findChildren<QWidget*>().size();
	};
	const auto count = countParts();
	browser.Click(2);
	browser.Click(1);
	browser.Press("Back");
	browser.Press("Back");
	CHECK(countParts(), count);
	return true;
}

// docs/requirements/req_0057.md, docs/user_interface.md#browsing-application
bool
EnterWalksOnFromTheSelectedPerson() {
	DiskFolder folder;
	FillWithAMarriage(folder);
	Browser browser;
	Select(browser, folder, 1);
	browser.ShowTab("Relations");
	browser.Window().activateWindow();
	CHECK(QTest::qWaitForWindowActive(&browser.Window()), true);
	browser.CardOf(2)->setFocus();
	QTest::keyClick(browser.CardOf(2), Qt::Key_Return);
	HandleEvents();
	CHECK(DetailShown(browser, "First Names:"), "Berta");
	CHECK(browser.Window().focusWidget() == browser.CardOf(2), true);
	return true;
}

// docs/features/ftr_0012.md#going-back, docs/user_interface.md#main-window-1
bool
BackAndForwardLeaveTheTabAsItIs() {
	DiskFolder folder;
	FillWithAMarriage(folder);
	Browser browser;
	browser.Open(folder);
	CHECK(browser.Button("Back")->isEnabled(), false);
	CHECK(browser.Button("Forward")->isEnabled(), false);
	browser.Press("Search");
	browser.Click(1);
	CHECK(browser.Button("Back")->isEnabled(), false);
	browser.ShowTab("Relations");
	browser.Click(2);
	browser.Press("Back");
	CHECK(DetailShown(browser, "First Names:"), "Anna");
	CHECK(browser.OpenTab(), "Relations");
	CHECK(browser.Button("Back")->isEnabled(), false);
	browser.Press("Forward");
	CHECK(DetailShown(browser, "First Names:"), "Berta");
	CHECK(browser.Button("Forward")->isEnabled(), false);
	return true;
}

// docs/user_interface.md#main-window-1: Alt+Left and Alt+Right.
bool
BackAndForwardHaveShortcuts() {
	DiskFolder folder;
	FillWithAMarriage(folder);
	Browser browser;
	Select(browser, folder, 1);
	browser.Click(2);
	browser.Window().activateWindow();
	CHECK(QTest::qWaitForWindowActive(&browser.Window()), true);
	// Also while a search field has the focus.
	browser.Field("Title:")->setFocus();
	QTest::keyClick(browser.Field("Title:"), Qt::Key_Left, Qt::AltModifier);
	CHECK(DetailShown(browser, "First Names:"), "Anna");
	QTest::keyClick(browser.Field("Title:"), Qt::Key_Right, Qt::AltModifier);
	CHECK(DetailShown(browser, "First Names:"), "Berta");
	return true;
}

// docs/user_interface.md#main-window-1: beside them stands the name of the selected Person.
bool
TheNameOfTheSelectedPersonIsShown() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"], "LastNames": ["Huber"])")
		.AddPerson(15, "15")
		.SetRelations({});
	Browser browser;
	Select(browser, folder, 1);
	CHECK(browser.Shows("Anna Huber"), true);
	browser.Click(15);
	CHECK(browser.Shows("Anna Huber"), false);
	CHECK(browser.Shows("name unknown (15)"), true);
	return true;
}

// The center of the card of the selected Person from the center of what is visible of the tab.
QPoint
FromTheMiddle(Browser& aBrowser, PersonId aPerson) {
	const Card* card = aBrowser.CardOf(aPerson);
	const QWidget* viewport = card->parentWidget()->parentWidget();
	return card->mapTo(viewport, card->rect().center()) - viewport->rect().center();
}

bool
IsInTheMiddle(Browser& aBrowser, PersonId aPerson) {
	constexpr int rounding = 2;
	return FromTheMiddle(aBrowser, aPerson).manhattanLength() <= 2 * rounding;
}

// docs/user_interface.md#main-window-1: the selected Person starts in the middle of the tab
// whenever another Person is selected.
bool
TheSelectedPersonStartsInTheMiddle() {
	DiskFolder folder;
	std::vector<std::string> rows;
	for (PersonId child = 2; child < 40; ++child) {
		folder.AddPerson(child, std::to_string(child), R"("FirstNames": ["Kind"])");
		rows.push_back("1," + std::to_string(child) + ",StrictlyLower,Kind,,");
		rows.push_back("1," + std::to_string(child) + ",Unrestricted,Pate,,");
	}
	folder.AddPerson(1, "1_Anna").SetRelations(rows);
	Browser browser;
	// Selected while another tab is open.
	Select(browser, folder, 1);
	browser.ShowTab("Relations");
	CHECK(IsInTheMiddle(browser, 1), true);
	QScrollBar* across = nullptr;
	for (QWidget* widget = browser.CardOf(1); widget != nullptr; widget = widget->parentWidget()) {
		const auto* area = qobject_cast<const QAbstractScrollArea*>(widget);
		if (area != nullptr) {
			across = area->horizontalScrollBar();
		}
	}
	CHECK(across != nullptr && across->maximum() > 0, true);
	across->setValue(0);
	HandleEvents();
	CHECK(IsInTheMiddle(browser, 1), false);
	browser.Click(2);
	CHECK(IsInTheMiddle(browser, 2), true);
	browser.Press("Back");
	CHECK(IsInTheMiddle(browser, 1), true);
	browser.Window().resize(700, 500);
	HandleEvents();
	CHECK(IsInTheMiddle(browser, 1), true);
	return true;
}

// docs/user_interface.md#main-window-1
bool
TheDetailsOfAnotherPersonStartAtTheTop() {
	DiskFolder folder;
	std::string remarks = R"("Remarks": ["first")";
	for (int line = 0; line < 100; ++line) {
		remarks += R"(, "line")";
	}
	remarks += ']';
	folder.AddPerson(1, "1", remarks).AddPerson(2, "2", remarks).SetRelations({});
	Browser browser;
	Select(browser, folder, 1);
	const auto* details = browser.Window().findChild<QGroupBox*>();
	QScrollBar* bar = details->findChild<QAbstractScrollArea*>()->verticalScrollBar();
	CHECK(bar->maximum() > 0, true);
	bar->setValue(bar->maximum());
	browser.Click(2);
	CHECK(bar->maximum() > 0, true);
	CHECK(bar->value(), 0);
	return true;
}

} // namespace

bool
SelectedPersonSuite() {
	auto result = SUITE("SelectedPerson");
	result &= RUN(ShowsEveryDetail);
	result &= RUN(TellsUnknownFromNotExisting);
	result &= RUN(WithoutASelectedPersonThereAreNoDetails);
	result &= RUN(DetailsAreNeverFormatted);
	result &= RUN(ShowsTheRelationsAroundTheSelectedPerson);
	result &= RUN(TheTextOfARelationHoldsWhatIsGiven);
	result &= RUN(APersonWithoutRelationsIsShownAlone);
	result &= RUN(AClickOnACardOfTheRelationsSelectsItsPerson);
	result &= RUN(NothingIsLeftOfTheRelationsBefore);
	result &= RUN(EnterWalksOnFromTheSelectedPerson);
	result &= RUN(BackAndForwardLeaveTheTabAsItIs);
	result &= RUN(BackAndForwardHaveShortcuts);
	result &= RUN(TheNameOfTheSelectedPersonIsShown);
	result &= RUN(TheSelectedPersonStartsInTheMiddle);
	result &= RUN(TheDetailsOfAnotherPersonStartAtTheTop);
	return result;
}
