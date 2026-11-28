// End-to-end tests of docs/features/ftr_0007.md, Entering a new Person.

#include "entering_tests.hpp"

#include "data_entry_tool.hpp"
#include "person_file_support.hpp"

#include <check.hpp>
#include <family_tree/api.h>
#include <support/test_support.hpp>

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QPushButton>
#include <QString>
#include <Qt>
#include <filesystem>
#include <optional>
#include <string>

namespace {

using end_to_end::DataEntryTool;
using end_to_end::DiskFolder;
using end_to_end::Json;
using end_to_end::JsonTexts;
using end_to_end::Strings;

// A form of a Person never saved, with the Person Id 19 and the first name "Anna".
void
EnterAnna(DataEntryTool& aTool) {
	aTool.Enter(QStringLiteral("Personen-ID:"), QStringLiteral("19"));
	aTool.Enter(QStringLiteral("Vornamen:"), QStringLiteral("Anna"));
}

// docs/features/ftr_0007.md#recording-a-person
bool
ARecordedPersonHasExactlyTheEnteredDetails() {
	const DiskFolder disk;
	DataEntryTool tool;
	tool.Enter(QStringLiteral("Personen-ID:"), QStringLiteral("19"));
	tool.Enter(QStringLiteral("Vornamen:"), QStringLiteral("Anna"));
	tool.Enter(QStringLiteral("Vornamen:"), QStringLiteral("Maria"));
	tool.Enter(QStringLiteral("Nachnamen:"), QStringLiteral("Huber"));
	tool.Enter(QStringLiteral("Geburtsdatum:"), QStringLiteral("um 1850"));
	tool.SaveIn(disk / "19_Anna_Huber");
	CHECK(tool.Messages(), Strings{});
	// A Data Folder without a Relations File opens with a warning.
	disk.Write("relations.csv", test::RelationsFile({}));
	test::ContextGuard context;
	CHECK(end_to_end::OpenDataFolder(disk.Path(), context), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 19, &person, nullptr), FT_OK);
	CHECK(test::Texts(person->firstNames), (Strings{"Anna", "Maria"}));
	CHECK(test::Texts(person->lastNames), Strings{"Huber"});
	CHECK(test::Text(person->dateOfBirth), "um 1850");
	// CHECK returns early, which the loop of an algorithm could not.
	// NOLINTNEXTLINE(readability-use-anyofallof)
	for (const char* other : {
			 person->title,
			 person->titleOfNobility,
			 person->gender,
			 person->placeOfBirth,
			 person->dateOfDeath,
			 person->placeOfDeath,
			 person->professions.items[0],
			 person->placesOfResidence.items[0].name,
			 person->remarks.items[0],
		 }) {
		CHECK(end_to_end::IsMissing(context.Get(), other), true);
	}
	return true;
}

// docs/features/ftr_0007.md#umlauts
bool
AnUmlautIsKept() {
	const DiskFolder disk;
	DataEntryTool tool;
	tool.Enter(QStringLiteral("Personen-ID:"), QStringLiteral("19"));
	tool.Enter(QStringLiteral("Geburtsort:"), QStringLiteral("Würzburg"));
	tool.SaveIn(disk / "19_Anna");
	// A Data Folder without a Relations File opens with a warning.
	disk.Write("relations.csv", test::RelationsFile({}));
	test::ContextGuard context;
	CHECK(end_to_end::OpenDataFolder(disk.Path(), context), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 19, &person, nullptr), FT_OK);
	CHECK(test::Text(person->placeOfBirth), "Würzburg");
	return true;
}

// docs/features/ftr_0007.md#remarks-with-several-lines
bool
ARemarkKeepsItsLines() {
	const DiskFolder disk;
	DataEntryTool tool;
	tool.Enter(QStringLiteral("Personen-ID:"), QStringLiteral("19"));
	tool.Type(QStringLiteral("Bemerkungen:"), QStringLiteral("Erste Zeile"));
	tool.Press(Qt::Key_Return);
	tool.Press(Qt::Key_Return);
	tool.TypeText(QStringLiteral("Zweite Zeile"));
	tool.SaveIn(disk / "19_Anna");
	const Strings lines{"Erste Zeile", "", "Zweite Zeile"};
	CHECK(JsonTexts(Json(disk.Read("19_Anna/data.json")), QStringLiteral("Remarks")), lines);
	// A Data Folder without a Relations File opens with a warning.
	disk.Write("relations.csv", test::RelationsFile({}));
	test::ContextGuard context;
	CHECK(end_to_end::OpenDataFolder(disk.Path(), context), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 19, &person, nullptr), FT_OK);
	CHECK(test::Texts(person->remarks), lines);
	return true;
}

// docs/features/ftr_0007.md#recording-that-a-detail-does-not-exist
bool
AMarkedDetailIsPresentAndEmpty() {
	const DiskFolder disk;
	DataEntryTool tool;
	EnterAnna(tool);
	tool.ToggleNotExisting(QStringLiteral("Adelstitel:"));
	tool.ToggleNotExisting(QStringLiteral("Berufe:"));
	tool.SaveIn(disk / "19_Anna");
	const QJsonObject object = Json(disk.Read("19_Anna/data.json"));
	CHECK(object.value(QStringLiteral("TitleOfNobility")) == QJsonValue(QString()), true);
	CHECK(object.value(QStringLiteral("Profession")) == QJsonValue(QJsonArray()), true);
	// A Data Folder without a Relations File opens with a warning.
	disk.Write("relations.csv", test::RelationsFile({}));
	test::ContextGuard context;
	CHECK(end_to_end::OpenDataFolder(disk.Path(), context), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 19, &person, nullptr), FT_OK);
	CHECK(test::Text(person->titleOfNobility), "");
	CHECK(end_to_end::IsMissing(context.Get(), person->titleOfNobility), false);
	CHECK(person->professions.count, 0U);
	CHECK(end_to_end::IsMissing(context.Get(), person->professions.items[0]), false);
	return true;
}

// docs/features/ftr_0007.md#a-field-left-empty
bool
AFieldLeftEmptyIsMissing() {
	const DiskFolder disk;
	DataEntryTool tool;
	EnterAnna(tool);
	tool.SaveIn(disk / "19_Anna");
	CHECK(Json(disk.Read("19_Anna/data.json")).contains(QStringLiteral("DateOfDeath")), false);
	// A Data Folder without a Relations File opens with a warning.
	disk.Write("relations.csv", test::RelationsFile({}));
	test::ContextGuard context;
	CHECK(end_to_end::OpenDataFolder(disk.Path(), context), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 19, &person, nullptr), FT_OK);
	CHECK(end_to_end::IsMissing(context.Get(), person->dateOfDeath), true);
	return true;
}

// docs/features/ftr_0007.md#choosing-where-to-save
bool
ThePersonFileIsWrittenIntoTheChosenFolder() {
	const DiskFolder disk;
	DataEntryTool tool;
	EnterAnna(tool);
	tool.SaveIn(disk / "Familie/19_Anna");
	CHECK(std::filesystem::exists(disk / "Familie/19_Anna/data.json"), true);
	return true;
}

// docs/features/ftr_0007.md#adding-media
bool
AChosenPictureIsReferredToRelativeToThePersonFolder() {
	const DiskFolder disk;
	DataEntryTool tool;
	disk.Write("19_Anna/Bilder/hochzeit.jpg", "");
	EnterAnna(tool);
	tool.SaveIn(disk / "19_Anna");
	tool.Choose(disk / "19_Anna/Bilder/hochzeit.jpg");
	tool.Click(tool.ButtonBelow(QStringLiteral("Bilder:")));
	tool.Save();
	CHECK(tool.Messages(), Strings{});
	CHECK(
		JsonTexts(Json(disk.Read("19_Anna/data.json")), QStringLiteral("Images")),
		Strings{"Bilder/hochzeit.jpg"});
	return true;
}

// docs/features/ftr_0007.md#media-before-the-first-save
bool
TheMediaCannotBeUsedBeforeTheFirstSave() {
	const DataEntryTool tool;
	CHECK(tool.ButtonBelow(QStringLiteral("Aufnahme:"))->isEnabled(), false);
	CHECK(tool.ButtonBelow(QStringLiteral("Bilder:"))->isEnabled(), false);
	return true;
}

// docs/features/ftr_0007.md#a-name-without-enter
bool
ANameTypedWithoutEnterIsSaved() {
	const DiskFolder disk;
	DataEntryTool tool;
	tool.Enter(QStringLiteral("Personen-ID:"), QStringLiteral("19"));
	tool.Type(QStringLiteral("Vornamen:"), QStringLiteral("Anna"));
	tool.SaveIn(disk / "19_Anna");
	CHECK(
		JsonTexts(Json(disk.Read("19_Anna/data.json")), QStringLiteral("FirstNames")),
		Strings{"Anna"});
	return true;
}

// docs/features/ftr_0007.md#a-place-of-residence-with-only-a-name
bool
APlaceOfResidenceNeedsOnlyAName() {
	const DiskFolder disk;
	DataEntryTool tool;
	tool.Enter(QStringLiteral("Personen-ID:"), QStringLiteral("19"));
	tool.Click(tool.ButtonBelow(QStringLiteral("Wohnorte:")));
	tool.TypeText(QStringLiteral("Würzburg"));
	tool.SaveIn(disk / "19_Anna");
	const QJsonArray residences =
		Json(disk.Read("19_Anna/data.json")).value(QStringLiteral("PlaceOfResidence")).toArray();
	CHECK(residences.size(), 1);
	CHECK(
		residences.at(0).toObject().value(QStringLiteral("Name")).toString().toStdString(),
		"Würzburg");
	CHECK(residences.at(0).toObject().contains(QStringLiteral("StartDate")), false);
	CHECK(residences.at(0).toObject().contains(QStringLiteral("EndDate")), false);
	return true;
}

// docs/features/ftr_0007.md#taking-back-that-a-detail-does-not-exist
bool
AMarkTakenBackLeavesTheDetailOut() {
	const DiskFolder disk;
	DataEntryTool tool;
	tool.Enter(QStringLiteral("Personen-ID:"), QStringLiteral("19"));
	tool.ToggleNotExisting(QStringLiteral("Adelstitel:"));
	CHECK(tool.IsMarkedNotExisting(QStringLiteral("Adelstitel:")), true);
	tool.ToggleNotExisting(QStringLiteral("Adelstitel:"));
	tool.SaveIn(disk / "19_Anna");
	CHECK(Json(disk.Read("19_Anna/data.json")).contains(QStringLiteral("TitleOfNobility")), false);
	return true;
}

// docs/features/ftr_0007.md#saving-again
bool
SavingAgainAsksForNoFolder() {
	const DiskFolder disk;
	DataEntryTool tool;
	EnterAnna(tool);
	tool.SaveIn(disk / "19_Anna");
	CHECK(tool.FileDialogCount(), 1);
	tool.Enter(QStringLiteral("Sterbedatum:"), QStringLiteral("1921"));
	tool.Save();
	CHECK(tool.FileDialogCount(), 1);
	CHECK(
		Json(disk.Read("19_Anna/data.json"))
			.value(QStringLiteral("DateOfDeath"))
			.toString()
			.toStdString(),
		"1921");
	return true;
}

// docs/features/ftr_0007.md#reaching-a-field-from-the-keyboard
bool
AltAndALetterLeadToAField() {
	DataEntryTool tool;
	tool.Press(Qt::Key_V, Qt::AltModifier);
	tool.TypeText(QStringLiteral("Anna"));
	CHECK(tool.TextOf(QStringLiteral("Vornamen:")), "Anna");
	return true;
}

// docs/features/ftr_0007.md#the-runtime-dependencies
bool
AboutShowsTheRuntimeDependenciesAndTheirLicenses() {
	DataEntryTool tool;
	tool.ChooseInMenu(QStringLiteral("Hilfe"), QStringLiteral("Über …"));
	CHECK(tool.Messages().size(), 1U);
	const std::string& message = tool.Messages().front();
	CHECK(message.find("Qt") != std::string::npos, true);
	CHECK(message.find("GNU Lesser General Public License, Version 3") != std::string::npos, true);
	CHECK(message.find("Microsoft Visual C++ Runtime") != std::string::npos, true);
	CHECK(message.find("Microsoft-Software-Lizenzbedingungen") != std::string::npos, true);
	return true;
}

// docs/features/ftr_0007.md#saving-without-a-person-id
bool
SavingWithoutAPersonIdAsksForOne() {
	const DiskFolder disk;
	DataEntryTool tool;
	tool.Enter(QStringLiteral("Vornamen:"), QStringLiteral("Anna"));
	tool.SaveIn(disk / "19_Anna");
	CHECK(
		tool.Messages(),
		Strings{"Bitte geben Sie eine Personen-ID ein. Ohne sie kann die Person nicht gespeichert "
				"werden."});
	CHECK(disk.IsEmpty(), true);
	return true;
}

// docs/features/ftr_0007.md#saving-with-a-person-id-already-in-use
bool
AUsedPersonIdIsSavedOnlyIfTheUserChoosesTo() {
	const DiskFolder disk;
	DataEntryTool tool;
	disk.Write("7_Karl_Huber/data.json", test::PersonFile(7));
	tool.Enter(QStringLiteral("Personen-ID:"), QStringLiteral("7"));
	tool.Enter(QStringLiteral("Vornamen:"), QStringLiteral("Anna"));
	tool.Answer(QStringLiteral("Abbrechen"));
	tool.SaveIn(disk / "8_Anna");
	const std::string message =
		"Die Personen-ID 7 wird schon von „7_Karl_Huber/data.json“ verwendet. Jede Person braucht "
		"eine eigene Personen-ID.";
	CHECK(tool.Messages(), Strings{message});
	CHECK(std::filesystem::exists(disk / "8_Anna/data.json"), false);
	tool.Answer(QStringLiteral("Trotzdem speichern"));
	tool.SaveIn(disk / "8_Anna");
	CHECK(tool.Messages(), (Strings{message, message}));
	CHECK(std::filesystem::exists(disk / "8_Anna/data.json"), true);
	return true;
}

// docs/features/ftr_0007.md#saving-into-a-person-folder-that-is-already-used
bool
APersonFileIsReplacedOnlyIfTheUserChoosesTo() {
	const DiskFolder disk;
	DataEntryTool tool;
	disk.Write("7_Karl_Huber/data.json", test::PersonFile(7));
	EnterAnna(tool);
	tool.Answer(QStringLiteral("Abbrechen"));
	tool.SaveIn(disk / "7_Karl_Huber");
	const std::string message =
		"„7_Karl_Huber/data.json“ gibt es schon. Beim Speichern wird die Person darin ersetzt.";
	CHECK(tool.Messages(), Strings{message});
	CHECK(disk.Read("7_Karl_Huber/data.json"), test::PersonFile(7));
	tool.Answer(QStringLiteral("Ersetzen"));
	tool.SaveIn(disk / "7_Karl_Huber");
	CHECK(tool.Messages(), (Strings{message, message}));
	CHECK(Json(disk.Read("7_Karl_Huber/data.json")).value(QStringLiteral("Id")).toInt(), 19);
	return true;
}

// docs/features/ftr_0007.md#choosing-media-outside-the-person-folder
bool
APictureOutsideThePersonFolderIsNotAdded() {
	const DiskFolder disk;
	DataEntryTool tool;
	disk.Write("hochzeit.jpg", "");
	EnterAnna(tool);
	tool.SaveIn(disk / "19_Anna");
	tool.Choose(disk / "hochzeit.jpg");
	tool.Click(tool.ButtonBelow(QStringLiteral("Bilder:")));
	CHECK(
		tool.Messages(),
		Strings{"„hochzeit.jpg“ liegt nicht im Ordner „19_Anna“. Kopieren Sie die Datei zuerst in "
				"diesen Ordner und wählen Sie sie dann dort aus."});
	tool.Save();
	CHECK(Json(disk.Read("19_Anna/data.json")).contains(QStringLiteral("Images")), false);
	return true;
}

// docs/features/ftr_0007.md#saving-fails
bool
AFailedSaveIsReportedAndKeepsTheForm() {
	const DiskFolder disk;
	DataEntryTool tool;
	// A file where the Person Folder would have to be, which fails on every operating system.
	disk.Write("19_Anna", "not a folder");
	EnterAnna(tool);
	tool.SaveIn(disk / "19_Anna");
	CHECK(
		tool.Messages(),
		Strings{"„19_Anna/data.json“ konnte nicht gespeichert werden. Prüfen Sie, ob der Ordner "
				"beschreibbar ist und der Datenträger nicht voll ist. Ihre Eingaben sind noch im "
				"Formular."});
	CHECK(tool.TextOf(QStringLiteral("Personen-ID:")), "19");
	CHECK(tool.Tags(QStringLiteral("Vornamen:")), Strings{"Anna"});
	return true;
}

// docs/features/ftr_0007.md#cancelling-the-folder-dialog
bool
CancellingTheFolderDialogKeepsTheForm() {
	const DiskFolder disk;
	DataEntryTool tool;
	EnterAnna(tool);
	tool.Choose(std::nullopt);
	tool.Save();
	CHECK(tool.FileDialogCount(), 1);
	CHECK(disk.IsEmpty(), true);
	CHECK(tool.TextOf(QStringLiteral("Personen-ID:")), "19");
	CHECK(tool.Tags(QStringLiteral("Vornamen:")), Strings{"Anna"});
	return true;
}

} // namespace

bool
EnteringSuite() {
	auto result = SUITE("Entering");
	result &= RUN(ARecordedPersonHasExactlyTheEnteredDetails);
	result &= RUN(AnUmlautIsKept);
	result &= RUN(ARemarkKeepsItsLines);
	result &= RUN(AMarkedDetailIsPresentAndEmpty);
	result &= RUN(AFieldLeftEmptyIsMissing);
	result &= RUN(ThePersonFileIsWrittenIntoTheChosenFolder);
	result &= RUN(AChosenPictureIsReferredToRelativeToThePersonFolder);
	result &= RUN(TheMediaCannotBeUsedBeforeTheFirstSave);
	result &= RUN(ANameTypedWithoutEnterIsSaved);
	result &= RUN(APlaceOfResidenceNeedsOnlyAName);
	result &= RUN(AMarkTakenBackLeavesTheDetailOut);
	result &= RUN(SavingAgainAsksForNoFolder);
	result &= RUN(AltAndALetterLeadToAField);
	result &= RUN(AboutShowsTheRuntimeDependenciesAndTheirLicenses);
	result &= RUN(SavingWithoutAPersonIdAsksForOne);
	result &= RUN(AUsedPersonIdIsSavedOnlyIfTheUserChoosesTo);
	result &= RUN(APersonFileIsReplacedOnlyIfTheUserChoosesTo);
	result &= RUN(APictureOutsideThePersonFolderIsNotAdded);
	result &= RUN(AFailedSaveIsReportedAndKeepsTheForm);
	result &= RUN(CancellingTheFolderDialogKeepsTheForm);
	return result;
}
