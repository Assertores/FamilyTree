#include "data_entry_tool.hpp"

#include <mediator.hpp>
#include <qtestkeyboard.h>
#include <qtestmouse.h>
#include <qtestsupport_core.h>
#include <qtestsupport_widgets.h>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QChar>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLatin1Char>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMessageBox>
#include <QObject>
#include <QPlainTextEdit>
#include <QPoint>
#include <QPushButton>
#include <QString>
#include <QTimer>
#include <QToolButton>
#include <QWidget>
#include <Qt>
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace end_to_end {

namespace {

// A text as shown, without the & that marks the letter of its shortcut.
QString
PrivShown(QString aText) {
	return aText.remove(QLatin1Char('&'));
}

QPoint
PrivPosition(const QWidget& aWidget) {
	return aWidget.mapTo(aWidget.window(), QPoint());
}

// In the order of reading: line by line, from left to right.
template <class TWidget>
void
PrivSortAsShown(std::vector<TWidget*>& aWidgets) {
	std::sort(aWidgets.begin(), aWidgets.end(), [](const TWidget* aLeft, const TWidget* aRight) {
		const QPoint left = PrivPosition(*aLeft);
		const QPoint right = PrivPosition(*aRight);
		return left.y() != right.y() ? left.y() < right.y() : left.x() < right.x();
	});
}

} // namespace

DiskFolder::DiskFolder()
	: myPath(std::filesystem::temp_directory_path() / "family_tree_data_entry_end_to_end_test") {
	std::filesystem::remove_all(myPath);
	std::filesystem::create_directories(myPath);
}

// Only running out of memory can still throw here, which may end the run.
// NOLINTNEXTLINE(bugprone-exception-escape)
DiskFolder::~DiskFolder() {
	// A folder that cannot be removed is left behind; the next run removes it.
	std::error_code ignored;
	std::filesystem::remove_all(myPath, ignored);
}

std::filesystem::path
DiskFolder::operator/(const std::string& aRelativePath) const {
	return (myPath / std::filesystem::u8path(aRelativePath)).lexically_normal();
}

void
DiskFolder::Write(const std::string& aRelativePath, const std::string& aContent) const {
	const auto path = *this / aRelativePath;
	std::filesystem::create_directories(path.parent_path());
	std::ofstream(path, std::ios::binary) << aContent;
}

// Not std::filesystem::is_empty: clang-tidy reports the flags in the header of Microsoft behind it.
bool
DiskFolder::IsEmpty() const {
	return std::filesystem::directory_iterator(myPath) == std::filesystem::directory_iterator();
}

std::string
DiskFolder::Read(const std::string& aRelativePath) const {
	const std::ifstream file(*this / aRelativePath, std::ios::binary);
	std::stringstream content;
	content << file.rdbuf();
	return content.str();
}

std::optional<std::filesystem::path>
FileDialogs::ChoosePersonFile() {
	return PrivAnswer();
}

std::optional<std::filesystem::path>
FileDialogs::ChoosePersonFolder() {
	return PrivAnswer();
}

std::optional<std::filesystem::path>
FileDialogs::ChooseMedia(const std::filesystem::path& /*aPersonFolder*/) {
	return PrivAnswer();
}

std::optional<std::filesystem::path>
FileDialogs::PrivAnswer() {
	++shownCount;
	if (answers.empty()) {
		return std::nullopt;
	}
	const auto answer = answers.front();
	answers.pop_front();
	return answer;
}

DataEntryTool::DataEntryTool()
	: myMediator(myDialogs, [this] { myHasEnded = true; }) {
	QObject::connect(&myAnswering, &QTimer::timeout, [this] { PrivAnswerMessageBox(); });
	myAnswering.start(1);
	PrivActivate();
}

DataEntryTool::~DataEntryTool() = default;

void
DataEntryTool::Choose(const std::optional<std::filesystem::path>& aPath) {
	myDialogs.answers.push_back(aPath);
}

void
DataEntryTool::Answer(const QString& aButton) {
	myAnswers.push_back(aButton);
}

void
DataEntryTool::New() {
	PrivActivate();
	QTest::keyClick(PrivWindow(), Qt::Key_N, Qt::ControlModifier);
}

void
DataEntryTool::Open(const std::filesystem::path& aPersonFile) {
	Choose(aPersonFile);
	PrivActivate();
	QTest::keyClick(PrivWindow(), Qt::Key_O, Qt::ControlModifier);
}

void
DataEntryTool::Save() {
	PrivActivate();
	QTest::keyClick(PrivWindow(), Qt::Key_S, Qt::ControlModifier);
}

void
DataEntryTool::SaveIn(const std::filesystem::path& aPersonFolder) {
	Choose(aPersonFolder);
	Save();
}

void
DataEntryTool::Close() {
	PrivWindow()->close();
}

void
DataEntryTool::ChooseInMenu(const QString& aMenu, const QString& aEntry) {
	for (const QMenu* menu : PrivWindow()->findChildren<QMenu*>()) {
		if (PrivShown(menu->title()) != aMenu) {
			continue;
		}
		for (QAction* action : menu->actions()) {
			if (PrivShown(action->text()) == aEntry) {
				action->trigger();
				return;
			}
		}
	}
	throw std::runtime_error("no such entry of a menu");
}

void
DataEntryTool::ClickInto(const QString& aLabel) {
	PrivClick(*PrivField(aLabel));
}

void
DataEntryTool::Type(const QString& aLabel, const QString& aText) {
	PrivActivate();
	PrivField(aLabel)->setFocus();
	TypeText(aText);
}

void
DataEntryTool::Enter(const QString& aLabel, const QString& aText) {
	Type(aLabel, aText);
	Press(Qt::Key_Return);
}

void
DataEntryTool::TypeText(const QString& aText) {
	// As text instead of keys, which have no umlauts.
	for (const QChar character : aText) {
		QTest::sendKeyEvent(
			QTest::Click,
			PrivWindow()->focusWidget(),
			Qt::Key_unknown,
			QString(character),
			Qt::NoModifier);
	}
}

void
DataEntryTool::Press(Qt::Key aKey, Qt::KeyboardModifiers aModifiers) {
	QTest::keyClick(PrivWindow()->focusWidget(), aKey, aModifiers);
}

std::string
DataEntryTool::TextOf(const QString& aLabel) const {
	const QWidget* field = PrivField(aLabel);
	if (const auto* box = qobject_cast<const QComboBox*>(field)) {
		return box->currentText().toStdString();
	}
	if (const auto* editor = qobject_cast<const QPlainTextEdit*>(field)) {
		return editor->toPlainText().toStdString();
	}
	const auto* line = qobject_cast<const QLineEdit*>(field);
	if (line == nullptr) {
		throw std::runtime_error("no field with a text");
	}
	return line->text().toStdString();
}

std::string
DataEntryTool::TextWhenEmpty(const QString& aLabel) const {
	const auto* line = qobject_cast<const QLineEdit*>(PrivField(aLabel));
	if (line == nullptr) {
		throw std::runtime_error("no field with a line");
	}
	return line->text().isEmpty() ? line->placeholderText().toStdString() : std::string();
}

bool
DataEntryTool::IsEnabled(const QString& aLabel) const {
	return PrivField(aLabel)->isEnabled();
}

void
DataEntryTool::ToggleNotExisting(const QString& aLabel) {
	PrivBox(aLabel)->click();
}

bool
DataEntryTool::IsMarkedNotExisting(const QString& aLabel) const {
	const QCheckBox* box = PrivBox(aLabel);
	return box->isVisible() && box->isChecked();
}

Strings
DataEntryTool::Tags(const QString& aLabel) const {
	Strings texts;
	for (const QWidget* tag : PrivTags(aLabel)) {
		texts.push_back(tag->findChild<QLabel*>()->text().toStdString());
	}
	return texts;
}

void
DataEntryTool::ChangeTag(const QString& aLabel, std::size_t aIndex) {
	PrivActivate();
	// On its text, and not where its editor is, if it is open already.
	const QWidget* tag = PrivTags(aLabel).at(aIndex);
	QTest::mouseDClick(
		PrivWindow()->windowHandle(),
		Qt::LeftButton,
		Qt::NoModifier,
		tag->mapTo(PrivWindow(), QPoint(1, tag->height() / 2)));
}

void
DataEntryTool::RemoveTag(const QString& aLabel, std::size_t aIndex) {
	PrivClick(*PrivTags(aLabel).at(aIndex)->findChild<QToolButton*>());
}

QPushButton*
DataEntryTool::ButtonBelow(const QString& aLabel) const {
	return PrivField(aLabel)->parentWidget()->findChild<QPushButton*>();
}

void
DataEntryTool::Click(QPushButton* aButton) {
	PrivActivate();
	// A click of the mouse moves the focus first.
	aButton->setFocus();
	QTest::mouseClick(aButton, Qt::LeftButton);
}

void
DataEntryTool::RemoveRow(const QString& aLabel, std::size_t aRow) {
	std::vector<QToolButton*> buttons;
	for (QToolButton* button : PrivField(aLabel)->parentWidget()->findChildren<QToolButton*>()) {
		buttons.push_back(button);
	}
	PrivSortAsShown(buttons);
	QTest::mouseClick(buttons.at(aRow), Qt::LeftButton);
}

QWidget*
DataEntryTool::PrivWindow() const {
	for (QWidget* widget : QApplication::topLevelWidgets()) {
		if (qobject_cast<QMainWindow*>(widget) != nullptr) {
			return widget;
		}
	}
	throw std::runtime_error("no main window");
}

QWidget*
DataEntryTool::PrivField(const QString& aLabel) const {
	for (const QLabel* label : PrivWindow()->findChildren<QLabel*>()) {
		if (PrivShown(label->text()) == aLabel && label->buddy() != nullptr) {
			return label->buddy();
		}
	}
	throw std::runtime_error("no field with this label");
}

// The one on the same height as the field.
QCheckBox*
DataEntryTool::PrivBox(const QString& aLabel) const {
	const int height = PrivPosition(*PrivField(aLabel)).y();
	QCheckBox* nearest = nullptr;
	int nearestDistance = 0;
	for (QCheckBox* box : PrivWindow()->findChildren<QCheckBox*>()) {
		const int distance = std::abs(PrivPosition(*box).y() - height);
		if (nearest == nullptr || distance < nearestDistance) {
			nearest = box;
			nearestDistance = distance;
		}
	}
	return nearest;
}

std::vector<QWidget*>
DataEntryTool::PrivTags(const QString& aLabel) const {
	std::vector<QWidget*> tags;
	for (const QLabel* text : PrivField(aLabel)->parentWidget()->findChildren<QLabel*>()) {
		// A removed tag is hidden, and only deleted later.
		if (!text->parentWidget()->isHidden()) {
			tags.push_back(text->parentWidget());
		}
	}
	PrivSortAsShown(tags);
	return tags;
}

void
DataEntryTool::PrivClick(const QWidget& aWidget) {
	PrivActivate();
	// So that it is no double click together with the click before, and everything has its place.
	QTest::qWait(QApplication::doubleClickInterval());
	const QPoint place = aWidget.mapTo(PrivWindow(), aWidget.rect().center());
	QTest::mousePress(PrivWindow()->windowHandle(), Qt::LeftButton, Qt::NoModifier, place);
	QApplication::processEvents();
	QTest::mouseRelease(PrivWindow()->windowHandle(), Qt::LeftButton, Qt::NoModifier, place);
	QApplication::processEvents();
}

void
DataEntryTool::PrivAnswerMessageBox() {
	auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
	if (box == nullptr) {
		return;
	}
	myMessages.push_back(box->text().toStdString());
	if (myAnswers.empty()) {
		box->reject();
		return;
	}
	const QString answer = myAnswers.front();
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
DataEntryTool::PrivActivate() {
	QWidget* window = PrivWindow();
	window->activateWindow();
	if (!QTest::qWaitForWindowActive(window)) {
		throw std::runtime_error("the window is not active");
	}
	// Lays out what was added, so that it has its place.
	QApplication::processEvents();
}

} // namespace end_to_end
