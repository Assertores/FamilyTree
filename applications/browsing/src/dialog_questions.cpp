#include "dialog_questions.hpp"

#include "context_adapter.hpp"
#include "qt_conversions.hpp"
#include "user_questions.hpp"
#include "warnings_window.hpp"

#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QLibraryInfo>
#include <QMainWindow>
#include <QMessageBox>
#include <QObject>
#include <QPushButton>
#include <QSettings>
#include <QString>
#include <QVersionNumber>
#include <QWidget>
#include <Qt>
#include <QtContainerFwd>
#include <filesystem>
#include <optional>
#include <vector>

namespace {

QString
PrivDataFolderKey() {
	return QStringLiteral("dataFolder");
}

QString
PrivShown(const std::filesystem::path& aPath) {
	return QDir::toNativeSeparators(ToQtPath(aPath));
}

// What every dialog belongs to, whichever window is active: right after a message box closed, none
// is. A null pointer if there is no main window, e.g. in a test.
QWidget*
PrivMainWindow() {
	for (QWidget* window : QApplication::topLevelWidgets()) {
		if (qobject_cast<QMainWindow*>(window) != nullptr) {
			return window;
		}
	}
	return nullptr;
}

// Prepares a message box. Paths in the text are never formatted, e.g. one that looks like HTML.
void
PrivSetText(QMessageBox& aBox, QMessageBox::Icon aIcon, const QString& aText) {
	aBox.setIcon(aIcon);
	aBox.setTextFormat(Qt::PlainText);
	aBox.setText(aText);
}

} // namespace

std::optional<std::filesystem::path>
DialogQuestions::ChooseDataFolder() {
	const QString chosen = QFileDialog::getExistingDirectory(
		PrivMainWindow(),
		QString(),
		QSettings().value(PrivDataFolderKey()).toString());
	if (chosen.isEmpty()) {
		return std::nullopt;
	}
	return ToPath(chosen);
}

void
DialogQuestions::DataFolderOpened(const std::filesystem::path& aDataFolder) {
	QSettings().setValue(PrivDataFolderKey(), ToQtPath(aDataFolder));
	if (myWarnings != nullptr) {
		myWarnings->close();
	}
}

FailureAnswer
DialogQuestions::ShowNotReadable(const std::filesystem::path& aDataFolder, bool aHasReports) {
	return PrivShowFailure(
		tr("The folder \"%1\" could not be read. Check that it exists and that you may open it.")
			.arg(PrivShown(aDataFolder)),
		aHasReports,
		false);
}

FailureAnswer
DialogQuestions::ShowConflictingRelations(
	const std::filesystem::path& aDataFolder,
	bool aHasReports) {
	return PrivShowFailure(
		tr("The relations in \"%1\" contradict each other, e.g. a person is their own ancestor. "
		   "The folder was not opened.")
			.arg(PrivShown(aDataFolder)),
		aHasReports,
		false);
}

FailureAnswer
DialogQuestions::ShowOpeningFailed(const std::filesystem::path& aDataFolder, bool aHasReports) {
	return PrivShowFailure(
		tr("The folder \"%1\" could not be opened.").arg(PrivShown(aDataFolder)),
		aHasReports,
		false);
}

FailureAnswer
DialogQuestions::ShowNoPersons(const std::filesystem::path& aDataFolder, bool aHasReports) {
	return PrivShowFailure(
		tr("No persons were found in \"%1\". Choose the folder that holds the folders of the "
		   "persons.")
			.arg(PrivShown(aDataFolder)),
		aHasReports,
		true);
}

void
DialogQuestions::ShowWarnings(const std::vector<QuestionReport>& aReports) {
	// Only one at a time, about the Data Folder that was opened, or not opened, last.
	if (myWarnings != nullptr) {
		myWarnings->close();
	}
	// Closes with the main window, so that the application ends then.
	myWarnings = new WarningsWindow(aReports, PrivMainWindow());
	myWarnings->show();
}

void
DialogQuestions::ShowAbout() {
	QMessageBox box(PrivMainWindow());
	box.setIcon(QMessageBox::Information);
	// A list, so rich text; every part of it is a text of the program, none comes from the data.
	box.setTextFormat(Qt::RichText);
	const QStringList dependencies{
		tr("Qt %1, under the GNU Lesser General Public License, version 3")
			.arg(QLibraryInfo::version().toString()),
		tr("on Windows, FFmpeg, under the GNU Lesser General Public License, version 2.1 or later"),
		tr("on Windows, the Microsoft Visual C++ Runtime, under the Microsoft Software License "
		   "Terms"),
	};
	box.setText(QStringLiteral("<p>%1</p><ul><li>%2</li></ul><p>%3</p>")
					.arg(
						tr("This program uses:"),
						dependencies.join(QStringLiteral("</li><li>")),
						tr("See the \"licenses\" folder for more details.")));
	box.setStandardButtons(QMessageBox::Ok);
	box.exec();
}

FailureAnswer
DialogQuestions::PrivShowFailure(const QString& aText, bool aHasReports, bool aOffersAnother) {
	QMessageBox box(PrivMainWindow());
	PrivSetText(box, QMessageBox::Warning, aText);
	const QAbstractButton* show =
		aHasReports ? box.addButton(tr("Show …"), QMessageBox::ActionRole) : nullptr;
	const QAbstractButton* another =
		aOffersAnother ? box.addButton(tr("Choose Another Folder …"), QMessageBox::ActionRole)
					   : nullptr;
	QPushButton* accept = box.addButton(QMessageBox::Ok);
	box.setDefaultButton(accept);
	box.setEscapeButton(accept);
	box.exec();
	const QAbstractButton* clicked = box.clickedButton();
	if (show != nullptr && clicked == show) {
		return FailureAnswer::Show;
	}
	if (another != nullptr && clicked == another) {
		return FailureAnswer::ChooseAnother;
	}
	return FailureAnswer::Ok;
}
