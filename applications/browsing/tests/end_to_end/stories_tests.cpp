// End-to-end tests of docs/features/ftr_0005.md, Listening to the Stories in the Family Tree, in
// the window. The Recordings play for real, without a sound card; the tests wait for what the
// player shows instead of for a time.

#include "stories_tests.hpp"

#include "browsing_application.hpp"

#include <check.hpp>
#include <person.hpp>
#include <qtestsupport_core.h>

#include <QElapsedTimer>
#include <Qt>
#include <string>
#include <vector>

namespace {

using end_to_end::BrowsingApplication;
using end_to_end::DataFolder;
using end_to_end::TreeCard;
using end_to_end::WaitUntil;

constexpr PersonId theAnna = 1;
constexpr PersonId theBernd = 2;
constexpr PersonId theClara = 3;

const char* const theListen = "▶ Anhören";
const char* const theFailure = "Die Aufnahme konnte nicht abgespielt werden.";

// How long Sunday_Plans.mp3 is, and how far a position read later may be from where it was.
constexpr int theLength = 170000;
constexpr int theMinute = 60000;
constexpr int theJump = 10000;
constexpr int theTolerance = 1500;

// Anna with a Recording of one second and her Child Bernd without one, Clara and Emil each with
// one of 2:50, and Dora with a Recording that is no audio.
void
AddFamily(DataFolder& aFolder) {
	aFolder.AddPerson(theAnna, "1_Anna", R"("FirstNames": ["Anna"], "Audio": "Geschichte.wav")")
		.CopyFile("1_Anna/Geschichte.wav", "media/1_Anna_Berger/Geschichte.wav")
		.AddPerson(theBernd, "2_Bernd", R"("FirstNames": ["Bernd"])")
		.AddPerson(theClara, "3_Clara", R"("FirstNames": ["Clara"], "Audio": "Sunday_Plans.mp3")")
		.CopyFile("3_Clara/Sunday_Plans.mp3", "example/1_Philippa_Perry/Sunday_Plans.mp3")
		.AddPerson(4, "4_Dora", R"("FirstNames": ["Dora"], "Audio": "Kaputt.mp3")")
		.AddFile("4_Dora/Kaputt.mp3", "no recording")
		.AddPerson(5, "5_Emil", R"("FirstNames": ["Emil"], "Audio": "Sunday_Plans.mp3")")
		.CopyFile("5_Emil/Sunday_Plans.mp3", "example/1_Philippa_Perry/Sunday_Plans.mp3")
		.SetRelations({"1,2,StrictlyLower,Sohn,,"});
}

// Opens the Data Folder, and selects the Person through the search, by the name on their card.
void
Select(BrowsingApplication& aBrowsing, const DataFolder& aFolder, const std::string& aCard) {
	aBrowsing.Open(aFolder.Path());
	aBrowsing.Search();
	aBrowsing.ClickCard(aCard);
}

// Selects the Person, and then selects them again in the tab "Stammbaum".
void
SelectInFamilyTree(
	BrowsingApplication& aBrowsing,
	const DataFolder& aFolder,
	const std::string& aCard,
	PersonId aPerson) {
	Select(aBrowsing, aFolder, aCard);
	aBrowsing.OpenTab("Stammbaum");
	aBrowsing.ClickTreeCard(aPerson);
}

// The first line of the card of the Person in the Family Tree; "-" if it is not shown.
std::string
FirstLineInFamilyTree(const BrowsingApplication& aBrowsing, PersonId aPerson) {
	for (const TreeCard& card : aBrowsing.TreeCards()) {
		if (card.person == aPerson) {
			return card.firstLine;
		}
	}
	return "-";
}

// Whether the player shows that it plays, and its slider moves on.
bool
Plays(const BrowsingApplication& aBrowsing) {
	if (!WaitUntil([&aBrowsing] { return aBrowsing.ShowsButton("⏸"); })) {
		return false;
	}
	const int from = aBrowsing.PlayerPosition();
	return WaitUntil([&aBrowsing, from] { return aBrowsing.PlayerPosition() > from; });
}

// Whether the player shows that it does not play, and its slider stands still.
bool
StandsStill(const BrowsingApplication& aBrowsing) {
	if (!aBrowsing.ShowsButton("▶")) {
		return false;
	}
	const int standing = aBrowsing.PlayerPosition();
	// Long enough for the slider to move on several times, if it played.
	constexpr int aWhile = 500;
	QTest::qWait(aWhile);
	return aBrowsing.PlayerPosition() == standing;
}

// Starts the Recording of the selected Person, and waits until it plays.
bool
Listen(BrowsingApplication& aBrowsing) {
	aBrowsing.ClickButton(theListen);
	return Plays(aBrowsing);
}

bool
IsNear(int aPosition, int aExpected) {
	return aPosition >= aExpected && aPosition < aExpected + theTolerance;
}

// Moves the Recording of 2:50 that is playing to one minute, and returns where it then stands.
int
PlayAtOneMinute(BrowsingApplication& aBrowsing) {
	aBrowsing.ClickPlayerSlider(static_cast<double>(theMinute) / theLength);
	WaitUntil([&aBrowsing] { return aBrowsing.PlayerPosition() > theMinute / 2; });
	return aBrowsing.PlayerPosition();
}

// How many milliseconds of the Recording play per millisecond.
double
Pace(const BrowsingApplication& aBrowsing) {
	constexpr int aWhile = 2000;
	QElapsedTimer timer;
	const int from = aBrowsing.PlayerPosition();
	timer.start();
	QTest::qWait(aWhile);
	return (aBrowsing.PlayerPosition() - from) / static_cast<double>(timer.elapsed());
}

bool
IsAbout(double aPace, double aExpected) {
	constexpr double tolerance = 0.12;
	return aPace > aExpected - tolerance && aPace < aExpected + tolerance;
}

// docs/features/ftr_0005.md#listening-to-a-story
bool
ARecordingStartedFromTheFamilyTreePlays() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	SelectInFamilyTree(browsing, folder, "Clara ♪", theClara);
	CHECK(Listen(browsing), true);
	CHECK(browsing.PlayerName(), "Clara");
	return true;
}

// docs/features/ftr_0005.md#pausing-and-continuing
bool
ARecordingContinuesWhereItWasPaused() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder, "Clara ♪");
	CHECK(Listen(browsing), true);
	browsing.ClickButton("⏸");
	CHECK(StandsStill(browsing), true);
	const int paused = browsing.PlayerPosition();
	browsing.ClickButton("▶");
	CHECK(Plays(browsing), true);
	CHECK(IsNear(browsing.PlayerPosition(), paused), true);
	return true;
}

// docs/features/ftr_0005.md#a-person-without-a-story
bool
NoRecordingIsOfferedForAPersonWithoutOne() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	SelectInFamilyTree(browsing, folder, "Bernd", theBernd);
	CHECK(browsing.Selected(), "Bernd");
	CHECK(browsing.ShowsButton(theListen), false);
	return true;
}

// docs/features/ftr_0005.md#seeing-who-has-a-story
bool
TheCardOfAPersonWithARecordingShowsIt() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	SelectInFamilyTree(browsing, folder, "Bernd", theBernd);
	CHECK(FirstLineInFamilyTree(browsing, theAnna), "Anna ♪");
	CHECK(FirstLineInFamilyTree(browsing, theBernd), "Bernd");
	return true;
}

// docs/features/ftr_0005.md#walking-on-while-listening
bool
TheRecordingPlaysOnWhileAnotherPersonIsSelected() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder, "Clara ♪");
	CHECK(Listen(browsing), true);
	browsing.ClickCard("Bernd");
	CHECK(browsing.Selected(), "Bernd");
	CHECK(Plays(browsing), true);
	CHECK(browsing.PlayerName(), "Clara");
	return true;
}

// docs/features/ftr_0005.md#back-to-the-storyteller
bool
TheNameInThePlayerSelectsWhoseRecordingItIs() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder, "Clara ♪");
	CHECK(Listen(browsing), true);
	browsing.ClickCard("Bernd");
	browsing.ClickPlayerName();
	CHECK(browsing.Selected(), "Clara");
	CHECK(Plays(browsing), true);
	return true;
}

// docs/features/ftr_0005.md#another-story
bool
AnotherRecordingPlaysFromItsBeginningInstead() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder, "Clara ♪");
	CHECK(Listen(browsing), true);
	CHECK(PlayAtOneMinute(browsing) > theMinute / 2, true);
	browsing.ClickCard("Emil ♪");
	CHECK(Listen(browsing), true);
	CHECK(browsing.PlayerPosition() < theTolerance, true);
	CHECK(browsing.PlayerName(), "Emil");
	return true;
}

// docs/features/ftr_0005.md#jumping-forward-and-back: the slider is clicked at one minute, which
// it reaches up to the width of a pixel, so the jumps are measured from where it stands then.
bool
JumpingGoesTenSecondsForwardAndBack() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder, "Clara ♪");
	CHECK(Listen(browsing), true);
	const int start = PlayAtOneMinute(browsing);
	CHECK(start > theMinute - (2 * theTolerance) && start < theMinute + (2 * theTolerance), true);
	browsing.ClickButton("10 s »");
	CHECK(
		WaitUntil(
			[&browsing, start] { return IsNear(browsing.PlayerPosition(), start + theJump); }),
		true);
	CHECK(Plays(browsing), true);
	browsing.ClickButton("« 10 s");
	browsing.ClickButton("« 10 s");
	CHECK(
		WaitUntil(
			[&browsing, start] { return IsNear(browsing.PlayerPosition(), start - theJump); }),
		true);
	CHECK(Plays(browsing), true);
	return true;
}

// docs/features/ftr_0005.md#faster-and-slower
bool
TheRecordingPlaysFasterAndSlowerAgain() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder, "Clara ♪");
	CHECK(Listen(browsing), true);
	CHECK(browsing.Shows("1×"), true);
	browsing.ClickButton("+");
	CHECK(browsing.Shows("1,25×"), true);
	CHECK(IsAbout(Pace(browsing), 1.25), true);
	browsing.ClickButton("−");
	CHECK(browsing.Shows("1×"), true);
	CHECK(IsAbout(Pace(browsing), 1.0), true);
	return true;
}

// docs/features/ftr_0005.md#with-the-media-keys
bool
TheMediaKeyPausesAndContinuesFromASearchField() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder, "Clara ♪");
	CHECK(Listen(browsing), true);
	browsing.Type("Vornamen:", "Cla");
	browsing.Press(Qt::Key_MediaTogglePlayPause);
	CHECK(StandsStill(browsing), true);
	const int paused = browsing.PlayerPosition();
	browsing.Press(Qt::Key_MediaTogglePlayPause);
	CHECK(Plays(browsing), true);
	CHECK(IsNear(browsing.PlayerPosition(), paused), true);
	CHECK(browsing.FieldText("Vornamen:"), "Cla");
	return true;
}

// docs/features/ftr_0005.md#at-the-end
bool
ARecordingAtItsEndPlaysFromItsBeginning() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder, "Anna ♪");
	browsing.ClickButton(theListen);
	CHECK(
		WaitUntil(
			[&browsing] { return browsing.PlayerPosition() > 0 && browsing.ShowsButton("▶"); }),
		true);
	browsing.ClickButton("▶");
	CHECK(WaitUntil([&browsing] { return browsing.ShowsButton("⏸"); }), true);
	// Less than the whole Recording of one second.
	constexpr int nearItsBeginning = 900;
	CHECK(browsing.PlayerPosition() < nearItsBeginning, true);
	return true;
}

// docs/features/ftr_0005.md#a-recording-whose-file-is-missing
bool
NoRecordingIsOfferedWhoseFileIsMissing() {
	DataFolder folder;
	folder.AddPerson(1, "1_Emil", R"("FirstNames": ["Emil"], "Audio": "verloren.mp3")")
		.SetRelations({});
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	CHECK(browsing.Shows("Nicht alles im Datenordner konnte gelesen werden."), true);
	browsing.Search();
	browsing.ClickCard("Emil");
	browsing.OpenTab("Stammbaum");
	browsing.ClickTreeCard(1);
	CHECK(browsing.Selected(), "Emil");
	CHECK(FirstLineInFamilyTree(browsing, 1), "Emil");
	CHECK(browsing.ShowsButton(theListen), false);
	return true;
}

// docs/features/ftr_0005.md#a-recording-that-cannot-be-played
bool
ARecordingThatCannotBePlayedSaysSo() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder, "Dora ♪");
	browsing.ClickButton(theListen);
	CHECK(WaitUntil([&browsing] { return browsing.Shows(theFailure); }), true);
	browsing.ClickCard("Clara ♪");
	CHECK(browsing.Selected(), "Clara");
	CHECK(Listen(browsing), true);
	CHECK(browsing.Shows(theFailure), false);
	return true;
}

// docs/features/ftr_0005.md#another-data-folder
bool
AnotherDataFolderEmptiesThePlayer() {
	DataFolder folder;
	AddFamily(folder);
	DataFolder other("other");
	other.AddPerson(1, "1_Otto", R"("FirstNames": ["Otto"])").SetRelations({});
	BrowsingApplication browsing;
	Select(browsing, folder, "Clara ♪");
	CHECK(Listen(browsing), true);
	browsing.Open(other.Path());
	CHECK(StandsStill(browsing), true);
	CHECK(browsing.PlayerName(), "");
	CHECK(browsing.PlayerTime(), "0:00 / 0:00");
	CHECK(browsing.IsEnabled("▶"), false);
	return true;
}

// docs/features/ftr_0005.md#before-any-story
bool
ThePlayerIsEmptyBeforeAnyStory() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	CHECK(browsing.PlayerName(), "");
	CHECK(browsing.PlayerTime(), "0:00 / 0:00");
	for (const char* control : {"▶", "« 10 s", "10 s »", "−", "+"}) {
		CHECK(browsing.IsEnabled(control), false);
	}
	CHECK(browsing.IsPlayerSliderEnabled(), false);
	return true;
}

} // namespace

bool
StoriesSuite() {
	auto result = SUITE("Listening to the Stories in the Family Tree");
	result &= RUN(ARecordingStartedFromTheFamilyTreePlays);
	result &= RUN(ARecordingContinuesWhereItWasPaused);
	result &= RUN(NoRecordingIsOfferedForAPersonWithoutOne);
	result &= RUN(TheCardOfAPersonWithARecordingShowsIt);
	result &= RUN(TheRecordingPlaysOnWhileAnotherPersonIsSelected);
	result &= RUN(TheNameInThePlayerSelectsWhoseRecordingItIs);
	result &= RUN(AnotherRecordingPlaysFromItsBeginningInstead);
	result &= RUN(JumpingGoesTenSecondsForwardAndBack);
	result &= RUN(TheRecordingPlaysFasterAndSlowerAgain);
	result &= RUN(TheMediaKeyPausesAndContinuesFromASearchField);
	result &= RUN(ARecordingAtItsEndPlaysFromItsBeginning);
	result &= RUN(NoRecordingIsOfferedWhoseFileIsMissing);
	result &= RUN(ARecordingThatCannotBePlayedSaysSo);
	result &= RUN(AnotherDataFolderEmptiesThePlayer);
	result &= RUN(ThePlayerIsEmptyBeforeAnyStory);
	return result;
}
