#include "player_part.hpp"

#include "card_content.hpp"
#include "commands.hpp"
#include "mediator.hpp"
#include "qt_conversions.hpp"

#include <QAbstractSlider>
#include <QAudioOutput>
#include <QChar>
#include <QFont>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMediaPlayer>
#include <QPalette>
#include <QProxyStyle>
#include <QPushButton>
#include <QShortcut>
#include <QSize>
#include <QSizePolicy>
#include <QSlider>
#include <QString>
#include <QStyle>
#include <QStyleHintReturn>
#include <QStyleOption>
#include <QToolButton>
#include <QUrl>
#include <QWidget>
#include <Qt>
#include <QtTypes>
#include <algorithm>
#include <array>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <optional>
#include <string>

namespace {

constexpr qint64 theJump = 10000;
constexpr std::array<double, 6> theSpeeds{0.5, 0.75, 1, 1.25, 1.5, 2};
constexpr std::size_t theNormalSpeed = 2;

// The slider counts in milliseconds; a Recording longer than its range is not expected.
int
PrivSliderValue(qint64 aMilliseconds) {
	return static_cast<int>(std::min<qint64>(aMilliseconds, std::numeric_limits<int>::max()));
}

// Lets a click with the left button anywhere on the slider jump there, instead of a page.
class JumpingSlider : public QProxyStyle {
public:
	int styleHint(
		StyleHint aHint,
		const QStyleOption* aOption,
		const QWidget* aWidget,
		QStyleHintReturn* aReturn) const override {
		if (aHint == QStyle::SH_Slider_AbsoluteSetButtons) {
			return Qt::LeftButton;
		}
		return QProxyStyle::styleHint(aHint, aOption, aWidget, aReturn);
	}
};

} // namespace

QString
PlayerTime(qint64 aMilliseconds) {
	constexpr qint64 second = 1000;
	constexpr qint64 sixty = 60;
	const qint64 seconds = std::max<qint64>(aMilliseconds, 0) / second;
	const qint64 hours = seconds / (sixty * sixty);
	const qint64 minutes = (seconds / sixty) % sixty;
	// Two decimal digits, with a leading zero.
	const auto twoDigits = [](qint64 aNumber) {
		constexpr int width = 2;
		constexpr int base = 10;
		return QStringLiteral("%1").arg(aNumber, width, base, QChar('0'));
	};
	if (hours == 0) {
		return QStringLiteral("%1:%2").arg(QString::number(minutes), twoDigits(seconds % sixty));
	}
	return QStringLiteral("%1:%2:%3")
		.arg(QString::number(hours), twoDigits(minutes), twoDigits(seconds % sixty));
}

PlayerPart::PlayerPart(Mediator& aMediator, QWidget& aWindow)
	: myMediator(aMediator)
	, myPlayer(new QMediaPlayer(this))
	, myOutput(new QAudioOutput(this))
	, mySpeed(theNormalSpeed)
	, myPlay(new QToolButton)
	, myBack(new QToolButton)
	, myForward(new QToolButton)
	, myPosition(new QSlider(Qt::Horizontal))
	, myFailure(new QLabel(tr("The recording could not be played.")))
	, myTime(new QLabel)
	, mySlower(new QToolButton)
	, mySpeedText(new QLabel)
	, myFaster(new QToolButton)
	, myName(new QPushButton) {
	myPlayer->setAudioOutput(myOutput);
	myBack->setText(tr("« 10 s"));
	myBack->setToolTip(tr("10 seconds back"));
	myForward->setText(tr("10 s »"));
	myForward->setToolTip(tr("10 seconds forward"));
	mySlower->setText(QStringLiteral("−"));
	mySlower->setToolTip(tr("Slower"));
	myFaster->setText(QStringLiteral("+"));
	myFaster->setToolTip(tr("Faster"));
	myName->setToolTip(tr("Switch to this person"));
	// Looks like a link, in the color of the color scheme for links.
	myName->setFlat(true);
	myName->setCursor(Qt::PointingHandCursor);
	myName->setForegroundRole(QPalette::Link);
	QFont underlined = myName->font();
	underlined.setUnderline(true);
	myName->setFont(underlined);
	for (QToolButton* button : {myPlay, myBack, myForward, mySlower, myFaster}) {
		button->setFocusPolicy(Qt::StrongFocus);
		button->setAutoRaise(false);
	}
	// "⏸" and "▶" can come from different fonts; the button keeps the size of the larger one, so
	// that nothing moves when they change places.
	QSize playSize;
	for (const QString& sign : {QStringLiteral("⏸"), QStringLiteral("▶")}) {
		myPlay->setText(sign);
		playSize = playSize.expandedTo(myPlay->sizeHint());
	}
	myPlay->setFixedSize(playSize);
	// A control like the buttons, reached with Tab.
	myPosition->setFocusPolicy(Qt::StrongFocus);
	auto* jumping = new JumpingSlider;
	// Destroyed with the slider, which does not take it over.
	jumping->setParent(myPosition);
	myPosition->setStyle(jumping);
	myPosition->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	myFailure->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	myFailure->setForegroundRole(QPalette::PlaceholderText);

	auto* layout = new QHBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->addWidget(myPlay);
	layout->addWidget(myBack);
	layout->addWidget(myForward);
	layout->addWidget(myPosition, 1);
	layout->addWidget(myFailure, 1);
	layout->addWidget(myTime);
	layout->addWidget(mySlower);
	layout->addWidget(mySpeedText);
	layout->addWidget(myFaster);
	layout->addWidget(myName);

	connect(myPlay, &QToolButton::clicked, this, [this] { PrivToggle(); });
	connect(myBack, &QToolButton::clicked, this, [this] { PrivJump(-theJump); });
	connect(myForward, &QToolButton::clicked, this, [this] { PrivJump(theJump); });
	connect(mySlower, &QToolButton::clicked, this, [this] { PrivChangeSpeed(false); });
	connect(myFaster, &QToolButton::clicked, this, [this] { PrivChangeSpeed(true); });
	connect(myName, &QPushButton::clicked, this, [this] {
		if (!myPerson.has_value()) {
			return;
		}
		SelectCommand command(*myPerson);
		myMediator.Execute(command);
	});
	// Only what the user does with the slider, not where the Recording moves it.
	connect(myPosition, &QAbstractSlider::actionTriggered, this, [this] {
		myPlayer->setPosition(myPosition->sliderPosition());
	});
	connect(myPlayer, &QMediaPlayer::positionChanged, this, [this] { PrivShowTime(); });
	connect(myPlayer, &QMediaPlayer::durationChanged, this, [this] { PrivShowTime(); });
	connect(myPlayer, &QMediaPlayer::playbackStateChanged, this, [this] { PrivShowState(); });
	connect(myPlayer, &QMediaPlayer::errorOccurred, this, [this] { PrivFail(); });
	PrivAddShortcuts(aWindow);
	Empty();
}

PlayerPart::~PlayerPart() {
	// Before the audio output it plays into is gone.
	myPlayer->stop();
}

void
PlayerPart::Play(const CardContent& aCard, const std::string& aPath) {
	myPerson = aCard.person;
	myHasFailed = false;
	myName->setText(CardTexts::Name(aCard));
	myName->show();
	myPlayer->stop();
	myPlayer->setSource(QUrl::fromLocalFile(ToQtText(aPath)));
	myPlayer->setPosition(0);
	myPlayer->setPlaybackRate(theSpeeds.at(mySpeed));
	myPlayer->play();
	PrivShowState();
}

void
PlayerPart::Empty() {
	myPerson.reset();
	myHasFailed = false;
	myPlayer->stop();
	myPlayer->setSource(QUrl());
	myName->hide();
	myName->setText(QString());
	PrivShowState();
}

void
PlayerPart::PrivAddShortcuts(QWidget& aWindow) {
	const auto add = [this, &aWindow](Qt::Key aKey, auto aAction) {
		auto* shortcut = new QShortcut(QKeySequence(aKey), &aWindow);
		shortcut->setContext(Qt::WindowShortcut);
		connect(shortcut, &QShortcut::activated, this, aAction);
	};
	// Some keyboards send Play or Pause instead, from their one key for both.
	for (const Qt::Key key :
		 {Qt::Key_MediaTogglePlayPause, Qt::Key_MediaPlay, Qt::Key_MediaPause}) {
		add(key, [this] { PrivToggle(); });
	}
	add(Qt::Key_MediaPrevious, [this] { PrivJump(-theJump); });
	add(Qt::Key_MediaNext, [this] { PrivJump(theJump); });
}

void
PlayerPart::PrivToggle() {
	if (!myPerson.has_value() || myHasFailed) {
		return;
	}
	if (myPlayer->playbackState() == QMediaPlayer::PlayingState) {
		myPlayer->pause();
		return;
	}
	if (myPlayer->mediaStatus() == QMediaPlayer::EndOfMedia) {
		myPlayer->setPosition(0);
	}
	myPlayer->play();
}

void
PlayerPart::PrivJump(qint64 aDistance) {
	if (!myPerson.has_value() || myHasFailed) {
		return;
	}
	const qint64 length = myPlayer->duration();
	myPlayer->setPosition(std::clamp<qint64>(myPlayer->position() + aDistance, 0, length));
}

void
PlayerPart::PrivChangeSpeed(bool aIsFaster) {
	if (aIsFaster && mySpeed + 1 < theSpeeds.size()) {
		++mySpeed;
	} else if (!aIsFaster && mySpeed > 0) {
		--mySpeed;
	}
	myPlayer->setPlaybackRate(theSpeeds.at(mySpeed));
	PrivShowState();
}

void
PlayerPart::PrivShowState() {
	const bool isPlaying = myPlayer->playbackState() == QMediaPlayer::PlayingState;
	myPlay->setText(isPlaying ? QStringLiteral("⏸") : QStringLiteral("▶"));
	myPlay->setToolTip(isPlaying ? tr("Pause") : tr("Play"));
	const bool canPlay = myPerson.has_value() && !myHasFailed;
	for (QWidget* control : std::initializer_list<QWidget*>{
			 myPlay,
			 myBack,
			 myForward,
			 myPosition,
		 }) {
		control->setEnabled(canPlay);
	}
	mySlower->setEnabled(canPlay && mySpeed > 0);
	myFaster->setEnabled(canPlay && mySpeed + 1 < theSpeeds.size());
	myPosition->setVisible(!myHasFailed);
	myFailure->setVisible(myHasFailed);
	myTime->setVisible(!myHasFailed);
	PrivShowTime();
	PrivShowSpeed();
}

void
PlayerPart::PrivShowTime() {
	const qint64 length = myPerson.has_value() ? myPlayer->duration() : 0;
	const qint64 position = myPerson.has_value() ? myPlayer->position() : 0;
	myTime->setText(QStringLiteral("%1 / %2").arg(PlayerTime(position), PlayerTime(length)));
	myPosition->setRange(0, PrivSliderValue(length));
	if (!myPosition->isSliderDown()) {
		myPosition->setValue(PrivSliderValue(position));
	}
}

// Every step a text of its own, so that the translation chooses the decimal separator.
void
PlayerPart::PrivShowSpeed() {
	const std::array<QString, theSpeeds.size()> texts{
		tr("0.5×"),
		tr("0.75×"),
		tr("1×"),
		tr("1.25×"),
		tr("1.5×"),
		tr("2×"),
	};
	mySpeedText->setText(texts.at(mySpeed));
}

void
PlayerPart::PrivFail() {
	if (!myPerson.has_value()) {
		return;
	}
	myHasFailed = true;
	myPlayer->stop();
	PrivShowState();
}
