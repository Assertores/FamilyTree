#include "main_window.hpp"

#include "command.hpp"
#include "command_factories.hpp"
#include "mediator.hpp"
#include "person_file_document.hpp"
#include "qt_conversions.hpp"
#include "widgets/detail_field.hpp"
#include "widgets/field.hpp"
#include "widgets/focus_scroller.hpp"
#include "widgets/person_id_field.hpp"
#include "widgets/pictures_field.hpp"
#include "widgets/recording_field.hpp"
#include "widgets/remarks_field.hpp"
#include "widgets/residences_field.hpp"
#include "widgets/tag_field.hpp"
#include "widgets/text_detail_field.hpp"

#include <QCloseEvent>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QScrollArea>
#include <QScrollBar>
#include <QString>
#include <QWidget>
#include <Qt>
#include <filesystem>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {

// The columns of the form.
constexpr int theLabelColumn = 0;
constexpr int theFieldColumn = 1;
constexpr int theBoxColumn = 2;

std::optional<std::vector<ResidencesField::Row>>
PrivRows(const std::optional<std::vector<ResidenceEntry>>& aResidences) {
	if (!aResidences.has_value()) {
		return std::nullopt;
	}
	std::vector<ResidencesField::Row> rows;
	rows.reserve(aResidences->size());
	for (const ResidenceEntry& residence : *aResidences) {
		rows.push_back({residence.name, residence.startDate, residence.endDate});
	}
	return rows;
}

} // namespace

MainWindow::MainWindow(
	Mediator& aMediator,
	std::unique_ptr<MenuFactory> aFactory,
	const MainWindowFields& aFields)
	: myMediator(aMediator)
	, myFactory(std::move(aFactory))
	, myFields(aFields)
	, myArea(new QScrollArea) {
	new FocusScroller(this);
	PrivAddMenus();
	PrivAddFields();
	constexpr int width = 720;
	constexpr int height = 800;
	resize(width, height);
}

void
MainWindow::Show(const PersonFileDetails& aDetails) const {
	myFields.personId->Show(aDetails.id);
	myFields.title->Show(aDetails.title);
	myFields.firstNames->Show(aDetails.firstNames);
	myFields.titleOfNobility->Show(aDetails.titleOfNobility);
	myFields.lastNames->Show(aDetails.lastNames);
	myFields.gender->Show(aDetails.gender);
	myFields.dateOfBirth->Show(aDetails.dateOfBirth);
	myFields.placeOfBirth->Show(aDetails.placeOfBirth);
	myFields.dateOfDeath->Show(aDetails.dateOfDeath);
	myFields.placeOfDeath->Show(aDetails.placeOfDeath);
	myFields.professions->Show(aDetails.professions);
	myFields.placesOfResidence->Show(PrivRows(aDetails.placesOfResidence));
	myFields.remarks->Show(aDetails.remarks);
	ShowMedia(aDetails);
}

void
MainWindow::StartAtTheTop() const {
	// On its own, as no window is active right after a dialog.
	myArea->verticalScrollBar()->setValue(0);
	myFields.personId->Input()->setFocus();
}

void
MainWindow::ShowMedia(const PersonFileDetails& aDetails) const {
	myFields.recording->Show(aDetails.recording);
	myFields.pictures->Show(aDetails.pictures);
}

void
MainWindow::ShowPersonFile(const std::optional<std::filesystem::path>& aPersonFile) {
	setWindowTitle(aPersonFile.has_value() ? ShownPersonFile(*aPersonFile) : tr("New Person"));
	myFields.recording->setEnabled(aPersonFile.has_value());
	myFields.pictures->setEnabled(aPersonFile.has_value());
}

void
MainWindow::CommitPendingInput() {
	// The field with the focus is the widget itself, or a widget around it.
	for (QWidget* widget = focusWidget(); widget != nullptr; widget = widget->parentWidget()) {
		auto* field = dynamic_cast<Field*>(widget);
		if (field != nullptr) {
			field->CommitPendingInput();
			return;
		}
	}
}

void
MainWindow::closeEvent(QCloseEvent* aEvent) {
	aEvent->ignore();
	const auto command = myFactory->Close();
	myMediator.Execute(*command);
}

void
MainWindow::PrivAddMenus() {
	QMenu* file = menuBar()->addMenu(tr("File"));
	PrivAddAction(*file, tr("New"), QKeySequence(QKeySequence::New), &MenuFactory::New);
	PrivAddAction(*file, tr("Open …"), QKeySequence(QKeySequence::Open), &MenuFactory::Open);
	PrivAddAction(*file, tr("Save"), QKeySequence(QKeySequence::Save), &MenuFactory::Save);
	// Windows has no standard shortcut for it.
	PrivAddAction(
		*file,
		tr("Save As …"),
		QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S),
		&MenuFactory::SaveAs);

	QMenu* help = menuBar()->addMenu(tr("Help"));
	PrivAddAction(*help, tr("About …"), QKeySequence(), &MenuFactory::About);
}

void
MainWindow::PrivAddAction(
	QMenu& aMenu,
	const QString& aText,
	const QKeySequence& aShortcut,
	std::unique_ptr<Command> (MenuFactory::*aMake)()) {
	aMenu.addAction(aText, aShortcut, this, [this, aMake] {
		const auto command = (myFactory.get()->*aMake)();
		myMediator.Execute(*command);
	});
}

void
MainWindow::PrivAddFields() {
	auto* content = new QWidget;
	auto* layout = new QGridLayout(content);
	layout->setColumnStretch(theFieldColumn, 1);

	PrivAddHeading(*layout, tr("Person"));
	PrivAddField(*layout, tr("Person ID:"), myFields.personId);

	PrivAddHeading(*layout, tr("Name"));
	PrivAddDetail(*layout, tr("Title:"), myFields.title);
	PrivAddDetail(*layout, tr("First Names:"), myFields.firstNames);
	PrivAddDetail(*layout, tr("Title of Nobility:"), myFields.titleOfNobility);
	PrivAddDetail(*layout, tr("Last Names:"), myFields.lastNames);

	PrivAddHeading(*layout, tr("Birth and Death"));
	PrivAddDetail(*layout, tr("Gender:"), myFields.gender);
	PrivAddDetail(*layout, tr("Date of Birth:"), myFields.dateOfBirth);
	PrivAddDetail(*layout, tr("Place of Birth:"), myFields.placeOfBirth);
	PrivAddDetail(*layout, tr("Date of Death:"), myFields.dateOfDeath);
	PrivAddDetail(*layout, tr("Place of Death:"), myFields.placeOfDeath);

	PrivAddHeading(*layout, tr("Life"));
	PrivAddDetail(*layout, tr("Professions:"), myFields.professions);
	PrivAddDetail(*layout, tr("Places of Residence:"), myFields.placesOfResidence);
	PrivAddDetail(*layout, tr("Remarks:"), myFields.remarks);

	PrivAddHeading(*layout, tr("Media"));
	PrivAddField(*layout, tr("Recording:"), myFields.recording);
	PrivAddField(*layout, tr("Pictures:"), myFields.pictures);
	layout->setRowStretch(layout->rowCount(), 1);

	// The content scrolls, the menu stays visible.
	myArea->setWidgetResizable(true);
	myArea->setFrameShape(QFrame::NoFrame);
	myArea->setFocusPolicy(Qt::NoFocus);
	myArea->setWidget(content);
	setCentralWidget(myArea);
}

void
MainWindow::PrivAddHeading(QGridLayout& aLayout, const QString& aText) {
	auto* heading = new QLabel(aText);
	QFont font = heading->font();
	font.setBold(true);
	heading->setFont(font);
	aLayout.addWidget(heading, aLayout.rowCount(), theLabelColumn);
}

void
MainWindow::PrivAddField(QGridLayout& aLayout, const QString& aLabel, Field* aField) {
	const int row = aLayout.rowCount();
	auto* label = new QLabel(aLabel);
	label->setBuddy(aField->Input());
	// Beside the first line of a higher field.
	aLayout.addWidget(label, row, theLabelColumn, Qt::AlignTop);
	aLayout.addWidget(aField, row, theFieldColumn);
}

void
MainWindow::PrivAddDetail(QGridLayout& aLayout, const QString& aLabel, DetailField* aField) {
	const int row = aLayout.rowCount();
	PrivAddField(aLayout, aLabel, aField);
	aLayout.addWidget(aField->Box(), row, theBoxColumn, Qt::AlignTop);
}
