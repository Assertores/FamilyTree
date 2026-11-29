// End-to-end tests of docs/features/ftr_0011.md, Noticing that a Person File was changed meanwhile.

#include "changed_meanwhile_tests.hpp"

#include "data_entry_tool.hpp"
#include "person_file_support.hpp"

#include <check.hpp>
#include <support/test_support.hpp>

#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <chrono>
#include <filesystem>
#include <string>

namespace {

using end_to_end::DataEntryTool;
using end_to_end::DiskFolder;
using end_to_end::Json;
using end_to_end::Strings;

const char* const theQuestion =
	"„19_Anna/data.json“ wurde seit dem Öffnen von einem anderen Programm geändert. Beim Speichern "
	"wird diese Änderung ersetzt.";

// A Person File opened in the Data Entry Tool, with a date of death entered but not saved.
void
OpenAnnaAndEnterHerDeath(const DiskFolder& aDisk, DataEntryTool& aTool) {
	aDisk.Write("19_Anna/data.json", test::PersonFile(19, R"("FirstNames": ["Anna"])"));
	aTool.Open(aDisk / "19_Anna/data.json");
	aTool.Enter(QStringLiteral("Sterbedatum:"), QStringLiteral("1921"));
}

// Another program writes a title into that Person File.
void
ChangeTheTitle(const DiskFolder& aDisk) {
	aDisk.Write(
		"19_Anna/data.json",
		test::PersonFile(19, R"("FirstNames": ["Anna"], "Title": "Dr.")"));
}

// A text of that Person File; empty if it has none.
std::string
Saved(const DiskFolder& aDisk, const char* aKey) {
	return Json(aDisk.Read("19_Anna/data.json"))
		.value(QString::fromLatin1(aKey))
		.toString()
		.toStdString();
}

// docs/features/ftr_0011.md#keeping-the-change-of-the-other-program
bool
CancellingKeepsTheChangeOfTheOtherProgram() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenAnnaAndEnterHerDeath(disk, tool);
	ChangeTheTitle(disk);
	tool.Answer(QStringLiteral("Abbrechen"));
	tool.Save();
	CHECK(tool.Messages(), Strings{theQuestion});
	CHECK(Saved(disk, "Title"), "Dr.");
	CHECK(Saved(disk, "DateOfDeath"), "");
	CHECK(tool.TextOf(QStringLiteral("Sterbedatum:")), "1921");
	return true;
}

// docs/features/ftr_0011.md#replacing-the-change-of-the-other-program
bool
ReplacingWritesTheForm() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenAnnaAndEnterHerDeath(disk, tool);
	ChangeTheTitle(disk);
	tool.Answer(QStringLiteral("Ersetzen"));
	tool.Save();
	CHECK(tool.Messages(), Strings{theQuestion});
	CHECK(Saved(disk, "Title"), "");
	CHECK(Saved(disk, "DateOfDeath"), "1921");
	return true;
}

// docs/features/ftr_0011.md#saving-again-after-replacing
bool
SavingAgainAfterReplacingDoesNotAsk() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenAnnaAndEnterHerDeath(disk, tool);
	ChangeTheTitle(disk);
	tool.Answer(QStringLiteral("Ersetzen"));
	tool.Save();
	tool.Enter(QStringLiteral("Titel:"), QStringLiteral("Prof."));
	tool.Save();
	CHECK(tool.Messages(), Strings{theQuestion});
	CHECK(Saved(disk, "Title"), "Prof.");
	return true;
}

// docs/features/ftr_0011.md#saving-a-person-file-that-was-not-changed
bool
SavingAnUnchangedPersonFileDoesNotAsk() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenAnnaAndEnterHerDeath(disk, tool);
	tool.Save();
	tool.Enter(QStringLiteral("Titel:"), QStringLiteral("Dr."));
	tool.Save();
	CHECK(tool.Messages(), Strings{});
	CHECK(Saved(disk, "Title"), "Dr.");
	CHECK(Saved(disk, "DateOfDeath"), "1921");
	return true;
}

// docs/features/ftr_0011.md#written-again-with-the-same-content
bool
TheSameContentWrittenAgainDoesNotAsk() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenAnnaAndEnterHerDeath(disk, tool);
	disk.Write("19_Anna/data.json", disk.Read("19_Anna/data.json"));
	// So that its date differs, however coarse the dates of the disk are.
	std::filesystem::last_write_time(
		disk / "19_Anna/data.json",
		std::filesystem::file_time_type::clock::now() + std::chrono::hours(1));
	tool.Save();
	CHECK(tool.Messages(), Strings{});
	CHECK(Saved(disk, "DateOfDeath"), "1921");
	return true;
}

// docs/features/ftr_0011.md#deleted-meanwhile
bool
ADeletedPersonFileIsSavedWithoutAQuestion() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenAnnaAndEnterHerDeath(disk, tool);
	std::filesystem::remove(disk / "19_Anna/data.json");
	tool.Save();
	CHECK(tool.Messages(), Strings{});
	CHECK(Saved(disk, "DateOfDeath"), "1921");
	return true;
}

// docs/features/ftr_0011.md#closing-with-a-person-file-that-was-changed-meanwhile
bool
CancellingWhileClosingKeepsTheWindowOpen() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenAnnaAndEnterHerDeath(disk, tool);
	ChangeTheTitle(disk);
	tool.Answer(QStringLiteral("Speichern"));
	tool.Answer(QStringLiteral("Abbrechen"));
	tool.Close();
	CHECK(
		tool.Messages(),
		(Strings{
			"Die Änderungen an „19_Anna/data.json“ sind noch nicht gespeichert.",
			theQuestion}));
	CHECK(tool.HasEnded(), false);
	CHECK(tool.TextOf(QStringLiteral("Sterbedatum:")), "1921");
	CHECK(Saved(disk, "Title"), "Dr.");
	return true;
}

} // namespace

bool
ChangedMeanwhileSuite() {
	auto result = SUITE("ChangedMeanwhile");
	result &= RUN(CancellingKeepsTheChangeOfTheOtherProgram);
	result &= RUN(ReplacingWritesTheForm);
	result &= RUN(SavingAgainAfterReplacingDoesNotAsk);
	result &= RUN(SavingAnUnchangedPersonFileDoesNotAsk);
	result &= RUN(TheSameContentWrittenAgainDoesNotAsk);
	result &= RUN(ADeletedPersonFileIsSavedWithoutAQuestion);
	result &= RUN(CancellingWhileClosingKeepsTheWindowOpen);
	return result;
}
