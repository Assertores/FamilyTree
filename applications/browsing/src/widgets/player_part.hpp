#pragma once

// The player of the Recordings (docs/user_interface.md#around-the-tabs,
// docs/decisions/adr_0048.md): a bar below all other parts that belongs to the Recording started
// last, not to the selected Person, so it is never handed the selected Person.

#include "card_content.hpp"
#include "person.hpp"

#include <QCoreApplication>
#include <QMediaPlayer>
#include <QString>
#include <QWidget>
#include <QtTypes>
#include <cstddef>
#include <optional>
#include <string>

class Mediator;
class QAudioOutput;
class QLabel;
class QPushButton;
class QSlider;
class QToolButton;

// A time of a Recording, e.g. "12:34", with the hours only from one hour on, e.g. "1:02:03".
QString PlayerTime(qint64 aMilliseconds);

class PlayerPart : public QWidget {
	Q_DECLARE_TR_FUNCTIONS(PlayerPart)

public:
	// The shortcuts of the media keys belong to aWindow, so that they work wherever its focus is.
	PlayerPart(Mediator& aMediator, QWidget& aWindow);
	~PlayerPart() override;
	PlayerPart(const PlayerPart&) = delete;
	PlayerPart& operator=(const PlayerPart&) = delete;
	PlayerPart(PlayerPart&&) = delete;
	PlayerPart& operator=(PlayerPart&&) = delete;

	// Plays the Recording at aPath from its beginning, in place of whatever the bar held, as the
	// Recording of the Person of aCard.
	void Play(const CardContent& aCard, const std::string& aPath);
	// For another Data Folder, whose Persons the Recording does not belong to.
	void Empty();

private:
	void PrivAddShortcuts(QWidget& aWindow);
	void PrivToggle();
	void PrivJump(qint64 aDistance);
	void PrivChangeSpeed(bool aIsFaster);
	void PrivShowState();
	void PrivShowTime();
	void PrivShowSpeed();
	void PrivFail();

	Mediator& myMediator;
	QMediaPlayer* myPlayer;
	QAudioOutput* myOutput;
	// Whose Recording it is; nothing while the bar is empty.
	std::optional<PersonId> myPerson;
	bool myHasFailed = false;
	// Of the steps of the speed.
	std::size_t mySpeed;
	QToolButton* myPlay;
	QToolButton* myBack;
	QToolButton* myForward;
	QSlider* myPosition;
	QLabel* myFailure;
	QLabel* myTime;
	QToolButton* mySlower;
	QLabel* mySpeedText;
	QToolButton* myFaster;
	QPushButton* myName;
};
