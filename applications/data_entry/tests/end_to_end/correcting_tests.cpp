// End-to-end tests of docs/features/ftr_0008.md, Correcting a Person.

#include "correcting_tests.hpp"

#include "data_entry_tool.hpp"
#include "person_file_support.hpp"

#include <check.hpp>
#include <support/test_support.hpp>

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QPushButton>
#include <QString>
#include <Qt>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>

namespace {

using end_to_end::DataEntryTool;
using end_to_end::DiskFolder;
using end_to_end::Json;
using end_to_end::Strings;

// A Person File opened in the Data Entry Tool, with a date of death entered but not saved.
void
OpenAnnaAndEnterHerDeath(const DiskFolder& aDisk, DataEntryTool& aTool) {
	aDisk.Write("19_Anna/data.json", test::PersonFile(19, R"("FirstNames": ["Anna"])"));
	aTool.Open(aDisk / "19_Anna/data.json");
	aTool.Enter(QStringLiteral("Sterbedatum:"), QStringLiteral("1921"));
}

// The question about the unsaved changes of that Person File.
const char* const theUnsavedChanges =
	"Die Änderungen an „19_Anna/data.json“ sind noch nicht gespeichert.";

// docs/features/ftr_0008.md#adding-a-date-of-death
bool
AnAddedDetailLeavesTheOthersUnchanged() {
	const DiskFolder disk;
	DataEntryTool tool;
	disk.Write(
		"19_Anna/data.json",
		test::PersonFile(19, R"("FirstNames": ["Anna"], "PlaceOfBirth": "Würzburg")"));
	QJsonObject expected = Json(disk.Read("19_Anna/data.json"));
	expected.insert(QStringLiteral("DateOfDeath"), QStringLiteral("1921"));
	tool.Open(disk / "19_Anna/data.json");
	tool.Enter(QStringLiteral("Sterbedatum:"), QStringLiteral("1921"));
	tool.Save();
	CHECK(Json(disk.Read("19_Anna/data.json")) == expected, true);
	return true;
}

// docs/features/ftr_0008.md#keeping-unknown-keys
bool
AnUnknownKeyIsKept() {
	const DiskFolder disk;
	DataEntryTool tool;
	disk.Write("19_Anna/data.json", test::PersonFile(19, R"("death": "04.05.1796")"));
	tool.Open(disk / "19_Anna/data.json");
	tool.Save();
	CHECK(
		Json(disk.Read("19_Anna/data.json"))
			.value(QStringLiteral("death"))
			.toString()
			.toStdString(),
		"04.05.1796");
	return true;
}

// docs/features/ftr_0008.md#a-detail-known-not-to-exist
bool
ADetailKnownNotToExistIsShownAsSuch() {
	const DiskFolder disk;
	DataEntryTool tool;
	disk.Write("19_Anna/data.json", test::PersonFile(19, R"("Title": "")"));
	tool.Open(disk / "19_Anna/data.json");
	CHECK(tool.IsMarkedNotExisting(QStringLiteral("Titel:")), true);
	CHECK(tool.TextWhenEmpty(QStringLiteral("Titel:")), "gibt es nicht");
	return true;
}

// docs/features/ftr_0008.md#clearing-a-detail
bool
AClearedDetailIsLeftOut() {
	const DiskFolder disk;
	DataEntryTool tool;
	disk.Write(
		"19_Anna/data.json",
		test::PersonFile(19, R"("FirstNames": ["Anna"], "DateOfDeath": "1921")"));
	QJsonObject expected = Json(disk.Read("19_Anna/data.json"));
	expected.remove(QStringLiteral("DateOfDeath"));
	tool.Open(disk / "19_Anna/data.json");
	tool.Type(QStringLiteral("Sterbedatum:"), QStringLiteral(""));
	tool.Press(Qt::Key_A, Qt::ControlModifier);
	tool.Press(Qt::Key_Delete);
	tool.Save();
	CHECK(Json(disk.Read("19_Anna/data.json")) == expected, true);
	return true;
}

// docs/features/ftr_0008.md#a-value-of-the-wrong-type
bool
AValueOfTheWrongTypeIsKept() {
	const DiskFolder disk;
	DataEntryTool tool;
	disk.Write("19_Anna/data.json", test::PersonFile(19, R"("Title": 5)"));
	tool.Open(disk / "19_Anna/data.json");
	tool.Enter(QStringLiteral("Sterbedatum:"), QStringLiteral("1921"));
	tool.Save();
	const QJsonObject object = Json(disk.Read("19_Anna/data.json"));
	CHECK(object.value(QStringLiteral("Title")) == QJsonValue(5), true);
	CHECK(object.value(QStringLiteral("DateOfDeath")).toString().toStdString(), "1921");
	return true;
}

// docs/features/ftr_0008.md#opening-a-person-file-with-values-that-cannot-be-shown
bool
ValuesThatCannotBeShownAreReported() {
	const DiskFolder disk;
	DataEntryTool tool;
	const std::string keys = R"("Title": 5, "Images": ["a.jpg", 5], "LastNames": ["Huber"])";
	disk.Write("19_Anna/data.json", test::PersonFile(19, keys));
	const std::string before = disk.Read("19_Anna/data.json");
	tool.Open(disk / "19_Anna/data.json");
	CHECK(
		tool.Messages(),
		Strings{"„19_Anna/data.json“ enthält Angaben, die nicht angezeigt werden können: Titel, "
				"Bilder. Sie bleiben erhalten, solange in diesen Feldern nichts eingetragen wird; "
				"ein neuer Eintrag ersetzt sie."});
	CHECK(tool.Tags(QStringLiteral("Nachnamen:")), Strings{"Huber"});
	CHECK(disk.Read("19_Anna/data.json"), before);
	return true;
}

// docs/features/ftr_0008.md#a-person-file-of-an-unsupported-format-version
bool
AnotherFormatVersionIsNotOpened() {
	const DiskFolder disk;
	DataEntryTool tool;
	disk.Write(
		"19_Anna/data.json",
		R"({"Version": ")" + std::string(test::theOldPersonFileVersion)
			+ R"(", "Id": 19, "FirstNames": ["Anna"]})");
	tool.Open(disk / "19_Anna/data.json");
	CHECK(tool.TextOf(QStringLiteral("Personen-ID:")), "");
	CHECK(tool.Tags(QStringLiteral("Vornamen:")), Strings{});
	return true;
}

// docs/features/ftr_0008.md#opening-a-file-that-is-no-person-file
bool
AFileThatIsNoPersonFileIsReported() {
	const DiskFolder disk;
	DataEntryTool tool;
	disk.Write("19_Anna/data.json", "[1, 2]");
	tool.Open(disk / "19_Anna/data.json");
	CHECK(
		tool.Messages(),
		Strings{"„19_Anna/data.json“ ist keine Personendatei und kann nicht geöffnet werden."});
	CHECK(tool.TextOf(QStringLiteral("Personen-ID:")), "");
	return true;
}

// docs/features/ftr_0008.md#opening-a-file-that-cannot-be-read
bool
AFileThatCannotBeReadIsReportedAndKeepsTheForm() {
	const DiskFolder disk;
	DataEntryTool tool;
	const auto personFile = disk / "19_Karl/data.json";
	disk.Write("19_Karl/data.json", test::PersonFile(19));
	std::filesystem::permissions(personFile, std::filesystem::perms::none);
	// Windows, and a user who may read everything, need another obstacle.
	if (std::ifstream(personFile).is_open()) {
		std::filesystem::remove(personFile);
		std::filesystem::create_directory(personFile);
	}
	tool.Enter(QStringLiteral("Vornamen:"), QStringLiteral("Anna"));
	tool.Answer(QStringLiteral("Verwerfen"));
	tool.Open(personFile);
	CHECK(
		tool.Messages(),
		(Strings{
			"Die neue Person ist noch nicht gespeichert.",
			"„19_Karl/data.json“ konnte nicht gelesen werden. Prüfen Sie, ob Sie die Datei öffnen "
			"dürfen."}));
	CHECK(tool.TextOf(QStringLiteral("Personen-ID:")), "");
	CHECK(tool.Tags(QStringLiteral("Vornamen:")), Strings{"Anna"});
	return true;
}

// docs/features/ftr_0008.md#leaving-unsaved-changes
bool
ClosingWithUnsavedChangesAsks() {
	const DiskFolder disk;
	std::string before;
	{
		DataEntryTool tool;
		OpenAnnaAndEnterHerDeath(disk, tool);
		before = disk.Read("19_Anna/data.json");
		tool.Answer(QStringLiteral("Abbrechen"));
		tool.Close();
		CHECK(tool.Messages(), Strings{theUnsavedChanges});
		CHECK(tool.HasEnded(), false);
		CHECK(tool.TextOf(QStringLiteral("Sterbedatum:")), "1921");
		tool.Answer(QStringLiteral("Verwerfen"));
		tool.Close();
		CHECK(tool.HasEnded(), true);
		CHECK(disk.Read("19_Anna/data.json"), before);
	}
	DataEntryTool tool;
	OpenAnnaAndEnterHerDeath(disk, tool);
	tool.Answer(QStringLiteral("Speichern"));
	tool.Close();
	CHECK(tool.HasEnded(), true);
	CHECK(
		Json(disk.Read("19_Anna/data.json"))
			.value(QStringLiteral("DateOfDeath"))
			.toString()
			.toStdString(),
		"1921");
	return true;
}

// docs/features/ftr_0008.md#new-with-unsaved-changes
bool
NewWithUnsavedChangesAsks() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenAnnaAndEnterHerDeath(disk, tool);
	tool.Answer(QStringLiteral("Abbrechen"));
	tool.New();
	CHECK(tool.Messages(), Strings{theUnsavedChanges});
	CHECK(tool.TextOf(QStringLiteral("Sterbedatum:")), "1921");
	return true;
}

// docs/features/ftr_0008.md#open-with-unsaved-changes
bool
OpenWithUnsavedChangesAsksBeforeTheFileDialog() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenAnnaAndEnterHerDeath(disk, tool);
	const int dialogsBefore = tool.FileDialogCount();
	tool.Answer(QStringLiteral("Abbrechen"));
	tool.Open(disk / "19_Anna/data.json");
	CHECK(tool.Messages(), Strings{theUnsavedChanges});
	CHECK(tool.FileDialogCount(), dialogsBefore);
	CHECK(tool.TextOf(QStringLiteral("Sterbedatum:")), "1921");
	return true;
}

// docs/features/ftr_0008.md#cancelling-the-folder-dialog-while-leaving
bool
CancellingTheFolderDialogKeepsTheWindowOpen() {
	DataEntryTool tool;
	tool.Enter(QStringLiteral("Personen-ID:"), QStringLiteral("19"));
	tool.Enter(QStringLiteral("Vornamen:"), QStringLiteral("Anna"));
	tool.Answer(QStringLiteral("Speichern"));
	tool.Choose(std::nullopt);
	tool.Close();
	CHECK(tool.FileDialogCount(), 1);
	CHECK(tool.HasEnded(), false);
	CHECK(tool.TextOf(QStringLiteral("Personen-ID:")), "19");
	CHECK(tool.Tags(QStringLiteral("Vornamen:")), Strings{"Anna"});
	return true;
}

} // namespace

bool
CorrectingSuite() {
	auto result = SUITE("Correcting");
	result &= RUN(AnAddedDetailLeavesTheOthersUnchanged);
	result &= RUN(AnUnknownKeyIsKept);
	result &= RUN(ADetailKnownNotToExistIsShownAsSuch);
	result &= RUN(AClearedDetailIsLeftOut);
	result &= RUN(AValueOfTheWrongTypeIsKept);
	result &= RUN(ValuesThatCannotBeShownAreReported);
	result &= RUN(AnotherFormatVersionIsNotOpened);
	result &= RUN(AFileThatIsNoPersonFileIsReported);
	result &= RUN(AFileThatCannotBeReadIsReportedAndKeepsTheForm);
	result &= RUN(ClosingWithUnsavedChangesAsks);
	result &= RUN(NewWithUnsavedChangesAsks);
	result &= RUN(OpenWithUnsavedChangesAsksBeforeTheFileDialog);
	result &= RUN(CancellingTheFolderDialogKeepsTheWindowOpen);
	return result;
}
