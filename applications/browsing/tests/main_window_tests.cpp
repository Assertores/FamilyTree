// Unit tests of the texts and the keyboard access of the window of the Browsing Application.

#include "main_window_tests.hpp"

#include "disk_folder.hpp"
#include "window_test_support.hpp"

#include <check.hpp>
#include <german_translations.hpp>
#include <person.hpp>
#include <qtestkeyboard.h>
#include <qtestmouse.h>
#include <qtestsupport_widgets.h>
#include <widgets/card.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QChar>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QMenu>
#include <QObject>
#include <QPoint>
#include <QRegion>
#include <QScrollArea>
#include <QScrollBar>
#include <QSlider>
#include <QString>
#include <QTabBar>
#include <QWidget>
#include <Qt>
#include <QtTypes>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

namespace {

using Strings = std::vector<std::string>;

// A text as shown, without the & that marks the letter of its shortcut.
std::string
Shown(QString aText) {
	return aText.remove(QChar('&')).toStdString();
}

// The letter of the shortcut of a text, or nothing.
QChar
ShortcutLetter(const QString& aText) {
	const qsizetype index = aText.indexOf(QChar('&'));
	return index < 0 || index + 1 >= aText.size() ? QChar() : aText.at(index + 1).toLower();
}

// Every text of the window, also what is not visible at the moment.
std::set<std::string>
AllTexts(Browser& aBrowser) {
	const QWidget& window = aBrowser.Window();
	std::set<std::string> texts{Shown(window.windowTitle())};
	for (const QLabel* label : window.findChildren<QLabel*>()) {
		texts.insert(Shown(label->text()));
	}
	for (const QAbstractButton* button : window.findChildren<QAbstractButton*>()) {
		if (qobject_cast<const QTabBar*>(button->parentWidget()) != nullptr) {
			// Only Qt's own buttons, for tabs that do not fit.
			continue;
		}
		texts.insert(Shown(button->text()));
		texts.insert(Shown(button->accessibleName()));
		// Without the shortcut, whose name comes from Qt.
		texts.insert(Shown(button->toolTip().section(QStringLiteral(" ("), 0, 0)));
	}
	for (const QGroupBox* box : window.findChildren<QGroupBox*>()) {
		texts.insert(Shown(box->title()));
	}
	for (const QAction* action : window.findChildren<QAction*>()) {
		texts.insert(Shown(action->text()));
	}
	for (int index = 0; index < aBrowser.Tabs().count(); ++index) {
		texts.insert(Shown(aBrowser.Tabs().tabText(index)));
	}
	return texts;
}

// The German texts of docs/user_interface.md#main-window-1, and the data of the test.
const std::set<std::string>&
GermanTexts() {
	static const std::set<std::string> texts{
		"",
		"×",
		"Stammbaum",
		"Datei",
		"Datenordner öffnen …",
		"Hilfe",
		"Über …",
		"Nicht alles im Datenordner konnte gelesen werden.",
		"Anzeigen …",
		"Schließen",
		"Zurück",
		"Vorwärts",
		"Suche",
		"Beziehungen",
		"Entfernung:",
		"Titel:",
		"Vornamen:",
		"Adelstitel:",
		"Nachnamen:",
		"Geschlecht:",
		"Geburtsdatum:",
		"Geburtsort:",
		"Sterbedatum:",
		"Sterbeort:",
		"Berufe:",
		"Wohnorte:",
		"Bemerkungen:",
		"Übereinstimmung:",
		"mindestens 1 von 2",
		"Suchen",
		"1 Person gefunden",
		"Angaben",
		"unbekannt",
		"gibt es nicht",
		"Name unbekannt (15)",
		"Name unbekannt (15)\n* 1850",
		"1850",
		"Hamburg, 1850 bis 1870\nbis 1880",
		"▶ Anhören",
		"Öffnen",
		"Im Ordner zeigen",
		"Das Bild konnte nicht angezeigt werden.",
		"<",
		"Vorheriges Bild",
		">",
		"Nächstes Bild",
		"▶",
		"Abspielen",
		"« 10 s",
		"10 Sekunden zurück",
		"10 s »",
		"10 Sekunden vor",
		"Die Aufnahme konnte nicht abgespielt werden.",
		"0:00 / 0:00",
		"−",
		"Langsamer",
		"1×",
		"+",
		"Schneller",
		"Zu dieser Person wechseln",
	};
	return texts;
}

// docs/requirements/req_0046.md, docs/requirements/req_0004.md
bool
ShowsEveryTextOfTheMainWindowInGerman() {
	const GermanTranslations translations;
	CHECK(translations.Installed(), true);
	DiskFolder folder;
	// Warns, as it has no Relations File.
	folder.AddPerson(
		15,
		"15",
		R"("DateOfBirth": "1850", "Title": "", "PlaceOfResidence": [
			{"Name": "Hamburg", "StartDate": "1850", "EndDate": "1870"}, {"EndDate": "1880"}])");
	Browser browser;
	browser.Open(folder);
	browser.questions.dataFolders.emplace_back(folder.Path());
	browser.Trigger("Datenordner öffnen …");
	browser.Press("Suchen");
	browser.Click(15);
	for (QLineEdit* field : browser.Window().findChildren<QLineEdit*>()) {
		if (field->isVisible()) {
			field->setText(QStringLiteral("1850"));
		}
	}
	browser.Window().findChild<QSlider*>()->setValue(1);
	Strings notGerman;
	for (const std::string& text : AllTexts(browser)) {
		// The number of entries does not matter.
		const bool isSlider = text.rfind("mindestens 1 von ", 0) == 0;
		if (!isSlider && GermanTexts().count(text) == 0) {
			notGerman.push_back(text);
		}
	}
	CHECK(notGerman, Strings{});
	Strings missing;
	const std::set<std::string> shown = AllTexts(browser);
	for (const std::string& text : GermanTexts()) {
		if (text != "mindestens 1 von 2" && shown.count(text) == 0) {
			missing.push_back(text);
		}
	}
	CHECK(missing, Strings{});
	return true;
}

// docs/requirements/req_0046.md: the number of Persons found has a plural.
bool
TheNumberOfPersonsFoundIsGerman() {
	const GermanTranslations translations;
	DiskFolder folder;
	folder.AddPerson(1, "1").AddPerson(2, "2").SetRelations({});
	Browser browser;
	browser.questions.dataFolders.emplace_back(folder.Path());
	browser.Trigger("Datenordner öffnen …");
	browser.Press("Suchen");
	CHECK(browser.Shows("2 Personen gefunden"), true);
	browser.Type("&Titel:", "Dr.", true);
	CHECK(browser.Shows("0 Personen gefunden"), true);
	return true;
}

// docs/requirements/req_0057.md, docs/user_interface.md#principles
bool
EveryLabelOfAFieldLeadsToItWithALetterOfItsOwn() {
	const GermanTranslations translations;
	Browser browser;
	std::set<QChar> letters;
	Strings wrong;
	std::size_t count = 0;
	for (const QLabel* label : browser.Window().findChildren<QLabel*>()) {
		if (label->buddy() == nullptr) {
			continue;
		}
		++count;
		const QChar letter = ShortcutLetter(label->text());
		if (letter.isNull() || !letters.insert(letter).second) {
			wrong.push_back(label->text().toStdString());
		}
	}
	for (const QMenu* menu : browser.Window().findChildren<QMenu*>()) {
		const QChar letter = ShortcutLetter(menu->title());
		if (!letter.isNull() && !letters.insert(letter).second) {
			wrong.push_back(menu->title().toStdString());
		}
	}
	CHECK(wrong, Strings{});
	// The twelve Details, the slider and the Distance.
	CHECK(count, 14U);
	return true;
}

// docs/requirements/req_0057.md, docs/user_interface.md#principles: in the order shown.
bool
TabMovesThroughTheSearchInTheOrderShown() {
	DiskFolder folder;
	folder.AddPerson(1, "1").SetRelations({});
	Browser browser;
	browser.Open(folder);
	browser.Press("Search");
	for (const char* name : {"Anna", "Maria"}) {
		browser.Type("First Names:", name, true);
	}
	QWidget& window = browser.Window();
	window.activateWindow();
	CHECK(QTest::qWaitForWindowActive(&window), true);
	const char* const labels[] = {
		"Title of Nobility:",
		"Last Names:",
		"Gender:",
		"Date of Birth:",
		"Place of Birth:",
		"Date of Death:",
		"Place of Death:",
		"Professions:",
		"Places of Residence:",
		"Remarks:",
		"Must Match:",
	};
	const auto pressTab = [&window] { QTest::keyClick(window.focusWidget(), Qt::Key_Tab); };
	browser.Field("Title:")->setFocus();
	// The × of both tags, then the field after them.
	for (int tag = 0; tag < 2; ++tag) {
		pressTab();
		CHECK(qobject_cast<QAbstractButton*>(window.focusWidget()) != nullptr, true);
	}
	pressTab();
	CHECK(window.focusWidget() == browser.Field("First Names:"), true);
	for (const char* label : labels) {
		pressTab();
		CHECK(window.focusWidget() == browser.Field(label), true);
	}
	pressTab();
	CHECK(window.focusWidget() == browser.Button("Search"), true);
	pressTab();
	CHECK(window.focusWidget() == browser.CardOf(1), true);
	return true;
}

// docs/requirements/req_0057.md, docs/user_interface.md#principles
bool
TabMovesThroughTheCardsOfTheRelationsInTheOrderShown() {
	DiskFolder folder;
	folder.AddPerson(1, "1").AddPerson(2, "2").AddPerson(3, "3").AddPerson(4, "4").AddPerson(
		5,
		"5");
	folder.AddPerson(6, "6").SetRelations({
		"1,2,Unrestricted",
		"1,3,Unrestricted",
		"1,4,StrictlyLower",
		"5,1,StrictlyLower",
		"6,1,StrictlyLower",
	});
	Browser browser;
	browser.Open(folder);
	browser.Press("Search");
	browser.Click(1);
	browser.ShowTab("Relations");
	QWidget& window = browser.Window();
	window.activateWindow();
	CHECK(QTest::qWaitForWindowActive(&window), true);
	// From the tab on.
	browser.Tabs().currentWidget()->setFocus();
	for (const PersonId person : {5, 6, 3, 1, 2, 4}) {
		QTest::keyClick(window.focusWidget(), Qt::Key_Tab);
		CHECK(window.focusWidget() == browser.CardOf(person), true);
	}
	return true;
}

// docs/user_interface.md#principles: what gets the focus is scrolled into view.
bool
ACardThatGetsTheFocusIsScrolledIntoView() {
	DiskFolder folder;
	for (PersonId person = 1; person < 60; ++person) {
		folder.AddPerson(person, std::to_string(person));
	}
	folder.SetRelations({});
	Browser browser;
	browser.Open(folder);
	browser.Press("Search");
	QWidget& window = browser.Window();
	window.activateWindow();
	CHECK(QTest::qWaitForWindowActive(&window), true);
	CHECK(browser.CardOf(59)->visibleRegion().isEmpty(), true);
	browser.CardOf(1)->setFocus();
	for (PersonId person = 2; person < 60; ++person) {
		QTest::keyClick(window.focusWidget(), Qt::Key_Tab);
	}
	CHECK(window.focusWidget() == browser.CardOf(59), true);
	CHECK(browser.CardOf(59)->visibleRegion().isEmpty(), false);
	return true;
}

// docs/requirements/req_0057.md, docs/user_interface.md#principles
bool
TabMovesThroughTheNoticeInTheOrderShown() {
	DiskFolder folder;
	// Warns, as it has no Relations File.
	folder.AddPerson(1, "1");
	Browser browser;
	browser.Open(folder);
	QWidget& window = browser.Window();
	window.activateWindow();
	CHECK(QTest::qWaitForWindowActive(&window), true);
	QAbstractButton* show = browser.Button("Show …");
	CHECK(show != nullptr, true);
	show->setFocus();
	QTest::keyClick(show, Qt::Key_Tab);
	CHECK(window.focusWidget() == browser.Button("×"), true);
	return true;
}

// A main window that is too low for its search fields, with many Persons found.
class LowBrowser : public Browser {
public:
	// With the texts of the menu entry and the button, which may be translated.
	explicit LowBrowser(const char* aOpen = "Open Data Folder …", const char* aSearch = "Search") {
		for (PersonId person = 1; person < 60; ++person) {
			myFolder.AddPerson(person, std::to_string(person));
		}
		myFolder.SetRelations({});
		questions.dataFolders.emplace_back(myFolder.Path());
		Trigger(aOpen);
		constexpr int width = 1000;
		constexpr int height = 300;
		Window().resize(width, height);
		Press(aSearch);
		Window().activateWindow();
	}

	[[nodiscard]] const DiskFolder& Folder() const { return myFolder; }
	// Of the area that the widget is in.
	static QScrollBar& ScrollBar(const QWidget& aWidget) {
		QWidget* parent = aWidget.parentWidget();
		while (qobject_cast<QScrollArea*>(parent) == nullptr) {
			parent = parent->parentWidget();
		}
		return *qobject_cast<QScrollArea*>(parent)->verticalScrollBar();
	}

private:
	DiskFolder myFolder;
};

// docs/requirements/req_0057.md, docs/user_interface.md#principles
bool
AFieldReachedWithItsLetterIsScrolledIntoView() {
	const GermanTranslations translations;
	LowBrowser browser("Datenordner öffnen …", "Suchen");
	QWidget& window = browser.Window();
	CHECK(QTest::qWaitForWindowActive(&window), true);
	const QWidget* field = nullptr;
	QChar letter;
	for (const QLabel* label : window.findChildren<QLabel*>()) {
		if (label->buddy() != nullptr && Shown(label->text()) == "Bemerkungen:") {
			field = label->buddy();
			letter = ShortcutLetter(label->text());
		}
	}
	CHECK(field != nullptr, true);
	CHECK(field->visibleRegion().isEmpty(), true);
	QTest::keyClick(&window, letter.toLatin1(), Qt::AltModifier);
	CHECK(field->hasFocus(), true);
	CHECK(field->visibleRegion().isEmpty(), false);
	return true;
}

// docs/user_interface.md#principles: also from a part that is scrolled on its own.
bool
ACardReachedFromTheSearchIsScrolledIntoView() {
	LowBrowser browser;
	CHECK(QTest::qWaitForWindowActive(&browser.Window()), true);
	const Card* first = browser.CardOf(1);
	QScrollBar& bar = LowBrowser::ScrollBar(*first);
	bar.setValue(bar.maximum());
	CHECK(first->visibleRegion().isEmpty(), true);
	browser.Button("Search")->setFocus();
	QTest::keyClick(browser.Button("Search"), Qt::Key_Tab);
	CHECK(first->hasFocus(), true);
	CHECK(first->visibleRegion().isEmpty(), false);
	return true;
}

// docs/user_interface.md#browsing-application: a click selects the Person of the card, so that the
// card must not move away while the mouse button is pressed.
bool
ACardThatIsPressedDoesNotMove() {
	LowBrowser browser;
	CHECK(QTest::qWaitForWindowActive(&browser.Window()), true);
	Card* card = browser.CardOf(3);
	QScrollBar& bar = LowBrowser::ScrollBar(*card);
	// Only the lower half of the card is visible.
	bar.setValue(card->y() + (card->height() / 2));
	const int before = bar.value();
	const QPoint place(card->width() / 2, card->height() - 2);
	QTest::mousePress(card, Qt::LeftButton, Qt::NoModifier, place);
	CHECK(card->hasFocus(), true);
	CHECK(bar.value(), before);
	QTest::mouseRelease(card, Qt::LeftButton, Qt::NoModifier, place);
	CHECK(card->IsHighlighted(), true);
	return true;
}

// docs/user_interface.md#main-window-1: the focus is in the first field, also if the window is not
// active when the Data Folder was opened.
bool
TheSearchOfAnotherDataFolderStartsAtTheTop() {
	LowBrowser browser;
	CHECK(QTest::qWaitForWindowActive(&browser.Window()), true);
	const QWidget* title = browser.Field("Title:");
	QScrollBar& bar = LowBrowser::ScrollBar(*title);
	QWidget other;
	other.show();
	other.activateWindow();
	CHECK(QTest::qWaitForWindowActive(&other), true);
	bar.setValue(bar.maximum());
	CHECK(title->visibleRegion().isEmpty(), true);
	browser.Open(browser.Folder());
	CHECK(browser.Window().focusWidget() == title, true);
	CHECK(title->visibleRegion().isEmpty(), false);
	return true;
}

// docs/user_interface.md#main-window-1
bool
ALongNameDoesNotMakeTheWindowWider() {
	DiskFolder folder;
	const std::string name(500, 'n');
	folder.AddPerson(1, "1", R"("FirstNames": [")" + name + R"("])")
		.AddPerson(2, "2", R"("FirstNames": ["n"])")
		.SetRelations({});
	Browser browser;
	browser.Open(folder);
	browser.Press("Search");
	const auto select = [&browser](PersonId aPerson) {
		browser.Click(aPerson);
		// The layouts pass a new size on one by one.
		for (int layout = 0; layout < 10; ++layout) {
			HandleEvents();
		}
	};
	select(2);
	const int before = browser.Window().minimumSizeHint().width();
	select(1);
	CHECK(browser.Shows(name), true);
	CHECK(browser.Window().minimumSizeHint().width(), before);
	// The whole name can still be seen.
	bool isWhole = false;
	for (const QLabel* label : browser.Window().findChildren<QLabel*>()) {
		isWhole = isWhole || label->toolTip().contains(QString::fromStdString(name));
	}
	CHECK(isWhole, true);
	return true;
}

} // namespace

bool
MainWindowSuite() {
	auto result = SUITE("MainWindow");
	result &= RUN(ShowsEveryTextOfTheMainWindowInGerman);
	result &= RUN(TheNumberOfPersonsFoundIsGerman);
	result &= RUN(EveryLabelOfAFieldLeadsToItWithALetterOfItsOwn);
	result &= RUN(TabMovesThroughTheSearchInTheOrderShown);
	result &= RUN(TabMovesThroughTheCardsOfTheRelationsInTheOrderShown);
	result &= RUN(ACardThatGetsTheFocusIsScrolledIntoView);
	result &= RUN(TabMovesThroughTheNoticeInTheOrderShown);
	result &= RUN(AFieldReachedWithItsLetterIsScrolledIntoView);
	result &= RUN(ACardReachedFromTheSearchIsScrolledIntoView);
	result &= RUN(ACardThatIsPressedDoesNotMove);
	result &= RUN(TheSearchOfAnotherDataFolderStartsAtTheTop);
	result &= RUN(ALongNameDoesNotMakeTheWindowWider);
	return result;
}
