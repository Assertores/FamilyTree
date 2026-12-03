#pragma once

// The Browsing Application as its user operates it, for the end-to-end tests: the German window
// with simulated input, and the real message boxes and window Warnings. Only the folder dialog of
// the operating system, which is no part of the Browsing Application, answers by itself.

#include <dialog_questions.hpp>
#include <disk_folder.hpp>
#include <german_translations.hpp>
#include <mediator.hpp>
#include <person.hpp>

#include <QRect>
#include <QTimer>
#include <Qt>
#include <cstddef>
#include <deque>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

class PictureView;
class PlayerPart;
class QAbstractButton;
class QDialog;
class QGraphicsView;
class QPoint;
class QSlider;
class QWidget;

namespace end_to_end {

using Strings = std::vector<std::string>;

// A Data Folder of tests/data/, set by the build.
std::filesystem::path TestData(const std::string& aName);

// Whether aCondition came true within a few seconds, while the events are handled, e.g. for a
// Recording that plays in the background.
bool WaitUntil(const std::function<bool()>& aCondition);

// A Data Folder that a test writes itself, apart from the ones of the other tests of the Browsing
// Application.
class DataFolder : public DiskFolder {
public:
	explicit DataFolder(const std::string& aName = "data")
		: DiskFolder("end_to_end_" + aName) {}
};

// The folder dialog of the operating system, with the answer of the user.
class FolderDialog : public DialogQuestions {
public:
	std::optional<std::filesystem::path> ChooseDataFolder() override;

	// What the user chooses in the next dialog; nothing cancels it.
	std::optional<std::filesystem::path> answer;
};

// A card of the Family Tree.
struct TreeCard {
	PersonId person = 0;
	// As it is drawn, e.g. with "♪" for a Person with a Recording.
	std::string firstLine;
	// Where it is in the window.
	QRect place;
	bool isHighlighted = false;
};

// Texts are the ones the window shows, without the & that marks the letter of a shortcut.
class BrowsingApplication {
public:
	BrowsingApplication();
	BrowsingApplication(const BrowsingApplication&) = delete;
	BrowsingApplication& operator=(const BrowsingApplication&) = delete;
	BrowsingApplication(BrowsingApplication&&) = delete;
	BrowsingApplication& operator=(BrowsingApplication&&) = delete;
	~BrowsingApplication() = default;

	// The answer of the user to the next message box, by the text of its button; a message box
	// without an answer is closed.
	void Answer(const std::string& aButton);
	// The texts of the message boxes shown so far.
	[[nodiscard]] const Strings& Messages() const { return myMessages; }

	// Chooses a Data Folder, through the shortcut of the menu "Datei".
	void Open(const std::filesystem::path& aDataFolder);
	void ChooseInMenu(const std::string& aMenu, const std::string& aEntry);
	// Closes the main window, and returns whether the program ends.
	bool EndsWhenClosed();
	[[nodiscard]] bool IsDataFolderOpen() const;
	// Whether the window shows this text.
	[[nodiscard]] bool Shows(const std::string& aText) const;
	// Clicks the button with this text or, if it shows none, this name.
	void ClickButton(const std::string& aText);
	// Whether the window shows a button with this text or name.
	[[nodiscard]] bool ShowsButton(const std::string& aText) const;
	// Whether the button with this text or name can be clicked.
	[[nodiscard]] bool IsEnabled(const std::string& aText) const;
	// Presses a key wherever the focus is, e.g. one of the media keys.
	void Press(Qt::Key aKey);
	void OpenTab(const std::string& aName);
	[[nodiscard]] std::string OpenedTab() const;

	// Moves the focus into the search field with this label, types and, for Enter, presses Enter,
	// which makes a tag of the text.
	void Type(const std::string& aLabel, const std::string& aText);
	void Enter(const std::string& aLabel, const std::string& aText);
	// Moves the slider "Übereinstimmung" to its first step.
	void MoveSliderToOne();
	// Clicks "Suchen", and returns the names on the cards of the Persons found.
	Strings Search();
	// The texts and tags in all search fields.
	[[nodiscard]] Strings Entered() const;

	// The cards shown, line by line from left to right: their names, and all of their lines.
	[[nodiscard]] Strings Names() const;
	[[nodiscard]] Strings Cards() const;
	// Clicks the card with this name.
	void ClickCard(const std::string& aName);
	// The name beside "Zurück" and "Vorwärts"; empty while nobody is selected.
	[[nodiscard]] std::string Selected() const;
	// What the Details show beside this label; nothing if they do not show the label.
	[[nodiscard]] std::optional<std::string> Detail(const std::string& aLabel) const;
	// Whether the Details show anything at all.
	[[nodiscard]] bool ShowsDetails() const;

	// Where the cards with this name are in the window, line by line from left to right.
	[[nodiscard]] std::vector<QRect> Places(const std::string& aName) const;
	// How many lines arrive at the left or right edge of a card that faces another card beside it.
	[[nodiscard]] int LineCount(const QRect& aCard, const QRect& aOther) const;
	// Whether one line leads, without a gap, from a card to one on the same height, with an arrow
	// to the second one.
	[[nodiscard]] bool HasLine(const QRect& aFrom, const QRect& aTo) const;
	// The texts between two cards beside each other.
	[[nodiscard]] Strings TextsBetween(const QRect& aOne, const QRect& aOther) const;

	// The text in the field with this label.
	[[nodiscard]] std::string FieldText(const std::string& aLabel) const;
	// Moves the focus into the field with this label, selects what it holds, types over it and
	// presses Enter.
	void Replace(const std::string& aLabel, const std::string& aText);

	// The cards of the Family Tree once it is shown, line by line from left to right. Its cards are
	// drawn into a graphics scene, which a screen reader does not see, so they are known by their
	// Person instead of their name.
	[[nodiscard]] std::vector<TreeCard> TreeCards() const;
	// Where the viewport of the Family Tree is in the window.
	[[nodiscard]] QRect Viewport() const;
	// Clicks the card of the Family Tree with this Person.
	void ClickTreeCard(PersonId aPerson);
	// Drags with the left mouse button from the middle of this card, by aDistance.
	void DragTreeCard(PersonId aPerson, const QPoint& aDistance);
	// Turns the mouse wheel over the middle of the viewport of the Family Tree; positive steps zoom
	// in.
	void TurnWheel(int aSteps);
	// Whether a line crosses the whole height of this part of the viewport beside the cards.
	[[nodiscard]] bool HasLineAcross(const QRect& aBand) const;

	// Which Picture is shown below the Details, by its number and the file name of its tooltip,
	// e.g. "2 / 3 Garten.png"; "-" if no Picture is shown.
	[[nodiscard]] std::string ShownPicture() const;
	// Whether the Picture shown is drawn, and not a text in its place. A Picture is drawn, which a
	// screen reader does not see, so it is known by what was drawn.
	[[nodiscard]] bool DrawsPicture() const;

	// The player below all other parts. The name of whose Recording it holds; empty if it shows
	// none.
	[[nodiscard]] std::string PlayerName() const;
	void ClickPlayerName();
	// The time played and the whole length, e.g. "1:00 / 2:50".
	[[nodiscard]] std::string PlayerTime() const;
	// Where the slider stands, in milliseconds, which is more exact than the time.
	[[nodiscard]] int PlayerPosition() const;
	[[nodiscard]] bool IsPlayerSliderEnabled() const;
	// Clicks the slider at this part of its width, between 0 and 1.
	void ClickPlayerSlider(double aPart);

	// Clicks a path in the window Warnings, with / between folders, and returns the Trace it shows
	// then.
	std::string TraceOf(const std::string& aPath);
	[[nodiscard]] bool IsWarningsWindowOpen() const;

private:
	[[nodiscard]] QWidget* PrivWindow() const;
	// A null pointer while it is closed.
	[[nodiscard]] QDialog* PrivWarningsWindow() const;
	[[nodiscard]] QWidget* PrivField(const std::string& aLabel) const;
	// A null pointer if there is none.
	[[nodiscard]] QAbstractButton* PrivButton(const std::string& aText) const;
	[[nodiscard]] std::vector<QAbstractButton*> PrivCards() const;
	[[nodiscard]] QGraphicsView* PrivFamilyTree() const;
	[[nodiscard]] PlayerPart& PrivPlayer() const;
	[[nodiscard]] QSlider& PrivPlayerSlider() const;
	// A null pointer while no Picture is shown.
	[[nodiscard]] const PictureView* PrivPictureView() const;
	// Where the middle of the card of this Person is in the window.
	[[nodiscard]] QPoint PrivMiddleOf(PersonId aPerson) const;
	// Types into, or presses a key in, the widget that has the focus.
	void PrivTypeText(const std::string& aText);
	void PrivPress(Qt::Key aKey, Qt::KeyboardModifiers aModifiers = Qt::NoModifier);
	// Clicks on a place of the window, as a mouse does.
	void PrivClick(const QWidget& aWidget, const QPoint& aPlace);
	void PrivClick(const QWidget& aWidget);
	// Answers the message box that is shown, if there is one.
	void PrivAnswerMessageBox();
	void PrivActivate();

	GermanTranslations myTranslations;
	FolderDialog myDialog;
	std::deque<std::string> myAnswers;
	Strings myMessages;
	QTimer myAnswering;
	Mediator myMediator;
};

} // namespace end_to_end
