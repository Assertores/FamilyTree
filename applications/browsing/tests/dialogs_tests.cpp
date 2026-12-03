// Unit tests of the messages, the folder dialog and the window Warnings of the Browsing Application
// (docs/user_interface.md#messages-1), with the real dialogs.

#include "dialogs_tests.hpp"

#include "disk_folder.hpp"

#include <check.hpp>
#include <dialog_questions.hpp>
#include <german_translations.hpp>
#include <qtestsupport_widgets.h>
#include <user_questions.hpp>

#include <QAbstractButton>
#include <QApplication>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QLatin1Char>
#include <QLibraryInfo>
#include <QList>
#include <QListWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QObject>
#include <QPlainTextEdit>
#include <QString>
#include <QTimer>
#include <QVersionNumber>
#include <QWidget>
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace {

using Strings = std::vector<std::string>;

// Reads the message box that opens, and answers it, as it waits for the user.
class MessageReader {
public:
	// Chooses the button with the text, or closes the box if there is none.
	explicit MessageReader(const QString& aButton) {
		QObject::connect(&myTimer, &QTimer::timeout, [this, aButton] {
			auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
			if (box == nullptr) {
				return;
			}
			myText = box->text().toStdString();
			myParent = box->parentWidget();
			for (const QAbstractButton* button : box->buttons()) {
				myButtons.push_back(button->text().remove(QLatin1Char('&')).toStdString());
			}
			for (QAbstractButton* button : box->buttons()) {
				if (button->text() == aButton) {
					button->click();
					return;
				}
			}
			box->close();
		});
		myTimer.start(1);
	}

	[[nodiscard]] const std::string& Text() const { return myText; }
	[[nodiscard]] bool Offers(const std::string& aButton) const {
		return std::find(myButtons.begin(), myButtons.end(), aButton) != myButtons.end();
	}
	[[nodiscard]] std::size_t ButtonCount() const { return myButtons.size(); }
	[[nodiscard]] const QWidget* Parent() const { return myParent; }

private:
	QTimer myTimer;
	std::string myText;
	Strings myButtons;
	const QWidget* myParent = nullptr;
};

std::string
Native(const char* aPath) {
	return QDir::toNativeSeparators(QString::fromUtf8(aPath)).toStdString();
}

// The window Warnings; a null pointer if it is not open.
QDialog*
WarningsWindow() {
	for (QWidget* widget : QApplication::topLevelWidgets()) {
		if (widget->isVisible() && widget->windowTitle() == QStringLiteral("Warnings")) {
			return qobject_cast<QDialog*>(widget);
		}
	}
	return nullptr;
}

void
HandleDeletions() {
	QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

// docs/user_interface.md#messages-1, docs/requirements/req_0046.md
bool
TheMessagesNameTheFolderInGerman() {
	const GermanTranslations translations;
	const std::filesystem::path folder = std::filesystem::u8path("/home/vater/Familie Müller");
	const std::string shown = "„" + Native("/home/vater/Familie Müller") + "“";
	DialogQuestions questions;
	{
		const MessageReader reader{QString()};
		CHECK(questions.ShowNotReadable(folder, true) == FailureAnswer::Ok, true);
		CHECK(
			reader.Text(),
			"Der Ordner " + shown
				+ " konnte nicht gelesen werden. Prüfen Sie, ob es ihn gibt und ob Sie ihn öffnen "
				  "dürfen.");
		CHECK(reader.Offers("Anzeigen …"), true);
		CHECK(reader.ButtonCount(), 2U);
	}
	{
		const MessageReader reader{QStringLiteral("Anzeigen …")};
		CHECK(questions.ShowConflictingRelations(folder, true) == FailureAnswer::Show, true);
		CHECK(
			reader.Text(),
			"Die Beziehungen in " + shown
				+ " widersprechen sich, z. B. ist eine Person ihr eigener Vorfahre. Der Ordner "
				  "wurde nicht geöffnet.");
	}
	{
		const MessageReader reader{QString()};
		CHECK(questions.ShowOpeningFailed(folder, false) == FailureAnswer::Ok, true);
		CHECK(reader.Text(), "Der Ordner " + shown + " konnte nicht geöffnet werden.");
		CHECK(reader.ButtonCount(), 1U);
	}
	{
		const MessageReader reader{QStringLiteral("Anderen Ordner wählen …")};
		CHECK(questions.ShowNoPersons(folder, false) == FailureAnswer::ChooseAnother, true);
		CHECK(
			reader.Text(),
			"In " + shown
				+ " wurden keine Personen gefunden. Wählen Sie den Ordner, der die Ordner der "
				  "Personen enthält.");
		CHECK(reader.Offers("Anzeigen …"), false);
		CHECK(reader.ButtonCount(), 2U);
	}
	return true;
}

// docs/requirements/req_0059.md, docs/dependencies/dep_0001.md, docs/dependencies/dep_0010.md,
// docs/dependencies/dep_0011.md, docs/user_interface.md#messages-1: a list with one line each.
bool
AboutNamesEveryRuntimeDependencyAndItsLicense() {
	const MessageReader reader{QString()};
	DialogQuestions questions;
	questions.ShowAbout();
	const QString text = QString::fromStdString(reader.Text());
	CHECK(text.contains(QStringLiteral("This program uses:")), true);
	CHECK(text.contains(QStringLiteral("Qt ") + QLibraryInfo::version().toString()), true);
	CHECK(text.contains(QStringLiteral("GNU Lesser General Public License, version 3")), true);
	CHECK(text.contains(QStringLiteral("FFmpeg")), true);
	CHECK(
		text.contains(QStringLiteral("GNU Lesser General Public License, version 2.1 or later")),
		true);
	CHECK(text.contains(QStringLiteral("Microsoft Visual C++ Runtime")), true);
	CHECK(text.contains(QStringLiteral("Microsoft Software License Terms")), true);
	CHECK(text.count(QStringLiteral("<li>")), 3);
	CHECK(text.contains(QStringLiteral("See the \"licenses\" folder for more details.")), true);
	return true;
}

// docs/user_interface.md#warnings
bool
TheWarningsShowTheTraceOfTheSelectedQuestion() {
	DialogQuestions questions;
	questions.ShowWarnings(
		{{"1_Anna/data.json", "[WARN]\tone\n\tWARNING\tA"}, {"relations.csv", "two"}});
	const QDialog* window = WarningsWindow();
	CHECK(window != nullptr, true);
	CHECK(window->isModal(), false);
	auto* list = window->findChild<QListWidget*>();
	const auto* trace = window->findChild<QPlainTextEdit*>();
	CHECK(list->count(), 2);
	CHECK(list->item(0)->text().toStdString(), Native("1_Anna/data.json"));
	// The first one is selected, with its Trace unchanged.
	CHECK(list->currentRow(), 0);
	CHECK(trace->toPlainText().toStdString(), "[WARN]\tone\n\tWARNING\tA");
	CHECK(trace->isReadOnly(), true);
	list->setCurrentRow(1);
	CHECK(trace->toPlainText().toStdString(), "two");
	for (QAbstractButton* button : window->findChildren<QAbstractButton*>()) {
		if (button->text() == QStringLiteral("Close")) {
			button->click();
		}
	}
	CHECK(WarningsWindow() == nullptr, true);
	HandleDeletions();
	return true;
}

// docs/user_interface.md#warnings
bool
TheWarningsCloseWhenAnotherDataFolderIsOpened() {
	const DiskFolder folder;
	DialogQuestions questions;
	questions.ShowWarnings({{"relations.csv", "one"}});
	// Of the warnings of two Data Folders, only the last ones are shown.
	questions.ShowWarnings({{"relations.csv", "two"}});
	HandleDeletions();
	CHECK(WarningsWindow()->findChild<QPlainTextEdit*>()->toPlainText().toStdString(), "two");
	questions.DataFolderOpened(folder.Path());
	CHECK(WarningsWindow() == nullptr, true);
	HandleDeletions();
	return true;
}

// docs/user_interface.md#start: the folder dialog opens at the folder that was opened last, also
// after a restart.
bool
TheFolderDialogStartsAtTheFolderOpenedLast() {
	const DiskFolder folder("Familie Müller");
	{
		DialogQuestions before;
		before.DataFolderOpened(folder.Path());
	}
	std::string start;
	QTimer closer;
	QObject::connect(&closer, &QTimer::timeout, [&start] {
		auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
		if (dialog != nullptr) {
			start = dialog->directory().absolutePath().toStdString();
			dialog->reject();
		}
	});
	closer.start(1);
	DialogQuestions afterwards;
	CHECK(afterwards.ChooseDataFolder().has_value(), false);
	// The operating system may have several names for the same folder.
	CHECK(std::filesystem::equivalent(std::filesystem::u8path(start), folder.Path()), true);
	return true;
}

// docs/features/ftr_0001.md#closing-while-the-warnings-are-shown, docs/user_interface.md#warnings:
// right after a message box closed, no window is active.
bool
TheWarningsAfterAMessageBelongToTheMainWindow() {
	QMainWindow window;
	window.show();
	window.activateWindow();
	CHECK(QTest::qWaitForWindowActive(&window), true);
	DialogQuestions questions;
	const MessageReader reader{QStringLiteral("Show …")};
	CHECK(questions.ShowConflictingRelations("/data", true) == FailureAnswer::Show, true);
	questions.ShowWarnings({{"relations.csv", "one"}});
	CHECK(WarningsWindow() != nullptr, true);
	CHECK(WarningsWindow()->parentWidget() == &window, true);
	return true;
}

// docs/user_interface.md#window-map-1: one dialog follows the other.
bool
EveryDialogAfterAnotherBelongsToTheMainWindow() {
	QMainWindow window;
	window.show();
	window.activateWindow();
	CHECK(QTest::qWaitForWindowActive(&window), true);
	DialogQuestions questions;
	{
		const MessageReader reader{QStringLiteral("Choose Another Folder …")};
		CHECK(questions.ShowNoPersons("/data", false) == FailureAnswer::ChooseAnother, true);
		CHECK(reader.Parent() == &window, true);
	}
	const QWidget* parent = nullptr;
	QTimer closer;
	QObject::connect(&closer, &QTimer::timeout, [&parent] {
		auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
		if (dialog != nullptr) {
			parent = dialog->parentWidget();
			dialog->reject();
		}
	});
	closer.start(1);
	CHECK(questions.ChooseDataFolder().has_value(), false);
	CHECK(parent == &window, true);
	{
		const MessageReader reader{QString()};
		CHECK(questions.ShowNoPersons("/data", false) == FailureAnswer::Ok, true);
		CHECK(reader.Parent() == &window, true);
	}
	{
		const MessageReader reader{QString()};
		questions.ShowAbout();
		CHECK(reader.Parent() == &window, true);
	}
	return true;
}

} // namespace

bool
DialogsSuite() {
	auto result = SUITE("Dialogs");
	result &= RUN(TheMessagesNameTheFolderInGerman);
	result &= RUN(AboutNamesEveryRuntimeDependencyAndItsLicense);
	result &= RUN(TheWarningsShowTheTraceOfTheSelectedQuestion);
	result &= RUN(TheWarningsCloseWhenAnotherDataFolderIsOpened);
	result &= RUN(TheFolderDialogStartsAtTheFolderOpenedLast);
	result &= RUN(TheWarningsAfterAMessageBelongToTheMainWindow);
	result &= RUN(EveryDialogAfterAnotherBelongsToTheMainWindow);
	return result;
}
