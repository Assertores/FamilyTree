// Unit tests of "Listen" and the player of the Browsing Application
// (docs/user_interface.md#around-the-tabs, docs/decisions/adr_0048.md), with simulated input and
// the real QMediaPlayer, whose state the tests wait for instead of a time.

#include "player_tests.hpp"

#include "disk_folder.hpp"
#include "window_test_support.hpp"

#include <check.hpp>
#include <german_translations.hpp>
#include <person.hpp>
#include <qtestkeyboard.h>
#include <qtestmouse.h>
#include <qtestsupport_core.h>
#include <widgets/player_part.hpp>

#include <QAbstractButton>
#include <QApplication>
#include <QGraphicsView>
#include <QLabel>
#include <QLineEdit>
#include <QMediaPlayer>
#include <QObject>
#include <QPoint>
#include <QSize>
#include <QSlider>
#include <QString>
#include <QUrl>
#include <QWidget>
#include <Qt>
#include <QtTypes>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace {

using Strings = std::vector<std::string>;

constexpr qint64 theMinute = 60000;
constexpr qint64 theTolerance = 1500;

// Anna with a Recording of one second, Bernd without one, Clara with one of 2:50, and Dora with a
// Recording that is no audio.
void
AddFamily(DiskFolder& aFolder) {
	aFolder.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"], "Audio": "Geschichte.wav")")
		.CopyFile("1_Anna/Geschichte.wav", "media/1_Anna_Berger/Geschichte.wav")
		.AddPerson(2, "2_Bernd", R"("FirstNames": ["Bernd"])")
		.AddPerson(3, "3_Clara", R"("FirstNames": ["Clara"], "Audio": "Sunday_Plans.mp3")")
		.CopyFile("3_Clara/Sunday_Plans.mp3", "example/1_Philippa_Perry/Sunday_Plans.mp3")
		.AddPerson(4, "4_Dora", R"("FirstNames": ["Dora"], "Audio": "Kaputt.mp3")")
		.AddFile("4_Dora/Kaputt.mp3", "no recording")
		.SetRelations({"1,2,StrictlyLower,Sohn,,"});
}

// Opens the Data Folder, and selects the Person through the search.
void
Select(Browser& aBrowser, const DiskFolder& aFolder, PersonId aPerson) {
	aBrowser.Open(aFolder);
	aBrowser.Press("Search");
	aBrowser.Click(aPerson);
}

// Whether aCondition came true within a few seconds, while the events are handled.
bool
WaitUntil(const std::function<bool()>& aCondition) {
	constexpr int step = 10;
	constexpr int limit = 5000;
	for (int waited = 0; waited < limit; waited += step) {
		if (aCondition()) {
			return true;
		}
		QTest::qWait(step);
	}
	return aCondition();
}

PlayerPart&
Bar(Browser& aBrowser) {
	for (QWidget* widget : aBrowser.Window().findChildren<QWidget*>()) {
		auto* bar = dynamic_cast<PlayerPart*>(widget);
		if (bar != nullptr) {
			return *bar;
		}
	}
	std::abort();
}

QMediaPlayer&
Player(Browser& aBrowser) {
	return *aBrowser.Window().findChild<QMediaPlayer*>();
}

bool
IsPlaying(Browser& aBrowser) {
	const QMediaPlayer& player = Player(aBrowser);
	return player.playbackState() == QMediaPlayer::PlayingState
		   && (player.mediaStatus() == QMediaPlayer::BufferedMedia
			   || player.mediaStatus() == QMediaPlayer::LoadedMedia);
}

// Starts the Recording of the selected Person, and waits until it plays.
bool
Listen(Browser& aBrowser) {
	aBrowser.Press("▶ Listen");
	return WaitUntil([&aBrowser] { return IsPlaying(aBrowser); });
}

// Jumps within the Recording that is playing, and waits until it plays on from there.
bool
PlayAt(Browser& aBrowser, qint64 aPosition) {
	Player(aBrowser).setPosition(aPosition);
	return WaitUntil([&aBrowser, aPosition] {
		return Player(aBrowser).position() >= aPosition && IsPlaying(aBrowser);
	});
}

bool
IsNear(qint64 aPosition, qint64 aExpected) {
	return aPosition >= aExpected && aPosition < aExpected + theTolerance;
}

// The file the player holds, within the Data Folder; empty if it holds none.
std::string
Source(Browser& aBrowser, const DiskFolder& aFolder) {
	const std::string path = Player(aBrowser).source().toLocalFile().toStdString();
	const std::string folder = aFolder.Text() + "/";
	return path.rfind(folder, 0) == 0 ? path.substr(folder.size()) : path;
}

// The name in the bar; empty if none is shown.
std::string
NameInTheBar(Browser& aBrowser) {
	for (const QAbstractButton* button : Bar(aBrowser).findChildren<QAbstractButton*>()) {
		if (button->isVisible() && button->toolTip() == QStringLiteral("Switch to this person")) {
			return button->text().toStdString();
		}
	}
	return "";
}

QSlider&
Slider(Browser& aBrowser) {
	return *Bar(aBrowser).findChild<QSlider*>();
}

// The texts of the bar that are no buttons, e.g. the time and the speed.
Strings
LabelsOfTheBar(Browser& aBrowser) {
	Strings texts;
	for (const QLabel* label : Bar(aBrowser).findChildren<QLabel*>()) {
		if (label->isVisible() && !label->text().isEmpty()) {
			texts.push_back(label->text().toStdString());
		}
	}
	return texts;
}

bool
IsEnabled(Browser& aBrowser, const char* aButton) {
	const QAbstractButton* button = aBrowser.Button(aButton);
	return button != nullptr && button->isEnabled();
}

// docs/features/ftr_0005.md#listening-to-a-story, docs/requirements/req_0012.md
bool
ListenPlaysTheRecordingInTheBar() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 1);
	CHECK(Listen(browser), true);
	CHECK(Source(browser, folder), "1_Anna/Geschichte.wav");
	CHECK(NameInTheBar(browser), "Anna");
	CHECK(browser.Button("⏸") != nullptr, true);
	CHECK(browser.Button("⏸")->toolTip().toStdString(), "Pause");
	return true;
}

// docs/user_interface.md#around-the-tabs
bool
AnEmptyPlayerHasDisabledControls() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 2);
	CHECK(NameInTheBar(browser), "");
	CHECK(IsEnabled(browser, "▶"), false);
	CHECK(IsEnabled(browser, "« 10 s"), false);
	CHECK(IsEnabled(browser, "10 s »"), false);
	CHECK(IsEnabled(browser, "−"), false);
	CHECK(IsEnabled(browser, "+"), false);
	CHECK(Slider(browser).isEnabled(), false);
	CHECK(LabelsOfTheBar(browser), (Strings{"0:00 / 0:00", "1×"}));
	return true;
}

// docs/features/ftr_0005.md#pausing-and-continuing
bool
PausingAndContinuingKeepsThePosition() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	CHECK(Listen(browser), true);
	CHECK(PlayAt(browser, theMinute), true);
	browser.Press("⏸");
	CHECK(Player(browser).playbackState() == QMediaPlayer::PausedState, true);
	const qint64 paused = Player(browser).position();
	CHECK(browser.Button("▶")->toolTip().toStdString(), "Play");
	browser.Press("▶");
	CHECK(WaitUntil([&browser] { return IsPlaying(browser); }), true);
	CHECK(IsNear(Player(browser).position(), paused), true);
	return true;
}

// docs/features/ftr_0005.md#walking-on-while-listening
bool
WalkingOnKeepsTheRecordingPlaying() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	CHECK(Listen(browser), true);
	browser.Click(2);
	CHECK(IsPlaying(browser), true);
	CHECK(Source(browser, folder), "3_Clara/Sunday_Plans.mp3");
	CHECK(NameInTheBar(browser), "Clara");
	CHECK(browser.Button("▶ Listen") == nullptr, true);
	return true;
}

// docs/features/ftr_0005.md#back-to-the-storyteller
bool
TheNameInTheBarSelectsWhoseRecordingItIs() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	CHECK(Listen(browser), true);
	browser.Click(2);
	browser.Press("Clara");
	CHECK(browser.CardOf(3)->IsHighlighted(), true);
	CHECK(browser.Button("▶ Listen") != nullptr, true);
	CHECK(IsPlaying(browser), true);
	CHECK(Source(browser, folder), "3_Clara/Sunday_Plans.mp3");
	return true;
}

// docs/features/ftr_0005.md#another-story
bool
AnotherRecordingPlaysFromItsBeginningInstead() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	CHECK(Listen(browser), true);
	CHECK(PlayAt(browser, theMinute), true);
	browser.Click(1);
	CHECK(Listen(browser), true);
	CHECK(Source(browser, folder), "1_Anna/Geschichte.wav");
	CHECK(Player(browser).position() < theMinute, true);
	CHECK(NameInTheBar(browser), "Anna");
	return true;
}

// docs/features/ftr_0005.md#jumping-forward-and-back
bool
JumpingGoesTenSecondsForwardAndBack() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	CHECK(Listen(browser), true);
	CHECK(PlayAt(browser, theMinute), true);
	browser.Press("10 s »");
	CHECK(IsNear(Player(browser).position(), 70000), true);
	browser.Press("« 10 s");
	browser.Press("« 10 s");
	CHECK(IsNear(Player(browser).position(), 50000), true);
	CHECK(browser.Button("« 10 s")->toolTip().toStdString(), "10 seconds back");
	CHECK(browser.Button("10 s »")->toolTip().toStdString(), "10 seconds forward");
	return true;
}

// docs/user_interface.md#around-the-tabs: the jumps stay within the Recording.
bool
JumpingStaysWithinTheRecording() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	CHECK(Listen(browser), true);
	CHECK(PlayAt(browser, 5000), true);
	browser.Press("« 10 s");
	CHECK(Player(browser).position() < theTolerance, true);
	browser.Press("⏸");
	const qint64 length = Player(browser).duration();
	Player(browser).setPosition(length - 5000);
	browser.Press("10 s »");
	CHECK(Player(browser).position() <= length, true);
	CHECK(Player(browser).position() >= length - theTolerance, true);
	return true;
}

// docs/features/ftr_0005.md#faster-and-slower
bool
TheSpeedChangesInSteps() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	CHECK(Listen(browser), true);
	browser.Press("+");
	CHECK(Player(browser).playbackRate(), 1.25);
	CHECK(LabelsOfTheBar(browser).back(), "1.25×");
	browser.Press("−");
	CHECK(Player(browser).playbackRate(), 1.0);
	CHECK(LabelsOfTheBar(browser).back(), "1×");
	for (int step = 0; step < 3; ++step) {
		browser.Press("−");
	}
	CHECK(Player(browser).playbackRate(), 0.5);
	CHECK(IsEnabled(browser, "−"), false);
	for (int step = 0; step < 6; ++step) {
		browser.Press("+");
	}
	CHECK(Player(browser).playbackRate(), 2.0);
	CHECK(LabelsOfTheBar(browser).back(), "2×");
	CHECK(IsEnabled(browser, "+"), false);
	CHECK(browser.Button("−")->toolTip().toStdString(), "Slower");
	CHECK(browser.Button("+")->toolTip().toStdString(), "Faster");
	return true;
}

// docs/features/ftr_0005.md#with-the-media-keys: also with the focus on a card of the Family Tree.
bool
TheMediaKeysWorkWhereverTheFocusIs() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	CHECK(Listen(browser), true);
	auto* field = qobject_cast<QLineEdit*>(browser.Field("Remarks:"));
	field->setText(QStringLiteral("Brief"));
	field->setFocus();
	QTest::keyClick(field, Qt::Key_MediaTogglePlayPause);
	HandleEvents();
	CHECK(Player(browser).playbackState() == QMediaPlayer::PausedState, true);
	QTest::keyClick(field, Qt::Key_MediaTogglePlayPause);
	CHECK(WaitUntil([&browser] { return IsPlaying(browser); }), true);
	CHECK(field->text().toStdString(), "Brief");
	CHECK(PlayAt(browser, theMinute), true);
	browser.ShowTab("Family Tree");
	QWidget* tree = browser.Window().findChild<QGraphicsView*>();
	tree->setFocus();
	QTest::keyClick(tree, Qt::Key_MediaNext);
	CHECK(IsNear(Player(browser).position(), 70000), true);
	QTest::keyClick(tree, Qt::Key_MediaPrevious);
	QTest::keyClick(tree, Qt::Key_MediaPrevious);
	CHECK(IsNear(Player(browser).position(), 50000), true);
	QTest::keyClick(tree, Qt::Key_MediaPause);
	HandleEvents();
	CHECK(Player(browser).playbackState() == QMediaPlayer::PausedState, true);
	QTest::keyClick(tree, Qt::Key_MediaPlay);
	CHECK(WaitUntil([&browser] { return IsPlaying(browser); }), true);
	return true;
}

// docs/features/ftr_0005.md#at-the-end
bool
AtTheEndPlayStartsFromTheBeginning() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 1);
	CHECK(Listen(browser), true);
	CHECK(
		WaitUntil([&browser] { return Player(browser).mediaStatus() == QMediaPlayer::EndOfMedia; }),
		true);
	HandleEvents();
	CHECK(browser.Button("▶") != nullptr, true);
	browser.Press("▶");
	CHECK(WaitUntil([&browser] { return IsPlaying(browser); }), true);
	CHECK(Player(browser).position() < 900, true);
	return true;
}

// docs/user_interface.md#around-the-tabs: the slider jumps to where it is moved, and the time
// beside it shows where the Recording stands.
bool
TheSliderAndTheTimeFollowTheRecording() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	CHECK(Listen(browser), true);
	browser.Press("⏸");
	QSlider& slider = Slider(browser);
	slider.setSliderPosition(static_cast<int>(theMinute + 30000));
	HandleEvents();
	CHECK(IsNear(Player(browser).position(), theMinute + 30000), true);
	CHECK(LabelsOfTheBar(browser).front(), "1:30 / 2:50");
	CHECK(slider.isEnabled(), true);
	return true;
}

// docs/user_interface.md#around-the-tabs
bool
TheTimeHasHoursOnlyWhenNeeded() {
	CHECK(PlayerTime(0).toStdString(), "0:00");
	CHECK(PlayerTime(754000).toStdString(), "12:34");
	CHECK(PlayerTime(3723000).toStdString(), "1:02:03");
	return true;
}

// docs/features/ftr_0005.md#a-recording-that-cannot-be-played
bool
ARecordingThatCannotBePlayedSaysSo() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 4);
	browser.Press("▶ Listen");
	CHECK(
		WaitUntil([&browser] { return browser.Shows("The recording could not be played."); }),
		true);
	CHECK(Slider(browser).isVisible(), false);
	CHECK(NameInTheBar(browser), "Dora");
	browser.Click(3);
	CHECK(Listen(browser), true);
	CHECK(browser.Shows("The recording could not be played."), false);
	CHECK(Slider(browser).isVisible(), true);
	return true;
}

// docs/features/ftr_0005.md#another-data-folder, docs/requirements/req_0026.md
bool
AnotherDataFolderEmptiesThePlayer() {
	DiskFolder folder;
	AddFamily(folder);
	DiskFolder other("other");
	other.AddPerson(1, "1_Otto", R"("FirstNames": ["Otto"])").SetRelations({});
	Browser browser;
	Select(browser, folder, 3);
	CHECK(Listen(browser), true);
	browser.Open(other);
	CHECK(Player(browser).playbackState() == QMediaPlayer::StoppedState, true);
	CHECK(Player(browser).source().isEmpty(), true);
	CHECK(NameInTheBar(browser), "");
	CHECK(IsEnabled(browser, "▶"), false);
	CHECK(LabelsOfTheBar(browser).front(), "0:00 / 0:00");
	return true;
}

// docs/requirements/req_0057.md: Tab reaches every control of the bar, in the order shown.
bool
TabMovesThroughThePlayerInTheOrderShown() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	CHECK(Listen(browser), true);
	browser.Button("⏸")->setFocus(Qt::TabFocusReason);
	Strings reached;
	for (int step = 0; step < 5; ++step) {
		QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
		HandleEvents();
		const QWidget* focus = QApplication::focusWidget();
		const auto* button = qobject_cast<const QAbstractButton*>(focus);
		if (button != nullptr) {
			reached.push_back(button->text().toStdString());
		} else {
			reached.emplace_back(qobject_cast<const QSlider*>(focus) != nullptr ? "slider" : "-");
		}
	}
	CHECK(reached, (Strings{"« 10 s", "10 s »", "slider", "−", "+"}));
	QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
	HandleEvents();
	CHECK(NameInTheBar(browser), "Clara");
	CHECK(QApplication::focusWidget()->toolTip().toStdString(), "Switch to this person");
	return true;
}

// docs/requirements/req_0046.md: the speed with the decimal separator of German.
bool
TheSpeedHasADecimalCommaInGerman() {
	const GermanTranslations translations;
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	browser.questions.dataFolders.emplace_back(folder.Path());
	browser.Trigger("Datenordner öffnen …");
	browser.Press("Suchen");
	browser.Click(3);
	browser.Press("▶ Anhören");
	CHECK(WaitUntil([&browser] { return IsPlaying(browser); }), true);
	browser.Press("+");
	CHECK(LabelsOfTheBar(browser).back(), "1,25×");
	browser.Press("−");
	browser.Press("−");
	CHECK(LabelsOfTheBar(browser).back(), "0,75×");
	return true;
}

// docs/user_interface.md#around-the-tabs: a click anywhere on the slider jumps there.
bool
AClickOnTheSliderJumpsThere() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	CHECK(Listen(browser), true);
	browser.Press("⏸");
	QSlider& slider = Slider(browser);
	QTest::mouseClick(
		&slider,
		Qt::LeftButton,
		Qt::NoModifier,
		QPoint(slider.width() * 3 / 4, slider.height() / 2));
	HandleEvents();
	const qint64 length = Player(browser).duration();
	CHECK(Player(browser).position() > length * 2 / 3, true);
	CHECK(Player(browser).position() < length * 5 / 6, true);
	return true;
}

// docs/user_interface.md#around-the-tabs: "⏸" takes the place of "▶" without moving anything.
bool
PlayAndPauseAreEquallyLarge() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	Select(browser, folder, 3);
	const QSize stopped = browser.Button("▶")->size();
	CHECK(Listen(browser), true);
	HandleEvents();
	CHECK(browser.Button("⏸")->size() == stopped, true);
	return true;
}

} // namespace

bool
PlayerSuite() {
	auto result = SUITE("Player");
	result &= RUN(ListenPlaysTheRecordingInTheBar);
	result &= RUN(AnEmptyPlayerHasDisabledControls);
	result &= RUN(PausingAndContinuingKeepsThePosition);
	result &= RUN(WalkingOnKeepsTheRecordingPlaying);
	result &= RUN(TheNameInTheBarSelectsWhoseRecordingItIs);
	result &= RUN(AnotherRecordingPlaysFromItsBeginningInstead);
	result &= RUN(JumpingGoesTenSecondsForwardAndBack);
	result &= RUN(JumpingStaysWithinTheRecording);
	result &= RUN(TheSpeedChangesInSteps);
	result &= RUN(TheMediaKeysWorkWhereverTheFocusIs);
	result &= RUN(AtTheEndPlayStartsFromTheBeginning);
	result &= RUN(TheSliderAndTheTimeFollowTheRecording);
	result &= RUN(TheTimeHasHoursOnlyWhenNeeded);
	result &= RUN(ARecordingThatCannotBePlayedSaysSo);
	result &= RUN(AnotherDataFolderEmptiesThePlayer);
	result &= RUN(TabMovesThroughThePlayerInTheOrderShown);
	result &= RUN(TheSpeedHasADecimalCommaInGerman);
	result &= RUN(AClickOnTheSliderJumpsThere);
	result &= RUN(PlayAndPauseAreEquallyLarge);
	return result;
}
