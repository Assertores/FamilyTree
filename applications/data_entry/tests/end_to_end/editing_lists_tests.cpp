// End-to-end tests of docs/features/ftr_0010.md, Editing the entries of a list.

#include "editing_lists_tests.hpp"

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
#include <string>

namespace {

using end_to_end::DataEntryTool;
using end_to_end::DiskFolder;
using end_to_end::Json;
using end_to_end::JsonParts;
using end_to_end::JsonTexts;
using end_to_end::Strings;

// A Person File with the given keys, opened in the Data Entry Tool.
void
OpenWith(const DiskFolder& aDisk, DataEntryTool& aTool, const std::string& aKeys) {
	aDisk.Write("19_Anna/data.json", test::PersonFile(19, aKeys));
	aTool.Open(aDisk / "19_Anna/data.json");
}

QJsonObject
Saved(const DiskFolder& aDisk) {
	return Json(aDisk.Read("19_Anna/data.json"));
}

// docs/features/ftr_0010.md#changing-an-entry
bool
AChangedEntryKeepsItsPlace() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenWith(disk, tool, R"("FirstNames": ["Ana", "Maria"])");
	tool.ChangeTag(QStringLiteral("Vornamen:"), 0);
	tool.TypeText(QStringLiteral("Anna"));
	tool.Press(Qt::Key_Return);
	tool.Save();
	CHECK(JsonTexts(Saved(disk), QStringLiteral("FirstNames")), (Strings{"Anna", "Maria"}));
	return true;
}

// docs/features/ftr_0010.md#giving-up-a-change
bool
EscapeKeepsTheOldEntry() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenWith(disk, tool, R"("FirstNames": ["Anna", "Maria"])");
	tool.ChangeTag(QStringLiteral("Vornamen:"), 0);
	tool.TypeText(QStringLiteral("Rosa"));
	tool.Press(Qt::Key_Escape);
	CHECK(tool.Tags(QStringLiteral("Vornamen:")), (Strings{"Anna", "Maria"}));
	return true;
}

// docs/features/ftr_0010.md#an-empty-change
bool
AnEmptyTextKeepsTheOldEntry() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenWith(disk, tool, R"("FirstNames": ["Anna", "Maria"])");
	tool.ChangeTag(QStringLiteral("Vornamen:"), 0);
	tool.Press(Qt::Key_Delete);
	tool.Press(Qt::Key_Return);
	CHECK(tool.Tags(QStringLiteral("Vornamen:")), (Strings{"Anna", "Maria"}));
	return true;
}

// docs/features/ftr_0010.md#removing-an-entry
bool
OnlyTheRemovedEntryIsGone() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenWith(
		disk,
		tool,
		R"("PlaceOfResidence": [{"Name": "Würzburg"}, {"Name": "Bonn"}, {"Name": "Hamburg"}])");
	tool.RemoveRow(QStringLiteral("Wohnorte:"), 1);
	tool.Save();
	CHECK(
		JsonParts(Saved(disk), QStringLiteral("PlaceOfResidence"), QStringLiteral("Name")),
		(Strings{"Würzburg", "Hamburg"}));
	return true;
}

// docs/features/ftr_0010.md#removing-the-last-entry
bool
RemovingTheLastEntryLeavesTheDetailUnknown() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenWith(disk, tool, R"("Profession": ["Näherin"])");
	tool.RemoveTag(QStringLiteral("Berufe:"), 0);
	tool.Save();
	CHECK(tool.Tags(QStringLiteral("Berufe:")), Strings{});
	CHECK(tool.TextWhenEmpty(QStringLiteral("Berufe:")), "unbekannt");
	CHECK(Saved(disk).contains(QStringLiteral("Profession")), false);
	return true;
}

// docs/features/ftr_0010.md#saving-while-an-entry-is-being-changed
bool
AnEntryBeingChangedIsSaved() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenWith(disk, tool, R"("FirstNames": ["Ana"])");
	tool.ChangeTag(QStringLiteral("Vornamen:"), 0);
	tool.TypeText(QStringLiteral("Anna"));
	tool.Save();
	CHECK(JsonTexts(Saved(disk), QStringLiteral("FirstNames")), Strings{"Anna"});
	return true;
}

// docs/features/ftr_0010.md#leaving-a-changed-entry
bool
TheFieldClickedIntoIsTheOneTypedInto() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenWith(disk, tool, R"("FirstNames": ["Ana", "Maria"])");
	tool.ChangeTag(QStringLiteral("Vornamen:"), 0);
	tool.TypeText(QStringLiteral("Anna"));
	tool.ClickInto(QStringLiteral("Titel:"));
	tool.TypeText(QStringLiteral("Dr."));
	tool.Save();
	CHECK(JsonTexts(Saved(disk), QStringLiteral("FirstNames")), (Strings{"Anna", "Maria"}));
	CHECK(Saved(disk).value(QStringLiteral("Title")).toString().toStdString(), "Dr.");
	return true;
}

// docs/features/ftr_0010.md#typing-after-giving-up-a-change
bool
TypingAfterEscapeRemovesNothing() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenWith(disk, tool, R"("FirstNames": ["Anna", "Maria"])");
	tool.ChangeTag(QStringLiteral("Vornamen:"), 0);
	tool.Press(Qt::Key_Escape);
	tool.Press(Qt::Key_Space);
	tool.Press(Qt::Key_Backspace);
	tool.TypeText(QStringLiteral("Rosa"));
	tool.Press(Qt::Key_Return);
	CHECK(tool.Tags(QStringLiteral("Vornamen:")), (Strings{"Anna", "Maria", "Rosa"}));
	return true;
}

// docs/features/ftr_0010.md#changing-an-entry-while-a-new-one-is-typed
bool
AnEntryIsChangedWhileANewOneIsTyped() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenWith(disk, tool, R"("FirstNames": ["Ana"])");
	tool.Type(QStringLiteral("Vornamen:"), QStringLiteral("Maria"));
	tool.ChangeTag(QStringLiteral("Vornamen:"), 0);
	tool.TypeText(QStringLiteral("Anna"));
	tool.Press(Qt::Key_Return);
	CHECK(tool.Tags(QStringLiteral("Vornamen:")), (Strings{"Anna", "Maria"}));
	return true;
}

// docs/features/ftr_0010.md#removing-an-entry-while-another-one-is-changed
bool
AnEntryIsRemovedWhileAnotherOneIsChanged() {
	for (const char* text : {"", "Annemarie Josephine", "A"}) {
		const DiskFolder disk;
		DataEntryTool tool;
		OpenWith(disk, tool, R"("FirstNames": ["Ana", "Maria", "Rosa"])");
		tool.ChangeTag(QStringLiteral("Vornamen:"), 0);
		tool.TypeText(QString::fromLatin1(text));
		tool.RemoveTag(QStringLiteral("Vornamen:"), 1);
		const std::string expected = *text == '\0' ? "Ana" : text;
		CHECK(tool.Tags(QStringLiteral("Vornamen:")), (Strings{expected, "Rosa"}));
	}
	return true;
}

// docs/features/ftr_0010.md#double-clicking-an-entry-that-is-being-changed
bool
AnotherDoubleClickKeepsWhatWasTyped() {
	const DiskFolder disk;
	DataEntryTool tool;
	OpenWith(disk, tool, R"("FirstNames": ["Ana", "Maria"])");
	tool.ChangeTag(QStringLiteral("Vornamen:"), 0);
	tool.TypeText(QStringLiteral("Anna"));
	tool.ChangeTag(QStringLiteral("Vornamen:"), 0);
	tool.Press(Qt::Key_Return);
	CHECK(tool.Tags(QStringLiteral("Vornamen:")), (Strings{"Anna", "Maria"}));
	return true;
}

} // namespace

bool
EditingListsSuite() {
	auto result = SUITE("EditingLists");
	result &= RUN(AChangedEntryKeepsItsPlace);
	result &= RUN(EscapeKeepsTheOldEntry);
	result &= RUN(AnEmptyTextKeepsTheOldEntry);
	result &= RUN(OnlyTheRemovedEntryIsGone);
	result &= RUN(RemovingTheLastEntryLeavesTheDetailUnknown);
	result &= RUN(AnEntryBeingChangedIsSaved);
	result &= RUN(TheFieldClickedIntoIsTheOneTypedInto);
	result &= RUN(TypingAfterEscapeRemovesNothing);
	result &= RUN(AnEntryIsChangedWhileANewOneIsTyped);
	result &= RUN(AnEntryIsRemovedWhileAnotherOneIsChanged);
	result &= RUN(AnotherDoubleClickKeepsWhatWasTyped);
	return result;
}
