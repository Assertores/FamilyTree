#include "browsing_application.hpp"

#include <card_content.hpp>
#include <person.hpp>
#include <qtestkeyboard.h>
#include <qtestmouse.h>
#include <qtestsupport_core.h>
#include <qtestsupport_widgets.h>
#include <widgets/family_tree_card.hpp>
#include <widgets/picture_view.hpp>
#include <widgets/player_part.hpp>

#include <QAbstractButton>
#include <QAbstractSpinBox>
#include <QAction>
#include <QApplication>
#include <QChar>
#include <QColor>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QEvent>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGroupBox>
#include <QImage>
#include <QLabel>
#include <QLatin1Char>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMainWindow>
#include <QMenu>
#include <QMessageBox>
#include <QObject>
#include <QPlainTextEdit>
#include <QPoint>
#include <QPointF>
#include <QPushButton>
#include <QRect>
#include <QRectF>
#include <QRegularExpression>
#include <QRgb>
#include <QSlider>
#include <QString>
#include <QTabBar>
#include <QThreadPool>
#include <QTimer>
#include <QToolButton>
#include <QWheelEvent>
#include <QWidget>
#include <QWindow>
#include <Qt>
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace end_to_end {

namespace {

std::string
PrivShown(QString aText) {
	return aText.remove(QLatin1Char('&')).toStdString();
}

QRect
PrivPlace(const QWidget& aWidget) {
	return {aWidget.mapTo(aWidget.window(), QPoint()), aWidget.size()};
}

// In the order of reading: line by line, from left to right.
template <class TWidget>
void
PrivSortAsShown(std::vector<TWidget*>& aWidgets) {
	std::sort(aWidgets.begin(), aWidgets.end(), [](const TWidget* aLeft, const TWidget* aRight) {
		const QPoint left = PrivPlace(*aLeft).topLeft();
		const QPoint right = PrivPlace(*aRight).topLeft();
		return left.y() != right.y() ? left.y() < right.y() : left.x() < right.x();
	});
}

// A card is drawn, so that its lines can only be read as a screen reader does.
std::string
PrivLines(const QAbstractButton& aCard) {
	return aCard.accessibleName().toStdString();
}

std::string
PrivName(const QAbstractButton& aCard) {
	const std::string lines = PrivLines(aCard);
	return lines.substr(0, lines.find('\n'));
}

// Handles what is waiting, also the deletion of what is no longer shown.
void
PrivHandleEvents() {
	QCoreApplication::processEvents();
	QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
	QCoreApplication::processEvents();
}

// Until the Family Tree asked for last is computed in the background and shown.
void
PrivWaitForFamilyTree() {
	QThreadPool::globalInstance()->waitForDone();
	PrivHandleEvents();
}

// A pixel for each place of the window, whatever the scale of the screen is.
QImage
PrivPicture(QWidget& aWindow) {
	QImage picture(aWindow.size(), QImage::Format_RGB32);
	aWindow.render(&picture);
	return picture;
}

// A piece of a column of a picture, from the first to the last row of a line it crosses.
struct Crossing {
	int first = 0;
	int last = 0;

	[[nodiscard]] int Thickness() const { return last - first + 1; }
	[[nodiscard]] bool Touches(const Crossing& aOther) const {
		return first <= aOther.last + 1 && aOther.first <= last + 1;
	}
};

// Whether a pixel is part of a line drawn on the background.
bool
PrivDiffers(const QColor& aColor, const QColor& aBackground) {
	// Less than any color of a line, and more than none.
	constexpr int leastDifference = 60;
	const int difference = std::abs(aColor.red() - aBackground.red())
						   + std::abs(aColor.green() - aBackground.green())
						   + std::abs(aColor.blue() - aBackground.blue());
	return difference >= leastDifference;
}

// The color of most pixels of a row within a part of a picture, i.e. its background.
QColor
PrivMostFrequentColor(const QImage& aPicture, const QRect& aPart, int aRow) {
	std::map<QRgb, int> counts;
	for (int column = aPart.left(); column <= aPart.right(); ++column) {
		++counts[aPicture.pixel(column, aRow)];
	}
	const auto most = std::max_element(
		counts.begin(),
		counts.end(),
		[](const std::pair<const QRgb, int>& aOne, const std::pair<const QRgb, int>& aOther) {
			return aOne.second < aOther.second;
		});
	return {most->first};
}

// Where lines cross a column, between two rows of which the second is empty.
std::vector<Crossing>
PrivCrossings(const QImage& aPicture, int aColumn, int aTop, int aBottom) {
	const QColor background = aPicture.pixelColor(aColumn, aBottom);
	std::vector<Crossing> crossings;
	for (int row = aTop; row <= aBottom; ++row) {
		if (!PrivDiffers(aPicture.pixelColor(aColumn, row), background)) {
			continue;
		}
		if (crossings.empty() || crossings.back().last + 1 < row) {
			crossings.push_back({row, row});
		} else {
			crossings.back().last = row;
		}
	}
	return crossings;
}

// Which way the arrow of a line points that was followed from left to right: its head is thickest
// at its base.
bool
PrivPointsRight(const std::vector<Crossing>& aLine) {
	// A line that is not followed along the middle of a pixel is two pixels thick.
	constexpr int thickest = 2;
	std::optional<std::size_t> start;
	std::size_t end = 0;
	std::size_t base = 0;
	for (std::size_t i = 0; i < aLine.size(); ++i) {
		if (aLine.at(i).Thickness() <= thickest) {
			continue;
		}
		if (!start.has_value()) {
			start = i;
			base = i;
		}
		end = i;
		if (aLine.at(i).Thickness() > aLine.at(base).Thickness()) {
			base = i;
		}
	}
	if (!start.has_value()) {
		throw std::runtime_error("a line without an arrow");
	}
	return base - *start < end - base;
}

} // namespace

std::filesystem::path
TestData(const std::string& aName) {
	return std::filesystem::u8path(FT_TEST_DATA) / std::filesystem::u8path(aName);
}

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

std::optional<std::filesystem::path>
FolderDialog::ChooseDataFolder() {
	const auto chosen = answer;
	answer.reset();
	return chosen;
}

BrowsingApplication::BrowsingApplication()
	: myMediator(myDialog) {
	QObject::connect(&myAnswering, &QTimer::timeout, [this] { PrivAnswerMessageBox(); });
	myAnswering.start(1);
	PrivActivate();
}

void
BrowsingApplication::Answer(const std::string& aButton) {
	myAnswers.push_back(aButton);
}

void
BrowsingApplication::Open(const std::filesystem::path& aDataFolder) {
	myDialog.answer = aDataFolder;
	PrivActivate();
	QTest::keyClick(PrivWindow(), Qt::Key_O, Qt::ControlModifier);
	PrivHandleEvents();
}

void
BrowsingApplication::ChooseInMenu(const std::string& aMenu, const std::string& aEntry) {
	PrivActivate();
	for (const QMenu* menu : PrivWindow()->findChildren<QMenu*>()) {
		if (PrivShown(menu->title()) != aMenu) {
			continue;
		}
		for (QAction* action : menu->actions()) {
			if (PrivShown(action->text()) == aEntry) {
				action->trigger();
				PrivHandleEvents();
				return;
			}
		}
	}
	throw std::runtime_error("no such entry of a menu");
}

bool
BrowsingApplication::EndsWhenClosed() {
	constexpr int stillRunning = 1;
	constexpr int longEnough = 2000;
	QTimer closing;
	closing.setSingleShot(true);
	QObject::connect(&closing, &QTimer::timeout, [this] { PrivWindow()->close(); });
	closing.start(0);
	QTimer ending;
	ending.setSingleShot(true);
	QObject::connect(&ending, &QTimer::timeout, [] { QApplication::exit(stillRunning); });
	ending.start(longEnough);
	const int result = QApplication::exec();
	PrivHandleEvents();
	return result != stillRunning;
}

bool
BrowsingApplication::IsWarningsWindowOpen() const {
	return PrivWarningsWindow() != nullptr;
}

bool
BrowsingApplication::IsDataFolderOpen() const {
	// The button of the start is gone then.
	return PrivButton("Datenordner öffnen …") == nullptr;
}

bool
BrowsingApplication::Shows(const std::string& aText) const {
	const auto labels = PrivWindow()->findChildren<QLabel*>();
	return std::any_of(labels.begin(), labels.end(), [&aText](const QLabel* aLabel) {
		return aLabel->isVisible() && PrivShown(aLabel->text()) == aText;
	});
}

void
BrowsingApplication::ClickButton(const std::string& aText) {
	const QAbstractButton* button = PrivButton(aText);
	if (button == nullptr) {
		throw std::runtime_error("no such button");
	}
	PrivClick(*button);
}

bool
BrowsingApplication::ShowsButton(const std::string& aText) const {
	return PrivButton(aText) != nullptr;
}

bool
BrowsingApplication::IsEnabled(const std::string& aText) const {
	const QAbstractButton* button = PrivButton(aText);
	if (button == nullptr) {
		throw std::runtime_error("no such button");
	}
	return button->isEnabled();
}

void
BrowsingApplication::Press(Qt::Key aKey) {
	PrivActivate();
	PrivPress(aKey);
}

void
BrowsingApplication::OpenTab(const std::string& aName) {
	const auto* tabs = PrivWindow()->findChild<QTabBar*>();
	for (int index = 0; index < tabs->count(); ++index) {
		if (PrivShown(tabs->tabText(index)) == aName) {
			PrivClick(*tabs, tabs->tabRect(index).center());
			return;
		}
	}
	throw std::runtime_error("no such tab");
}

std::string
BrowsingApplication::OpenedTab() const {
	const auto* tabs = PrivWindow()->findChild<QTabBar*>();
	return PrivShown(tabs->tabText(tabs->currentIndex()));
}

void
BrowsingApplication::Type(const std::string& aLabel, const std::string& aText) {
	PrivActivate();
	PrivField(aLabel)->setFocus();
	PrivTypeText(aText);
}

void
BrowsingApplication::Enter(const std::string& aLabel, const std::string& aText) {
	Type(aLabel, aText);
	PrivPress(Qt::Key_Return);
}

void
BrowsingApplication::MoveSliderToOne() {
	PrivActivate();
	PrivField("Übereinstimmung:")->setFocus();
	PrivPress(Qt::Key_Home);
}

Strings
BrowsingApplication::Search() {
	ClickButton("Suchen");
	return Names();
}

Strings
BrowsingApplication::Entered() const {
	Strings texts;
	for (const QLabel* label : PrivWindow()->findChildren<QLabel*>()) {
		const auto* field = qobject_cast<const QLineEdit*>(label->buddy());
		if (field == nullptr) {
			continue;
		}
		if (!field->text().isEmpty()) {
			texts.push_back(field->text().toStdString());
		}
		// The tags stand beside their field, each with its ×, and without a buddy.
		for (const QLabel* tag : field->parentWidget()->findChildren<QLabel*>()) {
			if (tag->buddy() == nullptr && tag->parentWidget()->findChild<QToolButton*>() != nullptr
				&& tag->parentWidget()->parentWidget() == field->parentWidget()) {
				texts.push_back(tag->text().toStdString());
			}
		}
	}
	return texts;
}

Strings
BrowsingApplication::Names() const {
	Strings names;
	for (const QAbstractButton* card : PrivCards()) {
		names.push_back(PrivName(*card));
	}
	return names;
}

Strings
BrowsingApplication::Cards() const {
	Strings texts;
	for (const QAbstractButton* card : PrivCards()) {
		texts.push_back(PrivLines(*card));
	}
	return texts;
}

void
BrowsingApplication::ClickCard(const std::string& aName) {
	for (const QAbstractButton* card : PrivCards()) {
		if (PrivName(*card) == aName) {
			PrivClick(*card);
			return;
		}
	}
	throw std::runtime_error("no such card");
}

std::string
BrowsingApplication::Selected() const {
	const QAbstractButton* back = PrivButton("Zurück");
	if (back == nullptr) {
		throw std::runtime_error("no name beside the button");
	}
	return back->parentWidget()->findChild<QLabel*>()->text().toStdString();
}

std::optional<std::string>
BrowsingApplication::Detail(const std::string& aLabel) const {
	const auto labels = PrivWindow()->findChild<QGroupBox*>()->findChildren<QLabel*>();
	const auto found = std::find_if(labels.begin(), labels.end(), [&aLabel](const QLabel* aOne) {
		return aOne->isVisible() && PrivShown(aOne->text()) == aLabel;
	});
	if (found == labels.end()) {
		return std::nullopt;
	}
	// The one that starts beside it, on the same height.
	const QRect place = PrivPlace(**found);
	for (const QLabel* label : labels) {
		const QRect other = PrivPlace(*label);
		if (label->isVisible() && other.top() == place.top() && other.left() > place.right()) {
			return label->text().toStdString();
		}
	}
	return std::nullopt;
}

bool
BrowsingApplication::ShowsDetails() const {
	const auto labels = PrivWindow()->findChild<QGroupBox*>()->findChildren<QLabel*>();
	return std::any_of(labels.begin(), labels.end(), [](const QLabel* aLabel) {
		return aLabel->isVisible() && !aLabel->text().isEmpty();
	});
}

std::vector<QRect>
BrowsingApplication::Places(const std::string& aName) const {
	std::vector<QRect> places;
	for (const QAbstractButton* card : PrivCards()) {
		if (PrivName(*card) == aName) {
			places.push_back(PrivPlace(*card));
		}
	}
	return places;
}

int
BrowsingApplication::LineCount(const QRect& aCard, const QRect& aOther) const {
	// Near the card, where no text and no arrow is.
	constexpr int distance = 3;
	const int column =
		aOther.left() < aCard.left() ? aCard.left() - distance : aCard.right() + distance;
	const QImage picture = PrivPicture(*PrivWindow());
	return static_cast<int>(PrivCrossings(picture, column, aCard.top(), aCard.bottom()).size());
}

bool
BrowsingApplication::HasLine(const QRect& aFrom, const QRect& aTo) const {
	const bool leadsRight = aFrom.left() < aTo.left();
	const QRect& left = leadsRight ? aFrom : aTo;
	const QRect& right = leadsRight ? aTo : aFrom;
	const QImage picture = PrivPicture(*PrivWindow());
	std::vector<Crossing> line;
	for (int column = left.right() + 1; column < right.left(); ++column) {
		// Above the line stands its text, too.
		const auto crossings = PrivCrossings(picture, column, left.top(), left.bottom());
		const auto next =
			std::find_if(crossings.begin(), crossings.end(), [&line](const Crossing& aCrossing) {
				return line.empty() || aCrossing.Touches(line.back());
			});
		if (next == crossings.end()) {
			return false;
		}
		line.push_back(*next);
	}
	return !line.empty() && PrivPointsRight(line) == leadsRight;
}

Strings
BrowsingApplication::TextsBetween(const QRect& aOne, const QRect& aOther) const {
	const QRect& left = aOne.left() < aOther.left() ? aOne : aOther;
	const QRect& right = aOne.left() < aOther.left() ? aOther : aOne;
	const QRect both = left.united(right);
	Strings texts;
	for (const QLabel* label : PrivWindow()->findChildren<QLabel*>()) {
		const QRect place = PrivPlace(*label);
		if (label->isVisible() && !label->text().isEmpty() && place.left() > left.right()
			&& place.right() < right.left() && place.intersects(both)) {
			texts.push_back(label->text().toStdString());
		}
	}
	return texts;
}

std::string
BrowsingApplication::FieldText(const std::string& aLabel) const {
	const QWidget* field = PrivField(aLabel);
	const auto* number = qobject_cast<const QAbstractSpinBox*>(field);
	if (number != nullptr) {
		return number->text().toStdString();
	}
	const auto* text = qobject_cast<const QLineEdit*>(field);
	if (text != nullptr) {
		return text->text().toStdString();
	}
	throw std::runtime_error("a field without a text");
}

void
BrowsingApplication::Replace(const std::string& aLabel, const std::string& aText) {
	PrivActivate();
	PrivField(aLabel)->setFocus();
	PrivPress(Qt::Key_A, Qt::ControlModifier);
	PrivTypeText(aText);
	PrivPress(Qt::Key_Return);
}

std::vector<TreeCard>
BrowsingApplication::TreeCards() const {
	PrivWaitForFamilyTree();
	const QGraphicsView* view = PrivFamilyTree();
	const QPoint viewport = PrivPlace(*view->viewport()).topLeft();
	std::vector<TreeCard> cards;
	for (const QGraphicsItem* item : view->scene()->items()) {
		const auto* card = dynamic_cast<const FamilyTreeCard*>(item);
		if (card == nullptr) {
			continue;
		}
		// As a rectangle, which a polygon would make a pixel larger.
		const QRect place = view->viewportTransform().mapRect(card->sceneBoundingRect()).toRect();
		cards.push_back({
			card->ShownPerson(),
			CardTexts::FirstLine(card->Content()).toStdString(),
			place.translated(viewport),
			card->IsHighlighted(),
		});
	}
	std::sort(cards.begin(), cards.end(), [](const TreeCard& aLeft, const TreeCard& aRight) {
		const QPoint left = aLeft.place.topLeft();
		const QPoint right = aRight.place.topLeft();
		return left.y() != right.y() ? left.y() < right.y() : left.x() < right.x();
	});
	return cards;
}

QRect
BrowsingApplication::Viewport() const {
	return PrivPlace(*PrivFamilyTree()->viewport());
}

void
BrowsingApplication::ClickTreeCard(PersonId aPerson) {
	PrivClick(*PrivWindow(), PrivMiddleOf(aPerson));
}

void
BrowsingApplication::DragTreeCard(PersonId aPerson, const QPoint& aDistance) {
	const QPoint start = PrivMiddleOf(aPerson);
	PrivActivate();
	QWindow* window = PrivWindow()->windowHandle();
	QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, start);
	// In small steps, as a hand moves a mouse.
	constexpr int steps = 10;
	for (int step = 1; step <= steps; ++step) {
		QTest::mouseMove(window, start + aDistance * step / steps);
	}
	QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, start + aDistance);
	PrivHandleEvents();
}

void
BrowsingApplication::TurnWheel(int aSteps) {
	PrivActivate();
	// QTest has no wheel, so the event goes to the viewport, where the window would send it.
	QWidget* viewport = PrivFamilyTree()->viewport();
	const QPointF middle = QRectF(viewport->rect()).center();
	// One notch of a mouse wheel.
	constexpr int notch = 120;
	for (int step = 0; step < std::abs(aSteps); ++step) {
		QWheelEvent event(
			middle,
			viewport->mapToGlobal(middle),
			QPoint(),
			QPoint(0, aSteps > 0 ? notch : -notch),
			Qt::NoButton,
			Qt::NoModifier,
			Qt::NoScrollPhase,
			false);
		QApplication::sendEvent(viewport, &event);
	}
	PrivHandleEvents();
}

bool
BrowsingApplication::HasLineAcross(const QRect& aBand) const {
	const std::vector<TreeCard> cards = TreeCards();
	const QRect viewport = Viewport();
	const QImage picture = PrivPicture(*PrivWindow());
	const QColor background = PrivMostFrequentColor(picture, viewport, aBand.center().y());
	for (int column = viewport.left(); column <= viewport.right(); ++column) {
		const bool isBesideTheCards =
			std::none_of(cards.begin(), cards.end(), [column, &aBand](const TreeCard& aCard) {
				return aCard.place.intersects(aBand) && aCard.place.left() <= column
					   && column <= aCard.place.right();
			});
		if (!isBesideTheCards) {
			continue;
		}
		bool isCrossed = true;
		for (int row = aBand.top(); row <= aBand.bottom() && isCrossed; ++row) {
			isCrossed = PrivDiffers(picture.pixelColor(column, row), background);
		}
		if (isCrossed) {
			return true;
		}
	}
	return false;
}

std::string
BrowsingApplication::ShownPicture() const {
	if (PrivPictureView() == nullptr) {
		return "-";
	}
	const QRegularExpression number(QStringLiteral("^\\d+ / \\d+$"));
	for (const QLabel* label : PrivWindow()->findChildren<QLabel*>()) {
		if (label->isVisible() && number.match(label->text()).hasMatch()) {
			return (label->text() + QStringLiteral(" ") + label->toolTip()).toStdString();
		}
	}
	throw std::runtime_error("a Picture without its number");
}

bool
BrowsingApplication::DrawsPicture() const {
	const PictureView* picture = PrivPictureView();
	return picture != nullptr && !picture->Image().isNull();
}

std::string
BrowsingApplication::PlayerName() const {
	for (const QAbstractButton* button : PrivPlayer().findChildren<QAbstractButton*>()) {
		if (button->isVisible()
			&& button->toolTip() == QStringLiteral("Zu dieser Person wechseln")) {
			return button->text().toStdString();
		}
	}
	return "";
}

void
BrowsingApplication::ClickPlayerName() {
	for (const QAbstractButton* button : PrivPlayer().findChildren<QAbstractButton*>()) {
		if (button->isVisible()
			&& button->toolTip() == QStringLiteral("Zu dieser Person wechseln")) {
			PrivClick(*button);
			return;
		}
	}
	throw std::runtime_error("the player names nobody");
}

std::string
BrowsingApplication::PlayerTime() const {
	const QRegularExpression time(QStringLiteral("^[\\d:]+ / [\\d:]+$"));
	for (const QLabel* label : PrivPlayer().findChildren<QLabel*>()) {
		if (label->isVisible() && time.match(label->text()).hasMatch()) {
			return label->text().toStdString();
		}
	}
	return "";
}

int
BrowsingApplication::PlayerPosition() const {
	return PrivPlayerSlider().value();
}

bool
BrowsingApplication::IsPlayerSliderEnabled() const {
	return PrivPlayerSlider().isEnabled();
}

void
BrowsingApplication::ClickPlayerSlider(double aPart) {
	const QSlider& slider = PrivPlayerSlider();
	PrivClick(slider, QPoint(static_cast<int>(slider.width() * aPart), slider.height() / 2));
}

std::string
BrowsingApplication::TraceOf(const std::string& aPath) {
	const QDialog* window = PrivWarningsWindow();
	if (window == nullptr) {
		throw std::runtime_error("the window Warnings is not open");
	}
	const auto* list = window->findChild<QListWidget*>();
	for (int row = 0; row < list->count(); ++row) {
		const QListWidgetItem* item = list->item(row);
		if (QDir::fromNativeSeparators(item->text()).toStdString() == aPath) {
			QTest::mouseClick(
				list->viewport(),
				Qt::LeftButton,
				Qt::NoModifier,
				list->visualItemRect(item).center());
			PrivHandleEvents();
			return window->findChild<QPlainTextEdit*>()->toPlainText().toStdString();
		}
	}
	throw std::runtime_error("no such path");
}

QWidget*
BrowsingApplication::PrivWindow() const {
	for (QWidget* widget : QApplication::topLevelWidgets()) {
		if (qobject_cast<QMainWindow*>(widget) != nullptr) {
			return widget;
		}
	}
	throw std::runtime_error("no main window");
}

QDialog*
BrowsingApplication::PrivWarningsWindow() const {
	for (QWidget* widget : QApplication::topLevelWidgets()) {
		if (widget->isVisible() && widget->windowTitle() == QStringLiteral("Warnungen")) {
			return qobject_cast<QDialog*>(widget);
		}
	}
	return nullptr;
}

QWidget*
BrowsingApplication::PrivField(const std::string& aLabel) const {
	for (const QLabel* label : PrivWindow()->findChildren<QLabel*>()) {
		if (PrivShown(label->text()) == aLabel && label->buddy() != nullptr) {
			return label->buddy();
		}
	}
	throw std::runtime_error("no field with this label");
}

QAbstractButton*
BrowsingApplication::PrivButton(const std::string& aText) const {
	for (QAbstractButton* button : PrivWindow()->findChildren<QAbstractButton*>()) {
		const bool isNamed =
			PrivShown(button->text()) == aText
			|| (button->text().isEmpty() && button->accessibleName().toStdString() == aText);
		if (isNamed && button->isVisible()) {
			return button;
		}
	}
	return nullptr;
}

QGraphicsView*
BrowsingApplication::PrivFamilyTree() const {
	auto* view = PrivWindow()->findChild<QGraphicsView*>();
	if (view == nullptr) {
		throw std::runtime_error("no Family Tree");
	}
	return view;
}

PlayerPart&
BrowsingApplication::PrivPlayer() const {
	for (QWidget* widget : PrivWindow()->findChildren<QWidget*>()) {
		auto* player = dynamic_cast<PlayerPart*>(widget);
		if (player != nullptr) {
			return *player;
		}
	}
	throw std::runtime_error("no player");
}

QSlider&
BrowsingApplication::PrivPlayerSlider() const {
	auto* slider = PrivPlayer().findChild<QSlider*>();
	if (slider == nullptr) {
		throw std::runtime_error("a player without its slider");
	}
	return *slider;
}

const PictureView*
BrowsingApplication::PrivPictureView() const {
	for (const QWidget* widget : PrivWindow()->findChildren<QWidget*>()) {
		const auto* picture = dynamic_cast<const PictureView*>(widget);
		if (picture != nullptr && picture->isVisible()) {
			return picture;
		}
	}
	return nullptr;
}

QPoint
BrowsingApplication::PrivMiddleOf(PersonId aPerson) const {
	for (const TreeCard& card : TreeCards()) {
		if (card.person == aPerson) {
			return card.place.center();
		}
	}
	throw std::runtime_error("no such card in the Family Tree");
}

// Every button that is none of Qt.
std::vector<QAbstractButton*>
BrowsingApplication::PrivCards() const {
	std::vector<QAbstractButton*> cards;
	for (QAbstractButton* button : PrivWindow()->findChildren<QAbstractButton*>()) {
		if (button->isVisible() && qobject_cast<QPushButton*>(button) == nullptr
			&& qobject_cast<QToolButton*>(button) == nullptr) {
			cards.push_back(button);
		}
	}
	PrivSortAsShown(cards);
	return cards;
}

void
BrowsingApplication::PrivTypeText(const std::string& aText) {
	// As text instead of keys, which have no umlauts.
	for (const QChar character : QString::fromStdString(aText)) {
		QTest::sendKeyEvent(
			QTest::Click,
			PrivWindow()->focusWidget(),
			Qt::Key_unknown,
			QString(character),
			Qt::NoModifier);
	}
}

void
BrowsingApplication::PrivPress(Qt::Key aKey, Qt::KeyboardModifiers aModifiers) {
	QTest::keyClick(PrivWindow()->focusWidget(), aKey, aModifiers);
	PrivHandleEvents();
}

void
BrowsingApplication::PrivClick(const QWidget& aWidget, const QPoint& aPlace) {
	PrivActivate();
	QTest::mouseClick(
		PrivWindow()->windowHandle(),
		Qt::LeftButton,
		Qt::NoModifier,
		aWidget.mapTo(PrivWindow(), aPlace));
	PrivHandleEvents();
}

void
BrowsingApplication::PrivClick(const QWidget& aWidget) {
	PrivClick(aWidget, aWidget.rect().center());
}

void
BrowsingApplication::PrivAnswerMessageBox() {
	auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
	if (box == nullptr) {
		return;
	}
	myMessages.push_back(box->text().toStdString());
	if (myAnswers.empty()) {
		box->reject();
		return;
	}
	const std::string answer = myAnswers.front();
	myAnswers.pop_front();
	for (QAbstractButton* button : box->buttons()) {
		if (PrivShown(button->text()) == answer) {
			button->click();
			return;
		}
	}
	myMessages.emplace_back("no such button");
	box->reject();
}

void
BrowsingApplication::PrivActivate() {
	QWidget* window = PrivWindow();
	window->activateWindow();
	if (!QTest::qWaitForWindowActive(window)) {
		throw std::runtime_error("the window is not active");
	}
	// Lays out what was added, so that it has its place.
	PrivHandleEvents();
}

} // namespace end_to_end
