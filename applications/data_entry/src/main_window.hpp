#pragma once

// The main window of the Data Entry Tool (docs/user_interface.md#main-window): lays out the widgets
// it is given, and shows the document in them.

#include "command.hpp"
#include "command_factories.hpp"
#include "person_file_document.hpp"

#include <QCoreApplication>
#include <QMainWindow>
#include <QString>
#include <filesystem>
#include <memory>
#include <optional>

class DetailField;
class Field;
class Mediator;
class PersonIdField;
class PicturesField;
class QCloseEvent;
class QGridLayout;
class QKeySequence;
class QMenu;
class QScrollArea;
class RecordingField;
class RemarksField;
class ResidencesField;
class TagField;
class TextDetailField;

// The widgets of the main window, built by the Mediator. They belong to the window once it is
// built, as Qt lets every widget belong to the one it is laid out in.
struct MainWindowFields {
	PersonIdField* personId;
	TextDetailField* title;
	TagField* firstNames;
	TextDetailField* titleOfNobility;
	TagField* lastNames;
	TextDetailField* gender;
	TextDetailField* dateOfBirth;
	TextDetailField* placeOfBirth;
	TextDetailField* dateOfDeath;
	TextDetailField* placeOfDeath;
	TagField* professions;
	ResidencesField* placesOfResidence;
	RemarksField* remarks;
	RecordingField* recording;
	PicturesField* pictures;
};

class MainWindow : public QMainWindow {
	Q_DECLARE_TR_FUNCTIONS(MainWindow)

public:
	MainWindow(
		Mediator& aMediator,
		std::unique_ptr<MenuFactory> aFactory,
		const MainWindowFields& aFields);

	void Show(const PersonFileDetails& aDetails) const;
	// For another Person: the top of the form, with the focus in the first field.
	void StartAtTheTop() const;
	void ShowMedia(const PersonFileDetails& aDetails) const;
	// Names the Person File in the title, and enables the Media, which need its Person Folder.
	void ShowPersonFile(const std::optional<std::filesystem::path>& aPersonFile);
	// The field with the focus commits what it holds.
	void CommitPendingInput();

protected:
	// Runs the closing command instead, which ends the application after the event.
	void closeEvent(QCloseEvent* aEvent) override;

private:
	void PrivAddMenus();
	void PrivAddAction(
		QMenu& aMenu,
		const QString& aText,
		const QKeySequence& aShortcut,
		std::unique_ptr<Command> (MenuFactory::*aMake)());
	void PrivAddFields();
	void PrivAddHeading(QGridLayout& aLayout, const QString& aText);
	void PrivAddField(QGridLayout& aLayout, const QString& aLabel, Field* aField);
	void PrivAddDetail(QGridLayout& aLayout, const QString& aLabel, DetailField* aField);

	Mediator& myMediator;
	std::unique_ptr<MenuFactory> myFactory;
	MainWindowFields myFields;
	// Holds the form.
	QScrollArea* myArea;
};
