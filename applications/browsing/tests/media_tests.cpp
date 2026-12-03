// Unit tests of the Media of the selected Person in the window of the Browsing Application: the
// note on the cards of Persons with a Recording, the Pictures and "Listen"
// (docs/user_interface.md#around-the-tabs, docs/decisions/adr_0048.md), with simulated input.

#include "media_tests.hpp"

#include "disk_folder.hpp"
#include "url_receiver.hpp"
#include "window_test_support.hpp"

#include <card_content.hpp>
#include <check.hpp>
#include <person.hpp>
#include <qtestkeyboard.h>
#include <widgets/card.hpp>
#include <widgets/family_tree_card.hpp>
#include <widgets/overlay_button.hpp>
#include <widgets/picture_view.hpp>

#include <QAbstractButton>
#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QEnterEvent>
#include <QEvent>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGroupBox>
#include <QImage>
#include <QLabel>
#include <QObject>
#include <QPointF>
#include <QRegularExpression>
#include <QString>
#include <QThreadPool>
#include <QWidget>
#include <Qt>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

namespace {

// Anna with three Pictures and a Recording, her Child Bernd without Media, Clara with one Picture,
// and Dora with two Pictures, of which the first is no image, and a Recording whose file is
// missing.
void
AddFamily(DiskFolder& aFolder) {
	aFolder
		.AddPerson(
			1,
			"1_Anna",
			R"("FirstNames": ["Anna"], "Audio": "Geschichte.wav", )"
			R"("Images": ["Portrait.png", "Bilder/Garten.png", "Hochzeit.png"])")
		.CopyFile("1_Anna/Geschichte.wav", "media/1_Anna_Berger/Geschichte.wav")
		.CopyFile("1_Anna/Portrait.png", "media/1_Anna_Berger/Portrait.png")
		.CopyFile("1_Anna/Bilder/Garten.png", "media/1_Anna_Berger/Bilder/Garten.png")
		.CopyFile("1_Anna/Hochzeit.png", "example/8_Megan_Christensen/Bilder/Hochzeit 1846.png")
		.AddPerson(2, "2_Bernd", R"("FirstNames": ["Bernd"])")
		.AddPerson(3, "3_Clara", R"("FirstNames": ["Clara"], "Images": ["Clara.png"])")
		.CopyFile("3_Clara/Clara.png", "media/1_Anna_Berger/Portrait.png")
		.AddPerson(
			4,
			"4_Dora",
			R"("FirstNames": ["Dora"], "Audio": "verloren.mp3", )"
			R"("Images": ["Kaputt.png", "Dora.png"])")
		.AddFile("4_Dora/Kaputt.png", "no picture")
		.CopyFile("4_Dora/Dora.png", "media/1_Anna_Berger/Portrait.png")
		.SetRelations({"1,2,StrictlyLower,Sohn,,"});
}

// Opens the Data Folder, and selects the Person through the search.
void
Select(Browser& aBrowser, const DiskFolder& aFolder, PersonId aPerson) {
	aBrowser.Open(aFolder);
	aBrowser.Press("Search");
	aBrowser.Click(aPerson);
}

// The first line of the visible card of the Person; "-" if there is none.
std::string
FirstLineOf(Browser& aBrowser, PersonId aPerson) {
	const Card* card = aBrowser.CardOf(aPerson);
	if (card == nullptr) {
		return "-";
	}
	return card->accessibleName().section(QStringLiteral("\n"), 0, 0).toStdString();
}

// The card of the Person in the Family Tree; a null pointer if there is none.
const FamilyTreeCard*
TreeCardOf(Browser& aBrowser, PersonId aPerson) {
	QThreadPool::globalInstance()->waitForDone();
	HandleEvents();
	for (const QGraphicsItem* item :
		 aBrowser.Window().findChild<QGraphicsView*>()->scene()->items()) {
		const auto* card = dynamic_cast<const FamilyTreeCard*>(item);
		if (card != nullptr && card->ShownPerson() == aPerson) {
			return card;
		}
	}
	return nullptr;
}

PictureView&
Picture(Browser& aBrowser) {
	for (QWidget* widget : aBrowser.Window().findChildren<QWidget*>()) {
		auto* picture = dynamic_cast<PictureView*>(widget);
		if (picture != nullptr) {
			return *picture;
		}
	}
	std::abort();
}

// The visible label that says which Picture is shown, e.g. "2 / 3"; a null pointer if there is
// none.
const QLabel*
Number(Browser& aBrowser) {
	const QRegularExpression number(QStringLiteral("^\\d+ / \\d+$"));
	for (const QLabel* label : aBrowser.Window().findChildren<QLabel*>()) {
		if (label->isVisible() && number.match(label->text()).hasMatch()) {
			return label;
		}
	}
	return nullptr;
}

// Which Picture is shown, with its file name, e.g. "2 / 3 Garten.png"; "-" if none is.
std::string
ShownPicture(Browser& aBrowser) {
	const QLabel* number = Number(aBrowser);
	if (number == nullptr || !Picture(aBrowser).isVisible()) {
		return "-";
	}
	return (number->text() + QStringLiteral(" ") + number->toolTip()).toStdString();
}

const OverlayButton&
Overlay(Browser& aBrowser, const char* aSign) {
	for (const QAbstractButton* button : aBrowser.Window().findChildren<QAbstractButton*>()) {
		const auto* overlay = dynamic_cast<const OverlayButton*>(button);
		if (overlay != nullptr && overlay->text() == QString::fromUtf8(aSign)) {
			return *overlay;
		}
	}
	std::abort();
}

void
SendEnter(QWidget& aWidget) {
	QEnterEvent enter(QPointF(1, 1), QPointF(1, 1), QPointF(1, 1));
	QCoreApplication::sendEvent(&aWidget, &enter);
	HandleEvents();
}

void
SendLeave(QWidget& aWidget) {
	QEvent leave(QEvent::Leave);
	QCoreApplication::sendEvent(&aWidget, &leave);
	HandleEvents();
}

// docs/features/ftr_0005.md#seeing-who-has-a-story, docs/user_interface.md#browsing-application:
// in the search, the Relations and the Family Tree.
bool
TheCardsOfPersonsWithARecordingEndInANote() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 2);
	CHECK(FirstLineOf(browser, 1), "Anna ♪");
	CHECK(FirstLineOf(browser, 2), "Bernd");
	browser.ShowTab("Relations");
	CHECK(FirstLineOf(browser, 1), "Anna ♪");
	CHECK(FirstLineOf(browser, 2), "Bernd");
	browser.Click(1);
	CHECK(FirstLineOf(browser, 1), "Anna ♪");
	CHECK(FirstLineOf(browser, 2), "Bernd");
	browser.ShowTab("Family Tree");
	const FamilyTreeCard* anna = TreeCardOf(browser, 1);
	const FamilyTreeCard* bernd = TreeCardOf(browser, 2);
	CHECK(anna != nullptr && bernd != nullptr, true);
	CHECK(anna->Content().hasRecording, true);
	CHECK(bernd->Content().hasRecording, false);
	return true;
}

// docs/user_interface.md#browsing-application: the note makes the card wider.
bool
TheNoteIsPartOfTheSizeOfTheCard() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 1);
	const Card* card = browser.CardOf(1);
	CHECK(card != nullptr, true);
	CardContent without = MakeCardContent(Person(), false);
	without.name = "Anna";
	CHECK(card->sizeHint().width() > CardSize(without, card->fontMetrics()).width(), true);
	return true;
}

// docs/features/ftr_0006.md#looking-at-the-pictures, docs/requirements/req_0048.md
bool
TheFirstPictureOfTheSelectedPersonIsShown() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 1);
	CHECK(ShownPicture(browser), "1 / 3 Portrait.png");
	CHECK(Picture(browser).Image().isNull(), false);
	CHECK(browser.Shows("The picture could not be shown."), false);
	CHECK(browser.Button("Open") != nullptr, true);
	CHECK(browser.Button("Show in Folder") != nullptr, true);
	return true;
}

// docs/features/ftr_0006.md#switching-between-the-pictures,
// docs/features/ftr_0006.md#round-and-round
bool
SwitchingGoesRoundAndRound() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 1);
	browser.Press(">");
	CHECK(ShownPicture(browser), "2 / 3 Garten.png");
	browser.Press("<");
	CHECK(ShownPicture(browser), "1 / 3 Portrait.png");
	browser.Press("<");
	CHECK(ShownPicture(browser), "3 / 3 Hochzeit.png");
	browser.Press(">");
	CHECK(ShownPicture(browser), "1 / 3 Portrait.png");
	CHECK(Picture(browser).Image().isNull(), false);
	return true;
}

// docs/features/ftr_0006.md#a-person-without-pictures, docs/requirements/req_0025.md
bool
APersonWithoutPicturesShowsNoBox() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 2);
	CHECK(ShownPicture(browser), "-");
	CHECK(browser.Button("Open") == nullptr, true);
	CHECK(browser.Button("Show in Folder") == nullptr, true);
	CHECK(browser.Button(">") == nullptr, true);
	return true;
}

// docs/features/ftr_0006.md#a-single-picture
bool
ASinglePictureOffersNoSwitching() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	CHECK(ShownPicture(browser), "1 / 1 Clara.png");
	CHECK(browser.Button("<") == nullptr, true);
	CHECK(browser.Button(">") == nullptr, true);
	CHECK(browser.Button("Open") != nullptr, true);
	return true;
}

// docs/features/ftr_0006.md#another-person
bool
AnotherPersonStartsAtTheFirstPicture() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 1);
	browser.Press(">");
	browser.Click(4);
	CHECK(ShownPicture(browser), "1 / 2 Kaputt.png");
	browser.Click(1);
	CHECK(ShownPicture(browser), "1 / 3 Portrait.png");
	return true;
}

// docs/features/ftr_0006.md#a-picture-that-cannot-be-shown
bool
APictureThatCannotBeShownSaysSo() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 4);
	CHECK(ShownPicture(browser), "1 / 2 Kaputt.png");
	CHECK(browser.Shows("The picture could not be shown."), true);
	CHECK(Picture(browser).Image().isNull(), true);
	CHECK(browser.Button("Open") != nullptr, true);
	browser.Press(">");
	CHECK(ShownPicture(browser), "2 / 2 Dora.png");
	CHECK(browser.Shows("The picture could not be shown."), false);
	CHECK(Picture(browser).Image().isNull(), false);
	return true;
}

// docs/user_interface.md#around-the-tabs: a file that is deleted after opening.
bool
APictureDeletedAfterOpeningSaysSo() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 1);
	std::filesystem::remove(folder.Path() / "1_Anna" / "Bilder" / "Garten.png");
	browser.Press(">");
	CHECK(ShownPicture(browser), "2 / 3 Garten.png");
	CHECK(browser.Shows("The picture could not be shown."), true);
	return true;
}

// docs/features/ftr_0006.md#opening-with-the-operating-system, docs/decisions/adr_0048.md
bool
OpenAndShowInFolderHandThePictureToTheOperatingSystem() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 1);
	browser.Press(">");
	const UrlReceiver receiver;
	browser.Press("Open");
	browser.Press("Show in Folder");
	std::vector<std::string> opened;
	opened.reserve(receiver.opened.size());
	for (const QString& path : receiver.opened) {
		opened.push_back(path.toStdString());
	}
	const std::string person = folder.Text() + "/1_Anna";
	CHECK(opened, (std::vector<std::string>{person + "/Bilder/Garten.png", person + "/Bilder"}));
	return true;
}

// docs/user_interface.md#around-the-tabs: "Open" and "Show in Folder" have the same width.
bool
TheButtonsBelowThePictureAreEquallyWide() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 1);
	CHECK(browser.Button("Open")->width(), browser.Button("Show in Folder")->width());
	return true;
}

// docs/user_interface.md#around-the-tabs: as wide as the Details, as high as that allows, at most
// half the height of the Details, and read at the size it is shown at.
bool
APictureIsAsWideAsTheDetailsAndAtMostHalfAsHigh() {
	DiskFolder folder;
	AddFamily(folder);
	QImage tall(10, 100, QImage::Format_RGB32);
	tall.fill(QColor(Qt::darkGreen));
	tall.save(QString::fromStdString(folder.Text() + "/3_Clara/Clara.png"));
	Browser browser;
	Select(browser, folder, 1);
	const auto* details = browser.Window().findChild<QGroupBox*>();
	const PictureView& picture = Picture(browser);
	CHECK(picture.Image().width() > details->width() * 3 / 4, true);
	// Without distorting it, up to rounding.
	CHECK(std::abs((picture.Image().width() * 32) - (picture.Image().height() * 48)) <= 48, true);
	browser.Click(3);
	CHECK(picture.Image().isNull(), false);
	CHECK(picture.Image().height() <= details->height() / 2, true);
	CHECK(picture.Image().height() > details->height() / 3, true);
	CHECK(std::abs(picture.Image().height() - (picture.Image().width() * 10)) <= 10, true);
	return true;
}

// docs/user_interface.md#around-the-tabs: "<" and ">" show only while the mouse is over the
// Picture or one of them has the focus, but Tab reaches them all along.
bool
TheButtonsOverThePictureShowOnlyWhileNeeded() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 1);
	CHECK(Overlay(browser, "<").IsRevealed(), false);
	CHECK(Overlay(browser, ">").IsRevealed(), false);
	SendEnter(Picture(browser));
	CHECK(Overlay(browser, "<").IsRevealed(), true);
	CHECK(Overlay(browser, ">").IsRevealed(), true);
	SendLeave(Picture(browser));
	CHECK(Overlay(browser, ">").IsRevealed(), false);
	browser.Button(">")->setFocus(Qt::TabFocusReason);
	HandleEvents();
	CHECK(Overlay(browser, "<").IsRevealed(), true);
	CHECK(Overlay(browser, ">").IsRevealed(), true);
	browser.Button("Open")->setFocus(Qt::TabFocusReason);
	HandleEvents();
	CHECK(Overlay(browser, ">").IsRevealed(), false);
	CHECK(Overlay(browser, "<").toolTip().toStdString(), "Previous picture");
	CHECK(Overlay(browser, ">").toolTip().toStdString(), "Next picture");
	return true;
}

// docs/requirements/req_0057.md, docs/user_interface.md#principles
bool
TabMovesThroughTheMediaInTheOrderShown() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 1);
	browser.Button("▶ Listen")->setFocus(Qt::TabFocusReason);
	std::vector<std::string> reached;
	for (int step = 0; step < 4; ++step) {
		QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
		HandleEvents();
		const auto* button = qobject_cast<const QAbstractButton*>(QApplication::focusWidget());
		reached.push_back(button == nullptr ? "-" : button->text().toStdString());
	}
	CHECK(reached, (std::vector<std::string>{"<", ">", "Open", "Show in Folder"}));
	return true;
}

// docs/features/ftr_0005.md#a-person-without-a-story,
// docs/features/ftr_0005.md#a-recording-whose-file-is-missing
bool
ListenIsOnlyOfferedForARecordingThatExists() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 1);
	CHECK(browser.Button("▶ Listen") != nullptr, true);
	browser.Click(2);
	CHECK(browser.Button("▶ Listen") == nullptr, true);
	browser.Click(4);
	CHECK(browser.Button("▶ Listen") == nullptr, true);
	CHECK(browser.Shows("Not everything in the Data Folder could be read."), true);
	return true;
}

// docs/features/ftr_0003.md#nobody-selected
bool
WhileNobodyIsSelectedThereAreNoMedia() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	browser.Open(folder);
	CHECK(ShownPicture(browser), "-");
	CHECK(browser.Button("▶ Listen") == nullptr, true);
	return true;
}

} // namespace

bool
MediaSuite() {
	auto result = SUITE("Media");
	result &= RUN(TheCardsOfPersonsWithARecordingEndInANote);
	result &= RUN(TheNoteIsPartOfTheSizeOfTheCard);
	result &= RUN(TheFirstPictureOfTheSelectedPersonIsShown);
	result &= RUN(SwitchingGoesRoundAndRound);
	result &= RUN(APersonWithoutPicturesShowsNoBox);
	result &= RUN(ASinglePictureOffersNoSwitching);
	result &= RUN(AnotherPersonStartsAtTheFirstPicture);
	result &= RUN(APictureThatCannotBeShownSaysSo);
	result &= RUN(APictureDeletedAfterOpeningSaysSo);
	result &= RUN(OpenAndShowInFolderHandThePictureToTheOperatingSystem);
	result &= RUN(TheButtonsBelowThePictureAreEquallyWide);
	result &= RUN(APictureIsAsWideAsTheDetailsAndAtMostHalfAsHigh);
	result &= RUN(TheButtonsOverThePictureShowOnlyWhileNeeded);
	result &= RUN(TabMovesThroughTheMediaInTheOrderShown);
	result &= RUN(ListenIsOnlyOfferedForARecordingThatExists);
	result &= RUN(WhileNobodyIsSelectedThereAreNoMedia);
	return result;
}
