#include "mediator.hpp"

#include "command.hpp"
#include "command_factories.hpp"
#include "main_window.hpp"
#include "person_file_document.hpp"
#include "user_questions.hpp"
#include "widgets/person_id_field.hpp"
#include "widgets/pictures_field.hpp"
#include "widgets/recording_field.hpp"
#include "widgets/remarks_field.hpp"
#include "widgets/residences_field.hpp"
#include "widgets/tag_field.hpp"
#include "widgets/text_detail_field.hpp"

#include <QStringList>
#include <QWidget>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <utility>

Mediator::Mediator(UserQuestions& aQuestions, std::function<void()> aEndApplication)
	: myQuestions(aQuestions)
	, myEndApplication(std::move(aEndApplication)) {
	MainWindowFields fields{};
	fields.personId = new PersonIdField(*this, std::make_unique<PersonIdCommands>());
	fields.title = new TextDetailField(*this, std::make_unique<TitleCommands>());
	fields.firstNames = new TagField(*this, std::make_unique<FirstNamesCommands>());
	fields.titleOfNobility =
		new TextDetailField(*this, std::make_unique<TitleOfNobilityCommands>());
	fields.lastNames = new TagField(*this, std::make_unique<LastNamesCommands>());
	fields.gender = new TextDetailField(
		*this,
		std::make_unique<GenderCommands>(),
		{tr("female"), tr("male"), tr("diverse")});
	fields.dateOfBirth = new TextDetailField(*this, std::make_unique<DateOfBirthCommands>());
	fields.placeOfBirth = new TextDetailField(*this, std::make_unique<PlaceOfBirthCommands>());
	fields.dateOfDeath = new TextDetailField(*this, std::make_unique<DateOfDeathCommands>());
	fields.placeOfDeath = new TextDetailField(*this, std::make_unique<PlaceOfDeathCommands>());
	fields.professions = new TagField(*this, std::make_unique<ProfessionsCommands>());
	fields.placesOfResidence = new ResidencesField(*this, std::make_unique<ResidencesCommands>());
	fields.remarks = new RemarksField(*this, std::make_unique<RemarksCommands>());
	fields.recording =
		new RecordingField(*this, std::make_unique<RecordingCommands>(*this, myQuestions));
	fields.pictures =
		new PicturesField(*this, std::make_unique<PicturesCommands>(*this, myQuestions));
	myWindow = std::make_unique<MainWindow>(
		*this,
		std::make_unique<MenuCommands>(*this, myQuestions),
		fields);
	PrivShowPerson();
	myWindow->show();
}

Mediator::~Mediator() = default;

void
Mediator::Execute(Command& aCommand) {
	aCommand.Execute(myDocument);
}

const PersonFileDocument&
Mediator::Document() const {
	return myDocument;
}

QWidget&
Mediator::Window() {
	return *myWindow;
}

std::optional<std::filesystem::path>
Mediator::PersonFile() const {
	return myPersonFile;
}

void
Mediator::New() {
	myDocument = PersonFileDocument();
	myPersonFile.reset();
	PrivShowPerson();
}

OpenResult
Mediator::Open(const std::filesystem::path& aPersonFile) {
	const OpenResult result = PersonFileDocument::Open(aPersonFile, myDocument);
	if (result == OpenResult::Opened) {
		myPersonFile = aPersonFile;
		PrivShowPerson();
	}
	return result;
}

void
Mediator::SavedTo(const std::filesystem::path& aPersonFile) {
	myPersonFile = aPersonFile;
	myWindow->ShowPersonFile(myPersonFile);
}

void
Mediator::Close() {
	myEndApplication();
}

void
Mediator::MediaChanged() {
	myWindow->ShowMedia(myDocument.Details());
}

void
Mediator::CommitPendingInput() {
	myWindow->CommitPendingInput();
}

void
Mediator::PrivShowPerson() {
	myWindow->Show(myDocument.Details());
	myWindow->ShowPersonFile(myPersonFile);
	myWindow->StartAtTheTop();
}
