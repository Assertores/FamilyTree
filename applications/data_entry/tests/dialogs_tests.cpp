// Unit tests of the messages and file dialogs of the Data Entry Tool as windows
// (docs/user_interface.md#messages), with the real dialogs.

#include "dialogs_tests.hpp"

#include <check.hpp>
#include <dialog_questions.hpp>
#include <qtestsupport_widgets.h>

#include <QApplication>
#include <QDialog>
#include <QMainWindow>
#include <QObject>
#include <QTimer>
#include <QWidget>
#include <filesystem>
#include <optional>
#include <vector>

namespace {

// Closes every dialog that opens, as it waits for the user, and keeps what it belongs to.
class DialogCloser {
public:
	DialogCloser() {
		QObject::connect(&myTimer, &QTimer::timeout, [this] {
			auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
			if (dialog != nullptr) {
				myParents.push_back(dialog->parentWidget());
				dialog->reject();
			}
		});
		myTimer.start(1);
	}

	[[nodiscard]] const std::vector<const QWidget*>& Parents() const { return myParents; }

private:
	QTimer myTimer;
	std::vector<const QWidget*> myParents;
};

// docs/user_interface.md#window-map: one dialog follows the other, and no window is active right
// after a message box closed.
bool
EveryDialogAfterAnotherBelongsToTheMainWindow() {
	QMainWindow window;
	window.show();
	window.activateWindow();
	CHECK(QTest::qWaitForWindowActive(&window), true);
	const DialogCloser closer;
	DialogQuestions questions;
	const std::filesystem::path folder = std::filesystem::temp_directory_path();
	const std::filesystem::path personFile = folder / "data.json";
	questions.AskUnsavedChanges(std::nullopt);
	questions.ChoosePersonFile();
	questions.ShowPersonIdMissing();
	questions.ChoosePersonFolder();
	questions.AskPersonFileExists(personFile);
	questions.ChooseMedia(folder);
	questions.ShowMediaOutsidePersonFolder(folder / "a.png", folder);
	questions.AskUnsavedChanges(personFile);
	const std::vector<const QWidget*> expected(8, &window);
	CHECK(closer.Parents().size(), expected.size());
	CHECK(closer.Parents() == expected, true);
	return true;
}

} // namespace

bool
DialogsSuite() {
	auto result = SUITE("Dialogs");
	result &= RUN(EveryDialogAfterAnotherBelongsToTheMainWindow);
	return result;
}
