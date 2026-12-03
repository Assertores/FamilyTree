#include "dialog_questions.hpp"

#include "person_file_document.hpp"
#include "qt_conversions.hpp"
#include "user_questions.hpp"

#include <QAbstractButton>
#include <QApplication>
#include <QFileDialog>
#include <QLibraryInfo>
#include <QMainWindow>
#include <QMessageBox>
#include <QObject>
#include <QPushButton>
#include <QString>
#include <QVersionNumber>
#include <QWidget>
#include <Qt>
#include <QtContainerFwd>
#include <filesystem>
#include <optional>

namespace {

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

// Prepares a message box. File names in the text are never formatted, e.g. one that looks like
// HTML.
void
PrivSetText(QMessageBox& aBox, const QString& aText) {
	aBox.setIcon(QMessageBox::Warning);
	aBox.setTextFormat(Qt::PlainText);
	aBox.setText(aText);
}

void
PrivShow(const QString& aText, QMessageBox::Icon aIcon = QMessageBox::Warning) {
	QMessageBox box(PrivMainWindow());
	PrivSetText(box, aText);
	box.setIcon(aIcon);
	box.setStandardButtons(QMessageBox::Ok);
	box.exec();
}

// Whether the user chose aAccept; closing the box or Escape is Cancel.
bool
PrivAsk(const QString& aText, const QString& aAccept, const QString& aCancel) {
	QMessageBox box(PrivMainWindow());
	PrivSetText(box, aText);
	const QAbstractButton* accept = box.addButton(aAccept, QMessageBox::DestructiveRole);
	QPushButton* cancel = box.addButton(aCancel, QMessageBox::RejectRole);
	box.setDefaultButton(cancel);
	box.setEscapeButton(cancel);
	box.exec();
	return box.clickedButton() == accept;
}

// What a file dialog returned; an empty path is a cancelled dialog.
std::optional<std::filesystem::path>
PrivChosen(const QString& aPath) {
	if (aPath.isEmpty()) {
		return std::nullopt;
	}
	return ToPath(aPath);
}

} // namespace

std::optional<std::filesystem::path>
DialogQuestions::ChoosePersonFile() {
	// The filter needs no words, so it needs no translation.
	return PrivChosen(
		QFileDialog::getOpenFileName(
			PrivMainWindow(),
			QString(),
			QString(),
			QStringLiteral("*.json")));
}

std::optional<std::filesystem::path>
DialogQuestions::ChoosePersonFolder() {
	return PrivChosen(QFileDialog::getExistingDirectory(PrivMainWindow()));
}

std::optional<std::filesystem::path>
DialogQuestions::ChooseMedia(const std::filesystem::path& aPersonFolder) {
	return PrivChosen(
		QFileDialog::getOpenFileName(PrivMainWindow(), QString(), ToQtPath(aPersonFolder)));
}

UnsavedAnswer
DialogQuestions::AskUnsavedChanges(const std::optional<std::filesystem::path>& aPersonFile) {
	QMessageBox box(PrivMainWindow());
	PrivSetText(
		box,
		aPersonFile.has_value() ? tr("The changes to \"%1\" have not been saved yet.")
									  .arg(ShownPersonFile(*aPersonFile))
								: tr("The new person has not been saved yet."));
	QPushButton* save = box.addButton(tr("Save"), QMessageBox::AcceptRole);
	const QAbstractButton* discard = box.addButton(tr("Discard"), QMessageBox::DestructiveRole);
	QPushButton* cancel = box.addButton(tr("Cancel"), QMessageBox::RejectRole);
	box.setDefaultButton(save);
	box.setEscapeButton(cancel);
	box.exec();
	if (box.clickedButton() == save) {
		return UnsavedAnswer::Save;
	}
	if (box.clickedButton() == discard) {
		return UnsavedAnswer::Discard;
	}
	return UnsavedAnswer::Cancel;
}

bool
DialogQuestions::AskPersonFileExists(const std::filesystem::path& aPersonFile) {
	return PrivAsk(
		tr("\"%1\" already exists. Saving replaces the person in it.")
			.arg(ShownPersonFile(aPersonFile)),
		tr("Replace"),
		tr("Cancel"));
}

bool
DialogQuestions::AskPersonIdAlreadyUsed(
	long long aPersonId,
	const std::filesystem::path& aOtherPersonFile) {
	// Both at once, so that a "%1" in the name of a folder is not replaced.
	return PrivAsk(
		tr("The person ID %1 is already used by \"%2\". Every person needs a person ID of their "
		   "own.")
			.arg(QString::number(aPersonId), ShownPersonFile(aOtherPersonFile)),
		tr("Save Anyway"),
		tr("Cancel"));
}

bool
DialogQuestions::AskPersonFileChanged(const std::filesystem::path& aPersonFile) {
	return PrivAsk(
		tr("\"%1\" was changed by another program since it was opened. Saving replaces that "
		   "change.")
			.arg(ShownPersonFile(aPersonFile)),
		tr("Replace"),
		tr("Cancel"));
}

void
DialogQuestions::ShowOtherFormatVersion(const std::filesystem::path& aPersonFile) {
	PrivShow(tr("\"%1\" was written by another version of the program and cannot be opened.")
				 .arg(ShownPersonFile(aPersonFile)));
}

void
DialogQuestions::ShowNoPersonFile(const std::filesystem::path& aPersonFile) {
	PrivShow(
		tr("\"%1\" is not a person file and cannot be opened.").arg(ShownPersonFile(aPersonFile)));
}

void
DialogQuestions::ShowFileNotReadable(const std::filesystem::path& aPersonFile) {
	PrivShow(tr("\"%1\" could not be read. Check that you may open it.")
				 .arg(ShownPersonFile(aPersonFile)));
}

void
DialogQuestions::ShowHiddenFields(
	const std::filesystem::path& aPersonFile,
	const HiddenFields& aHidden) {
	QStringList names;
	for (const TextField field : aHidden.texts) {
		names.append(PrivName(field));
	}
	for (const ListField field : aHidden.lists) {
		names.append(PrivName(field));
	}
	// Both at once, so that a "%2" in the name of a folder is not replaced.
	PrivShow(tr("\"%1\" holds values that cannot be shown: %2. They are kept as long as nothing is "
				"entered in these fields; a new entry replaces them.")
				 .arg(ShownPersonFile(aPersonFile), names.join(QStringLiteral(", "))));
}

void
DialogQuestions::ShowPersonIdMissing() {
	PrivShow(tr("Please enter a person ID. Without it, the person cannot be saved."));
}

void
DialogQuestions::ShowSavingFailed(const std::filesystem::path& aPersonFile) {
	PrivShow(tr("\"%1\" could not be saved. Check that the folder is writable and the disk is not "
				"full. Your entries are still in the form.")
				 .arg(ShownPersonFile(aPersonFile)));
}

void
DialogQuestions::ShowMediaOutsidePersonFolder(
	const std::filesystem::path& aMedia,
	const std::filesystem::path& aPersonFolder) {
	PrivShow(tr("\"%1\" is not in the folder \"%2\". Copy the file into this folder first, then "
				"choose it there.")
				 .arg(ToQtPath(aMedia.filename()), ToQtPath(aPersonFolder.filename())));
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

QString
DialogQuestions::PrivName(TextField aField) {
	switch (aField) {
	case TextField::Title:
		return tr("Title");
	case TextField::TitleOfNobility:
		return tr("Title of Nobility");
	case TextField::Gender:
		return tr("Gender");
	case TextField::DateOfBirth:
		return tr("Date of Birth");
	case TextField::PlaceOfBirth:
		return tr("Place of Birth");
	case TextField::DateOfDeath:
		return tr("Date of Death");
	case TextField::PlaceOfDeath:
		return tr("Place of Death");
	case TextField::Remarks:
		return tr("Remarks");
	case TextField::Recording:
		return tr("Recording");
	}
	return {}; // a value outside the enum, which has no name
}

QString
DialogQuestions::PrivName(ListField aField) {
	switch (aField) {
	case ListField::FirstNames:
		return tr("First Names");
	case ListField::LastNames:
		return tr("Last Names");
	case ListField::Professions:
		return tr("Professions");
	case ListField::PlacesOfResidence:
		return tr("Places of Residence");
	case ListField::Pictures:
		return tr("Pictures");
	}
	return {}; // a value outside the enum, which has no name
}
