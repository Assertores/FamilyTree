// Unit tests of the Person File reader and writer of the Data Entry Tool. Saved files are read
// back through the Library, which is what the Person Files are written for.

#include "person_file_document_tests.hpp"

#include <check.hpp>
#include <family_tree/api.h>
#include <person_file_document.hpp>
#include <support/test_support.hpp>

#include <cctype>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

// For check.hpp, which prints the values that differ. It finds this operator by argument-dependent
// lookup in the namespace of OpenResult, which an anonymous namespace would hide.
// NOLINTBEGIN(misc-use-anonymous-namespace)
static std::ostream&
operator<<(std::ostream& aStream, OpenResult aResult) {
	// NOLINTEND(misc-use-anonymous-namespace)
	switch (aResult) {
	case OpenResult::Opened:
		return aStream << "Opened";
	case OpenResult::Unreadable:
		return aStream << "Unreadable";
	case OpenResult::NoPersonFile:
		return aStream << "NoPersonFile";
	case OpenResult::OtherFormatVersion:
		return aStream << "OtherFormatVersion";
	}
	return aStream << "OpenResult " << static_cast<int>(aResult);
}

namespace {

using Strings = std::vector<std::string>;

// Opens a Person File that the test expects to open.
std::optional<PersonFileDocument>
Reopen(const std::filesystem::path& aPath) {
	PersonFileDocument document;
	if (PersonFileDocument::Open(aPath, document) != OpenResult::Opened) {
		return std::nullopt;
	}
	return document;
}

// A Data Folder in the temporary folder of the operating system, removed again afterwards.
class DiskFolder {
public:
	DiskFolder()
		: myPath(std::filesystem::temp_directory_path() / "family_tree_data_entry_test") {
		std::filesystem::remove_all(myPath);
		std::filesystem::create_directories(myPath);
		Write("relations.csv", test::RelationsFile({}));
	}
	DiskFolder(const DiskFolder&) = delete;
	DiskFolder& operator=(const DiskFolder&) = delete;
	DiskFolder(DiskFolder&&) = delete;
	DiskFolder& operator=(DiskFolder&&) = delete;
	// Only running out of memory can still throw here, which may end the run.
	// NOLINTNEXTLINE(bugprone-exception-escape)
	~DiskFolder() {
		// A folder that cannot be removed is left behind; the next run removes it.
		std::error_code ignored;
		std::filesystem::remove_all(myPath, ignored);
	}

	std::filesystem::path operator/(const std::string& aRelativePath) const {
		return myPath / std::filesystem::u8path(aRelativePath);
	}

	void Write(const std::string& aRelativePath, const std::string& aContent) const {
		const auto path = *this / aRelativePath;
		std::filesystem::create_directories(path.parent_path());
		std::ofstream(path, std::ios::binary) << aContent;
	}

	[[nodiscard]] std::string Read(const std::string& aRelativePath) const {
		const std::ifstream file(*this / aRelativePath, std::ios::binary);
		std::stringstream content;
		content << file.rdbuf();
		return content.str();
	}

	[[nodiscard]] std::string Path() const { return myPath.u8string(); }

private:
	std::filesystem::path myPath;
};

PersonFileDetails
Anna() {
	PersonFileDetails details;
	details.id = 19;
	details.firstNames = Strings{"Anna", "Maria"};
	details.titleOfNobility = "";
	details.lastNames = Strings{"Huber"};
	details.dateOfBirth = "um 1850";
	details.placeOfBirth = "Würzburg";
	details.professions = Strings{};
	details.placesOfResidence = std::vector<ResidenceEntry>{{"Würzburg", "1850", "1870"}};
	details.remarks = "Er wurde nur „der Bäcker“ genannt.\n\nDanach zog sie fort.";
	return details;
}

// Fills a text the way the form does: an empty text by marking it known not to exist.
void
FillText(PersonFileDocument& aDocument, TextField aField, const Text& aText) {
	if (!aText.has_value()) {
		return;
	}
	if (aText->empty()) {
		aDocument.SetState(aField, DetailState::KnownNotToExist);
		return;
	}
	aDocument.SetText(aField, *aText);
}

// Fills a list of texts the way the form does: one entry after the other.
void
FillList(PersonFileDocument& aDocument, ListField aField, const TextList& aList) {
	if (!aList.has_value()) {
		return;
	}
	if (aList->empty()) {
		aDocument.SetState(aField, DetailState::KnownNotToExist);
		return;
	}
	for (std::size_t index = 0; index < aList->size(); ++index) {
		aDocument.AppendEntry(aField);
		aDocument.SetEntry(aField, index, (*aList)[index]);
	}
}

void
FillResidences(
	PersonFileDocument& aDocument,
	const std::optional<std::vector<ResidenceEntry>>& aResidences) {
	if (!aResidences.has_value()) {
		return;
	}
	if (aResidences->empty()) {
		aDocument.SetState(ListField::PlacesOfResidence, DetailState::KnownNotToExist);
		return;
	}
	for (std::size_t index = 0; index < aResidences->size(); ++index) {
		const auto& residence = (*aResidences)[index];
		aDocument.AppendEntry(ListField::PlacesOfResidence);
		aDocument.SetResidencePart(index, ResidencePart::Name, residence.name);
		aDocument.SetResidencePart(index, ResidencePart::StartDate, residence.startDate);
		aDocument.SetResidencePart(index, ResidencePart::EndDate, residence.endDate);
	}
}

// Enters every Detail into the document through its methods, as the form would.
void
Fill(PersonFileDocument& aDocument, const PersonFileDetails& aDetails) {
	aDocument.SetId(aDetails.id);
	FillText(aDocument, TextField::Title, aDetails.title);
	FillList(aDocument, ListField::FirstNames, aDetails.firstNames);
	FillText(aDocument, TextField::TitleOfNobility, aDetails.titleOfNobility);
	FillList(aDocument, ListField::LastNames, aDetails.lastNames);
	FillText(aDocument, TextField::Gender, aDetails.gender);
	FillText(aDocument, TextField::DateOfBirth, aDetails.dateOfBirth);
	FillText(aDocument, TextField::PlaceOfBirth, aDetails.placeOfBirth);
	FillText(aDocument, TextField::DateOfDeath, aDetails.dateOfDeath);
	FillText(aDocument, TextField::PlaceOfDeath, aDetails.placeOfDeath);
	FillList(aDocument, ListField::Professions, aDetails.professions);
	FillResidences(aDocument, aDetails.placesOfResidence);
	FillText(aDocument, TextField::Remarks, aDetails.remarks);
	if (!aDetails.recording.empty()) {
		aDocument.SetText(TextField::Recording, aDetails.recording);
	}
	if (!aDetails.pictures.empty()) {
		FillList(aDocument, ListField::Pictures, aDetails.pictures);
	}
}

// docs/requirements/req_0032.md
bool
SavesTheCurrentFormatVersion() {
	const DiskFolder disk;
	PersonFileDocument document;
	Fill(document, Anna());
	CHECK(document.Save(disk / "19_Anna/data.json"), true);
	const auto text = disk.Read("19_Anna/data.json");
	CHECK(text.find("\"Version\"") != std::string::npos, true);
	CHECK(text.find(PersonFileDocument::CurrentFormatVersion()) != std::string::npos, true);
	CHECK(
		std::string(PersonFileDocument::CurrentFormatVersion()),
		std::string(test::thePersonFileVersion));
	return true;
}

// docs/requirements/req_0032.md, docs/features/ftr_0007.md#recording-a-person
bool
TheLibraryReadsEverythingThatWasEntered() {
	const DiskFolder disk;
	PersonFileDocument document;
	Fill(document, Anna());
	CHECK(document.Save(disk / "19_Anna/data.json"), true);
	test::ContextGuard context;
	test::TraceBuffer trace;
	CHECK(FT_Create(disk.Path().c_str(), &context, &trace), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 19, &person, nullptr), FT_OK);
	CHECK(test::Texts(person->firstNames), Strings({"Anna", "Maria"}));
	CHECK(test::Texts(person->lastNames), Strings({"Huber"}));
	CHECK(test::Text(person->dateOfBirth), "um 1850");
	CHECK(test::Text(person->placeOfBirth), "Würzburg");
	CHECK(person->placesOfResidence.count, 1U);
	CHECK(test::Text(person->placesOfResidence.items[0].endDate), "1870");
	return true;
}

// docs/requirements/req_0003.md, docs/features/ftr_0007.md#remarks-with-several-lines
bool
WritesRemarksAsOneStringPerLine() {
	const DiskFolder disk;
	PersonFileDocument document;
	Fill(document, Anna());
	CHECK(document.Save(disk / "19_Anna/data.json"), true);
	test::ContextGuard context;
	CHECK(FT_Create(disk.Path().c_str(), &context, nullptr), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 19, &person, nullptr), FT_OK);
	CHECK(
		test::Texts(person->remarks),
		Strings({"Er wurde nur „der Bäcker“ genannt.", "", "Danach zog sie fort."}));
	auto reopened = Reopen(disk / "19_Anna/data.json");
	CHECK(reopened.has_value(), true);
	CHECK(reopened->Details().remarks, Anna().remarks);
	return true;
}

// docs/requirements/req_0052.md, docs/requirements/req_0003.md, docs/requirements/req_0015.md
bool
LeavesOutWhatWasNotEntered() {
	const DiskFolder disk;
	PersonFileDocument document;
	Fill(document, Anna());
	CHECK(document.Save(disk / "19_Anna/data.json"), true);
	const auto text = disk.Read("19_Anna/data.json");
	CHECK(text.find("\"Title\""), std::string::npos);
	CHECK(text.find("\"DateOfDeath\""), std::string::npos);
	return true;
}

// docs/requirements/req_0052.md, docs/requirements/req_0050.md
bool
WritesADetailKnownNotToExist() {
	const DiskFolder disk;
	PersonFileDocument document;
	Fill(document, Anna());
	CHECK(document.Save(disk / "19_Anna/data.json"), true);
	const auto text = disk.Read("19_Anna/data.json");
	CHECK(text.find("\"TitleOfNobility\"") != std::string::npos, true);
	CHECK(text.find("\"Profession\"") != std::string::npos, true);
	test::ContextGuard context;
	CHECK(FT_Create(disk.Path().c_str(), &context, nullptr), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 19, &person, nullptr), FT_OK);
	bool missing = true;
	CHECK(FT_IsDefaultString(context.Get(), person->titleOfNobility, &missing, nullptr), FT_OK);
	CHECK(missing, false);
	CHECK(person->professions.count, 0U);
	missing = true;
	CHECK(
		FT_IsDefaultString(context.Get(), person->professions.items[0], &missing, nullptr),
		FT_OK);
	CHECK(missing, false);
	missing = false;
	CHECK(FT_IsDefaultString(context.Get(), person->title, &missing, nullptr), FT_OK);
	CHECK(missing, true);
	return true;
}

// docs/requirements/req_0052.md, docs/requirements/req_0033.md
bool
ShowsAnEmptyDetailOfAReopenedFileAsKnownNotToExist() {
	const DiskFolder disk;
	disk.Write(
		"1_Anna/data.json",
		test::PersonFile(1, R"("TitleOfNobility": "", "Profession": [])"));
	auto document = Reopen(disk / "1_Anna/data.json");
	CHECK(document.has_value(), true);
	CHECK(document->Details().titleOfNobility, Text(""));
	CHECK(document->Details().professions, TextList(Strings{}));
	CHECK(document->Details().title.has_value(), false);
	return true;
}

// docs/requirements/req_0033.md
bool
ReopeningAndSavingKeepsEveryDetail() {
	const DiskFolder disk;
	PersonFileDocument document;
	Fill(document, Anna());
	CHECK(document.Save(disk / "19_Anna/data.json"), true);
	auto reopened = Reopen(disk / "19_Anna/data.json");
	CHECK(reopened.has_value(), true);
	CHECK(reopened->Details() == Anna(), true);
	CHECK(reopened->Save(disk / "copy/data.json"), true);
	auto again = Reopen(disk / "copy/data.json");
	CHECK(again.has_value(), true);
	CHECK(again->Details() == Anna(), true);
	return true;
}

// docs/requirements/req_0033.md, docs/features/ftr_0008.md#keeping-unknown-keys
bool
ReopeningAndSavingKeepsUnknownKeys() {
	const DiskFolder disk;
	disk.Write(
		"1_Anna/data.json",
		test::PersonFile(1, R"("death": "11.11.2021", "FirstNames": ["Anna"])"));
	auto document = Reopen(disk / "1_Anna/data.json");
	CHECK(document.has_value(), true);
	CHECK(document->Save(disk / "1_Anna/data.json"), true);
	const auto text = disk.Read("1_Anna/data.json");
	CHECK(text.find("\"death\"") != std::string::npos, true);
	CHECK(text.find("\"11.11.2021\"") != std::string::npos, true);
	return true;
}

// docs/requirements/req_0033.md, docs/features/ftr_0008.md#adding-a-date-of-death
bool
AddingADetailKeepsTheOthers() {
	const DiskFolder disk;
	PersonFileDocument document;
	Fill(document, Anna());
	CHECK(document.Save(disk / "19_Anna/data.json"), true);
	auto reopened = Reopen(disk / "19_Anna/data.json");
	CHECK(reopened.has_value(), true);
	reopened->SetText(TextField::DateOfDeath, "1921");
	CHECK(reopened->Save(disk / "19_Anna/data.json"), true);
	auto changed = Reopen(disk / "19_Anna/data.json");
	CHECK(changed.has_value(), true);
	auto expected = Anna();
	expected.dateOfDeath = "1921";
	CHECK(changed->Details() == expected, true);
	return true;
}

// docs/requirements/req_0033.md,
// docs/features/ftr_0008.md#a-person-file-of-an-unsupported-format-version
bool
RefusesAPersonFileOfAnotherFormatVersion() {
	const DiskFolder disk;
	disk.Write(
		"1_Anna/data.json",
		std::string(R"({"Version": ")") + test::theOldPersonFileVersion + R"(", "Id": 1})");
	PersonFileDocument document;
	CHECK(
		PersonFileDocument::Open(disk / "1_Anna/data.json", document),
		OpenResult::OtherFormatVersion);
	return true;
}

// docs/requirements/req_0033.md, docs/decisions/adr_0037.md
bool
RefusesAMalformedPersonFile() {
	const DiskFolder disk;
	disk.Write("1_Anna/data.json", "{\"Version\": ");
	PersonFileDocument document;
	CHECK(PersonFileDocument::Open(disk / "1_Anna/data.json", document), OpenResult::NoPersonFile);
	return true;
}

// docs/decisions/adr_0037.md
bool
RefusesAFileThatCannotBeRead() {
	const DiskFolder disk;
	PersonFileDocument document;
	CHECK(PersonFileDocument::Open(disk / "missing/data.json", document), OpenResult::Unreadable);
	CHECK(PersonFileDocument::Open(disk.Path(), document), OpenResult::Unreadable);
	return true;
}

// docs/decisions/adr_0037.md, docs/requirements/req_0056.md
bool
AFailedOpenLeavesTheDocumentAsItWas() {
	const DiskFolder disk;
	disk.Write("1_Anna/data.json", "[1, 2]");
	PersonFileDocument document;
	document.SetText(TextField::Title, "Dr.");
	CHECK(PersonFileDocument::Open(disk / "1_Anna/data.json", document), OpenResult::NoPersonFile);
	CHECK(document.Details().title, Text("Dr."));
	CHECK(document.IsDirty(), true);
	return true;
}

// docs/decisions/adr_0037.md
bool
ChecksTheFormatVersionBeforeThePersonId() {
	const DiskFolder disk;
	disk.Write(
		"1_Anna/data.json",
		std::string(R"({"Version": ")") + test::theOldPersonFileVersion + R"("})");
	disk.Write("2_Anna/data.json", R"({"Id": 2})");
	PersonFileDocument document;
	CHECK(
		PersonFileDocument::Open(disk / "1_Anna/data.json", document),
		OpenResult::OtherFormatVersion);
	CHECK(PersonFileDocument::Open(disk / "2_Anna/data.json", document), OpenResult::NoPersonFile);
	return true;
}

// docs/requirements/req_0034.md
bool
SavesWhereTheUserChose() {
	const DiskFolder disk;
	PersonFileDocument document;
	Fill(document, Anna());
	CHECK(document.Save(disk / "anywhere/deeper/data.json"), true);
	CHECK(std::filesystem::exists(disk / "anywhere/deeper/data.json"), true);
	return true;
}

// docs/decisions/adr_0037.md, docs/requirements/req_0033.md
bool
KeepsAValueOfTheWrongTypeUntilItIsEntered() {
	const DiskFolder disk;
	disk.Write(
		"1_Anna/data.json",
		test::PersonFile(1, R"("Title": 5, "FirstNames": ["Anna", 3], "LastNames": ["Huber"])"));
	auto document = Reopen(disk / "1_Anna/data.json");
	CHECK(document.has_value(), true);
	CHECK(document->Details().title.has_value(), false);
	CHECK(document->Details().firstNames.has_value(), false);
	document->SetText(TextField::Gender, "female");
	CHECK(document->Save(disk / "1_Anna/data.json"), true);
	const auto text = disk.Read("1_Anna/data.json");
	CHECK(text.find("\"Title\": 5") != std::string::npos, true);
	auto reopened = Reopen(disk / "1_Anna/data.json");
	CHECK(reopened.has_value(), true);
	CHECK(reopened->Details().firstNames.has_value(), false);
	CHECK(reopened->Details().gender, Text("female"));
	document->SetText(TextField::Title, "Dr.");
	document->AppendEntry(ListField::FirstNames);
	document->SetEntry(ListField::FirstNames, 0, "Maria");
	CHECK(document->Details().title, Text("Dr."));
	CHECK(document->Details().firstNames, TextList(Strings{"Maria"}));
	CHECK(document->Details().lastNames, TextList(Strings{"Huber"}));
	return true;
}

// docs/decisions/adr_0037.md, docs/requirements/req_0033.md
bool
KeepsUnknownKeysOfAPlaceOfResidence() {
	const DiskFolder disk;
	disk.Write(
		"1_Anna/data.json",
		test::PersonFile(
			1,
			R"("PlaceOfResidence": [{"Name": "Ulm", "unknownResidenceKey": "x"}, {"Name": "Bonn"}])"));
	auto document = Reopen(disk / "1_Anna/data.json");
	CHECK(document.has_value(), true);
	document->SetResidencePart(0, ResidencePart::EndDate, "1900");
	document->MoveEntry(ListField::PlacesOfResidence, 0, 1);
	CHECK(document->Save(disk / "1_Anna/data.json"), true);
	CHECK(disk.Read("1_Anna/data.json").find("\"unknownResidenceKey\"") != std::string::npos, true);
	auto reopened = Reopen(disk / "1_Anna/data.json");
	CHECK(reopened.has_value(), true);
	CHECK(
		reopened->Details().placesOfResidence
			== std::vector<ResidenceEntry>{{"Bonn", "", ""}, {"Ulm", "", "1900"}},
		true);
	reopened->SetResidencePart(1, ResidencePart::EndDate, "");
	CHECK(reopened->Save(disk / "1_Anna/data.json"), true);
	CHECK(disk.Read("1_Anna/data.json").find("\"EndDate\""), std::string::npos);
	return true;
}

// docs/decisions/adr_0037.md, docs/requirements/req_0052.md
bool
RemovingTheLastEntryLeavesTheDetailNotEntered() {
	const DiskFolder disk;
	PersonFileDocument document;
	document.SetId(19);
	document.AppendEntry(ListField::Professions);
	document.SetEntry(ListField::Professions, 0, "Bäcker");
	document.AppendEntry(ListField::Professions);
	document.SetEntry(ListField::Professions, 1, "Müller");
	document.RemoveEntry(ListField::Professions, 0);
	CHECK(document.Details().professions, TextList(Strings{"Müller"}));
	document.RemoveEntry(ListField::Professions, 0);
	CHECK(document.Details().professions.has_value(), false);
	CHECK(document.Save(disk / "19_Anna/data.json"), true);
	CHECK(disk.Read("19_Anna/data.json").find("\"Profession\""), std::string::npos);
	return true;
}

// docs/decisions/adr_0037.md, docs/requirements/req_0052.md
bool
AnEmptyTextIsNotEntered() {
	PersonFileDocument document;
	document.SetText(TextField::Title, "Dr.");
	document.SetText(TextField::Title, "");
	CHECK(document.Details().title.has_value(), false);
	document.SetState(TextField::Title, DetailState::KnownNotToExist);
	CHECK(document.Details().title, Text(""));
	document.SetState(TextField::Title, DetailState::NotEntered);
	CHECK(document.Details().title.has_value(), false);
	return true;
}

// docs/decisions/adr_0037.md, docs/requirements/req_0052.md, docs/requirements/req_0050.md
bool
WritesTheRemarksAndPlacesOfResidenceKnownNotToExistAsEmptyLists() {
	const DiskFolder disk;
	PersonFileDocument document;
	document.SetId(19);
	document.SetState(TextField::Remarks, DetailState::KnownNotToExist);
	document.SetState(ListField::PlacesOfResidence, DetailState::KnownNotToExist);
	CHECK(document.Details().remarks, Text(""));
	CHECK(document.Details().placesOfResidence == std::vector<ResidenceEntry>{}, true);
	CHECK(document.Save(disk / "19_Anna/data.json"), true);
	test::ContextGuard context;
	CHECK(FT_Create(disk.Path().c_str(), &context, nullptr), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 19, &person, nullptr), FT_OK);
	CHECK(person->remarks.count, 0U);
	bool missing = true;
	CHECK(FT_IsDefaultString(context.Get(), person->remarks.items[0], &missing, nullptr), FT_OK);
	CHECK(missing, false);
	CHECK(person->placesOfResidence.count, 0U);
	return true;
}

// docs/decisions/adr_0037.md, docs/requirements/req_0056.md
bool
TheDirtyFlagTellsWhetherSomethingChanged() {
	const DiskFolder disk;
	PersonFileDocument document;
	CHECK(document.IsDirty(), false);
	document.SetId(19);
	document.SetText(TextField::Title, "Dr.");
	CHECK(document.IsDirty(), true);
	CHECK(document.Save(disk / "19_Anna/data.json"), true);
	CHECK(document.IsDirty(), false);
	document.SetText(TextField::Title, "Dr.");
	CHECK(document.IsDirty(), false);
	document.SetText(TextField::Gender, "female");
	CHECK(document.IsDirty(), true);
	disk.Write("blocker", "a file where a folder would have to be");
	CHECK(document.Save(disk / "blocker/data.json"), false);
	CHECK(document.IsDirty(), true);
	auto reopened = Reopen(disk / "19_Anna/data.json");
	CHECK(reopened.has_value(), true);
	CHECK(reopened->IsDirty(), false);
	return true;
}

// docs/decisions/adr_0037.md, docs/requirements/req_0033.md
bool
OpensAFormatVersionInLowerCase() {
	std::string version = test::thePersonFileVersion;
	for (char& character : version) {
		character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
	}
	const DiskFolder disk;
	disk.Write(
		"1_Anna/data.json",
		std::string(R"({"Version": ")") + version + R"(", "Id": 1, "Title": "Dr."})");
	auto document = Reopen(disk / "1_Anna/data.json");
	CHECK(document.has_value(), true);
	CHECK(document->Details().title, Text("Dr."));
	document->SetText(TextField::Gender, "female");
	CHECK(document->Save(disk / "1_Anna/data.json"), true);
	CHECK(disk.Read("1_Anna/data.json").find(version) != std::string::npos, true);
	return true;
}

// docs/decisions/adr_0037.md, docs/requirements/req_0002.md,
// docs/features/ftr_0008.md#opening-a-file-that-is-no-person-file
bool
RefusesAFileWithoutAnIntegerPersonId() {
	const DiskFolder disk;
	const std::string version = test::thePersonFileVersion;
	disk.Write("a/data.json", R"({"Version": ")" + version + R"("})");
	disk.Write("b/data.json", R"({"Version": ")" + version + R"(", "Id": "1"})");
	disk.Write("c/data.json", "[1, 2]");
	PersonFileDocument document;
	CHECK(PersonFileDocument::Open(disk / "a/data.json", document), OpenResult::NoPersonFile);
	CHECK(PersonFileDocument::Open(disk / "b/data.json", document), OpenResult::NoPersonFile);
	CHECK(PersonFileDocument::Open(disk / "c/data.json", document), OpenResult::NoPersonFile);
	return true;
}

// docs/requirements/req_0052.md, docs/decisions/adr_0037.md
bool
ASingleEmptyLineOfRemarksIsNotEntered() {
	const DiskFolder disk;
	disk.Write("1_Anna/data.json", test::PersonFile(1, R"("Remarks": [""])"));
	auto document = Reopen(disk / "1_Anna/data.json");
	CHECK(document.has_value(), true);
	CHECK(document->Details().remarks.has_value(), false);
	CHECK(document->Hidden().IsEmpty(), true);
	document->SetText(TextField::Gender, "female");
	CHECK(document->Save(disk / "1_Anna/data.json"), true);
	CHECK(disk.Read("1_Anna/data.json").find("\"Remarks\"") != std::string::npos, true);
	return true;
}

// docs/requirements/req_0056.md, docs/decisions/adr_0037.md
bool
NamesTheFieldsWhoseValueTheFormCannotShow() {
	const DiskFolder disk;
	disk.Write(
		"1_Anna/data.json",
		test::PersonFile(
			1,
			R"("Title": 5, "Gender": "", "PlaceOfBirth": null, "Remarks": "one line",
			   "FirstNames": ["Anna", 3], "LastNames": ["Huber"], "Profession": [],
			   "PlaceOfResidence": [{"Name": "Bonn", "StartDate": 1850}], "unknownKey": 5)"));
	auto document = Reopen(disk / "1_Anna/data.json");
	CHECK(document.has_value(), true);
	const HiddenFields hidden = document->Hidden();
	CHECK((hidden.texts == std::vector<TextField>{TextField::Title, TextField::Remarks}), true);
	CHECK(
		(hidden.lists
		 == std::vector<ListField>{ListField::FirstNames, ListField::PlacesOfResidence}),
		true);
	document->SetText(TextField::Title, "Dr.");
	CHECK((document->Hidden().texts == std::vector<TextField>{TextField::Remarks}), true);
	return true;
}

// docs/decisions/adr_0037.md
bool
RefusesAFileThatFailsWhileItIsRead() {
	// The memory of this process opens as a file, but cannot be read at its start. Only Linux has
	// it.
	const std::filesystem::path failing = "/proc/self/mem";
	if (!std::filesystem::exists(failing)) {
		return true;
	}
	PersonFileDocument document;
	CHECK(PersonFileDocument::Open(failing, document), OpenResult::Unreadable);
	return true;
}

// docs/features/ftr_0011.md, docs/decisions/adr_0037.md
bool
NoticesAFileThatWasChangedOnDisk() {
	const DiskFolder disk;
	const auto path = disk / "1_Anna/data.json";
	disk.Write("1_Anna/data.json", test::PersonFile(1));
	auto document = Reopen(path);
	CHECK(document.has_value(), true);
	CHECK(document->IsChangedOnDisk(path), false);
	disk.Write("1_Anna/data.json", test::PersonFile(1, R"("Title": "Dr.")"));
	CHECK(document->IsChangedOnDisk(path), true);
	disk.Write("1_Anna/data.json", test::PersonFile(1));
	CHECK(document->IsChangedOnDisk(path), false);
	document->SetText(TextField::Gender, "female");
	CHECK(document->IsChangedOnDisk(path), false);
	CHECK(document->Save(path), true);
	CHECK(document->IsChangedOnDisk(path), false);
	return true;
}

// docs/features/ftr_0011.md, docs/decisions/adr_0037.md
bool
AMissingFileIsNotChangedAndAnUnreadableOneIs() {
	const DiskFolder disk;
	const auto path = disk / "1_Anna/data.json";
	disk.Write("1_Anna/data.json", test::PersonFile(1));
	auto document = Reopen(path);
	CHECK(document.has_value(), true);
	std::filesystem::remove(path);
	CHECK(document->IsChangedOnDisk(path), false);
	// A folder cannot be read as a file, on every operating system.
	std::filesystem::create_directory(path);
	CHECK(document->IsChangedOnDisk(path), true);
	return true;
}

} // namespace

bool
PersonFileDocumentSuite() {
	auto result = SUITE("PersonFileDocument");
	result &= RUN(SavesTheCurrentFormatVersion);
	result &= RUN(TheLibraryReadsEverythingThatWasEntered);
	result &= RUN(WritesRemarksAsOneStringPerLine);
	result &= RUN(LeavesOutWhatWasNotEntered);
	result &= RUN(WritesADetailKnownNotToExist);
	result &= RUN(ShowsAnEmptyDetailOfAReopenedFileAsKnownNotToExist);
	result &= RUN(ReopeningAndSavingKeepsEveryDetail);
	result &= RUN(ReopeningAndSavingKeepsUnknownKeys);
	result &= RUN(AddingADetailKeepsTheOthers);
	result &= RUN(RefusesAPersonFileOfAnotherFormatVersion);
	result &= RUN(RefusesAMalformedPersonFile);
	result &= RUN(RefusesAFileThatCannotBeRead);
	result &= RUN(AFailedOpenLeavesTheDocumentAsItWas);
	result &= RUN(ChecksTheFormatVersionBeforeThePersonId);
	result &= RUN(SavesWhereTheUserChose);
	result &= RUN(KeepsAValueOfTheWrongTypeUntilItIsEntered);
	result &= RUN(KeepsUnknownKeysOfAPlaceOfResidence);
	result &= RUN(RemovingTheLastEntryLeavesTheDetailNotEntered);
	result &= RUN(AnEmptyTextIsNotEntered);
	result &= RUN(WritesTheRemarksAndPlacesOfResidenceKnownNotToExistAsEmptyLists);
	result &= RUN(TheDirtyFlagTellsWhetherSomethingChanged);
	result &= RUN(OpensAFormatVersionInLowerCase);
	result &= RUN(RefusesAFileWithoutAnIntegerPersonId);
	result &= RUN(ASingleEmptyLineOfRemarksIsNotEntered);
	result &= RUN(NamesTheFieldsWhoseValueTheFormCannotShow);
	result &= RUN(RefusesAFileThatFailsWhileItIsRead);
	result &= RUN(NoticesAFileThatWasChangedOnDisk);
	result &= RUN(AMissingFileIsNotChangedAndAnUnreadableOneIs);
	return result;
}
