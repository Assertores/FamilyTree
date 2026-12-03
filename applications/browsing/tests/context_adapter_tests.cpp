// Unit tests of the Context adapter (docs/decisions/adr_0043.md), on Data Folders on the disk.

#include "context_adapter_tests.hpp"

#include "disk_folder.hpp"

#include <check.hpp>
#include <context_adapter.hpp>
#include <detail.hpp>
#include <person.hpp>

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace {

using Strings = std::vector<std::string>;
using Ids = std::vector<PersonId>;

// The Data Folders of tests/data/, set by the build.
Opening
OpenTestData(const std::string& aName) {
	return ContextAdapter::Open(std::string(FT_TEST_DATA) + "/" + aName);
}

Strings
ReportedPaths(const Opening& aOpening) {
	Strings paths;
	for (const QuestionReport& report : aOpening.reports) {
		paths.push_back(report.path);
	}
	return paths;
}

// The Trace of the Question about aPath; empty if it was not reported. The order of the reports
// follows the one in which the operating system lists the folders.
std::string
TraceOf(const Opening& aOpening, const std::string& aPath) {
	for (const QuestionReport& report : aOpening.reports) {
		if (report.path == aPath) {
			return report.trace;
		}
	}
	return {};
}

bool
Contains(const std::string& aText, const std::string& aPart) {
	return aText.find(aPart) != std::string::npos;
}

// docs/decisions/adr_0043.md
bool
WithoutADataFolderThereIsNobody() {
	const ContextAdapter context;
	CHECK(context.PersonCount(), 0U);
	CHECK(context.FindPerson(1).has_value(), false);
	CHECK(context.RelationsOf(1).empty(), true);
	CHECK(context.Search(Person(), 0).empty(), true);
	return true;
}

// docs/requirements/req_0026.md, docs/features/ftr_0001.md#opening-a-data-folder
bool
OpensADataFolderWithoutReports() {
	const Opening opening = OpenTestData("three_persons");
	CHECK(opening.result == OpenResult::Opened, true);
	CHECK(opening.reports.size(), 0U);
	CHECK(opening.context.PersonCount(), 3U);
	CHECK(opening.context.Search(Person(), 0), (Ids{1, 2, 3}));
	return true;
}

// docs/requirements/req_0028.md, docs/features/ftr_0003.md#seeing-every-detail
bool
CopiesEveryDetail() {
	const Opening opening = OpenTestData("details");
	const std::optional<Person> person = opening.context.FindPerson(1);
	CHECK(person.has_value(), true);
	CHECK(person->id, 1);
	CHECK(person->title.Get(), "Dr.");
	CHECK(person->firstNames.Get(), (Strings{"Johanna", "Maria"}));
	CHECK(person->titleOfNobility.Get(), "von");
	CHECK(person->lastNames.Get(), (Strings{"Weber"}));
	CHECK(person->gender.Get(), "weiblich");
	CHECK(person->dateOfBirth.Get(), "12.03.1851");
	CHECK(person->placeOfBirth.Get(), "Nürnberg");
	CHECK(person->dateOfDeath.Get(), "07.09.1923");
	CHECK(person->placeOfDeath.Get(), "Fürth");
	CHECK(person->professions.Get(), (Strings{"Lehrerin", "Organistin"}));
	const std::vector<Residence>& residences = person->placesOfResidence.Get();
	CHECK(residences.size(), 2U);
	CHECK(residences.at(1).name, "Fürth");
	CHECK(residences.at(1).startDate, "1875");
	CHECK(residences.at(1).endDate, "07.09.1923");
	CHECK(person->remarks.Get(), (Strings{"Spielte jeden Sonntag die Orgel."}));
	return true;
}

// docs/requirements/req_0028.md, docs/features/ftr_0003.md#unknown-details
bool
AMissingDetailIsUnknown() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna").SetRelations({});
	const Opening opening = ContextAdapter::Open(folder.Text());
	const std::optional<Person> person = opening.context.FindPerson(1);
	CHECK(person.has_value(), true);
	CHECK(person->title.State() == DetailState::Unknown, true);
	CHECK(person->firstNames.State() == DetailState::Unknown, true);
	CHECK(person->titleOfNobility.State() == DetailState::Unknown, true);
	CHECK(person->lastNames.State() == DetailState::Unknown, true);
	CHECK(person->gender.State() == DetailState::Unknown, true);
	CHECK(person->dateOfBirth.State() == DetailState::Unknown, true);
	CHECK(person->placeOfBirth.State() == DetailState::Unknown, true);
	CHECK(person->dateOfDeath.State() == DetailState::Unknown, true);
	CHECK(person->placeOfDeath.State() == DetailState::Unknown, true);
	CHECK(person->professions.State() == DetailState::Unknown, true);
	CHECK(person->placesOfResidence.State() == DetailState::Unknown, true);
	CHECK(person->remarks.State() == DetailState::Unknown, true);
	return true;
}

// docs/requirements/req_0050.md, docs/features/ftr_0003.md#a-detail-known-not-to-exist
bool
AnEmptyDetailIsKnownNotToExist() {
	DiskFolder folder;
	folder
		.AddPerson(
			1,
			"1_Anna",
			R"("Title": "", "FirstNames": [], "TitleOfNobility": "", "LastNames": [],
			"Gender": "", "DateOfBirth": "", "PlaceOfBirth": "", "DateOfDeath": "",
			"PlaceOfDeath": "", "Profession": [], "PlaceOfResidence": [], "Remarks": [])")
		.SetRelations({});
	const Opening opening = ContextAdapter::Open(folder.Text());
	const std::optional<Person> person = opening.context.FindPerson(1);
	CHECK(person.has_value(), true);
	CHECK(person->title.State() == DetailState::KnownNotToExist, true);
	CHECK(person->firstNames.State() == DetailState::KnownNotToExist, true);
	CHECK(person->titleOfNobility.State() == DetailState::KnownNotToExist, true);
	CHECK(person->lastNames.State() == DetailState::KnownNotToExist, true);
	CHECK(person->gender.State() == DetailState::KnownNotToExist, true);
	CHECK(person->dateOfBirth.State() == DetailState::KnownNotToExist, true);
	CHECK(person->placeOfBirth.State() == DetailState::KnownNotToExist, true);
	CHECK(person->dateOfDeath.State() == DetailState::KnownNotToExist, true);
	CHECK(person->placeOfDeath.State() == DetailState::KnownNotToExist, true);
	CHECK(person->professions.State() == DetailState::KnownNotToExist, true);
	CHECK(person->placesOfResidence.State() == DetailState::KnownNotToExist, true);
	CHECK(person->remarks.State() == DetailState::KnownNotToExist, true);
	return true;
}

// docs/decisions/adr_0043.md
bool
TheMissingPartsOfAPlaceOfResidenceAreEmpty() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna", R"("PlaceOfResidence": [{"Name": "Hamburg"}])").SetRelations({});
	const Opening opening = ContextAdapter::Open(folder.Text());
	const std::vector<Residence> residences =
		opening.context.FindPerson(1)->placesOfResidence.Get();
	CHECK(residences.size(), 1U);
	CHECK(residences.at(0).name, "Hamburg");
	CHECK(residences.at(0).startDate, "");
	CHECK(residences.at(0).endDate, "");
	return true;
}

// A Relation as one text, to compare it.
std::string
Summary(const Relation& aRelation) {
	std::string type = "?";
	switch (aRelation.type) {
	case RelationType::Unrestricted:
		type = "Unrestricted";
		break;
	case RelationType::StrictlyLower:
		type = "StrictlyLower";
		break;
	case RelationType::StrictlyHigher:
		type = "StrictlyHigher";
		break;
	}
	return std::to_string(aRelation.first) + "," + std::to_string(aRelation.second) + "," + type
		   + "," + aRelation.relationship + "," + aRelation.startDate + "," + aRelation.endDate;
}

// docs/requirements/req_0060.md, docs/requirements/req_0017.md
bool
CopiesTheRelations() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna").AddPerson(2, "2_Berta").AddPerson(3, "3_Carl");
	const Strings rows{
		"1,2,Unrestricted,Patin,1870,1880",
		"1,3,StrictlyHigher,Vater,,",
		"3,1,StrictlyLower,,,",
	};
	folder.SetRelations(rows);
	const Opening opening = ContextAdapter::Open(folder.Text());
	Strings summaries;
	for (const Relation& relation : opening.context.RelationsOf(1)) {
		summaries.push_back(Summary(relation));
	}
	std::sort(summaries.begin(), summaries.end());
	CHECK(summaries, rows);
	CHECK(opening.context.RelationsOf(2).size(), 1U);
	return true;
}

// docs/requirements/req_0027.md, docs/features/ftr_0002.md#everything-must-match,
// docs/features/ftr_0002.md#only-some-must-match
bool
FindsThePersonsWithEnoughMatches() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna", R"("LastNames": ["Huber"], "PlaceOfBirth": "Würzburg")")
		.AddPerson(2, "2_Karl", R"("LastNames": ["Huber"], "PlaceOfBirth": "Hamburg")")
		.AddPerson(3, "3_Rosa", R"("LastNames": ["Roth"], "PlaceOfBirth": "Würzburg")")
		.SetRelations({});
	const Opening opening = ContextAdapter::Open(folder.Text());
	Person prototype;
	prototype.lastNames = Detail<Strings>::Given({"Huber"});
	prototype.placeOfBirth = Detail<std::string>::Given("Würzburg");
	CHECK(opening.context.Search(prototype, 2), (Ids{1}));
	CHECK(opening.context.Search(prototype, 1), (Ids{1, 2, 3}));
	return true;
}

// docs/requirements/req_0027.md, docs/requirements/req_0016.md
bool
SearchesEveryDetail() {
	DiskFolder folder;
	folder
		.AddPerson(
			1,
			"1_Anna",
			R"("Title": "T1", "FirstNames": ["F1"], "TitleOfNobility": "N1", "LastNames": ["L1"],
			"Gender": "G1", "DateOfBirth": "DB1", "PlaceOfBirth": "PB1", "DateOfDeath": "DD1",
			"PlaceOfDeath": "PD1", "Profession": ["P1"],
			"PlaceOfResidence": [{"Name": "R1", "StartDate": "S1", "EndDate": "E1"}],
			"Remarks": ["M1"])")
		.AddPerson(2, "2_Berta")
		.SetRelations({});
	const Opening opening = ContextAdapter::Open(folder.Text());
	using Text = Detail<std::string>;
	using List = Detail<Strings>;
	std::vector<Person> prototypes(12);
	prototypes.at(0).title = Text::Given("T1");
	prototypes.at(1).firstNames = List::Given({"F1"});
	prototypes.at(2).titleOfNobility = Text::Given("N1");
	prototypes.at(3).lastNames = List::Given({"L1"});
	prototypes.at(4).gender = Text::Given("G1");
	prototypes.at(5).dateOfBirth = Text::Given("DB1");
	prototypes.at(6).placeOfBirth = Text::Given("PB1");
	prototypes.at(7).dateOfDeath = Text::Given("DD1");
	prototypes.at(8).placeOfDeath = Text::Given("PD1");
	prototypes.at(9).professions = List::Given({"P1"});
	prototypes.at(10).placesOfResidence =
		Detail<std::vector<Residence>>::Given({{"R1", "S1", "E1"}});
	prototypes.at(11).remarks = List::Given({"M1"});
	const bool isEachFound =
		std::all_of(prototypes.begin(), prototypes.end(), [&opening](const Person& aPrototype) {
			return opening.context.Search(aPrototype, 1) == Ids{1};
		});
	CHECK(isEachFound, true);
	return true;
}

// docs/features/ftr_0002.md#empty-search-fields-are-ignored
bool
UnknownAndNotExistingDetailsAreNotSearchedFor() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"])").SetRelations({});
	const Opening opening = ContextAdapter::Open(folder.Text());
	Person prototype;
	prototype.firstNames = Detail<Strings>::Given({"Anna"});
	prototype.title = Detail<std::string>::KnownNotToExist();
	prototype.professions = Detail<Strings>::KnownNotToExist();
	CHECK(opening.context.Search(prototype, 1), (Ids{1}));
	CHECK(opening.context.Search(prototype, 2).empty(), true);
	return true;
}

// docs/decisions/adr_0040.md, docs/decisions/adr_0043.md
bool
ReportsEveryQuestionThatWarnedWithItsOwnTrace() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna", R"("Hobby": "Schach")")
		.AddPerson(2, "2_Berta")
		.AddPerson(3, "3_Carl", R"("Beruf": "Koch")")
		.SetRelations({});
	const Opening opening = ContextAdapter::Open(folder.Text());
	CHECK(opening.result == OpenResult::Opened, true);
	CHECK(opening.reports.size(), 2U);
	const std::string annas = TraceOf(opening, "1_Anna/data.json");
	CHECK(Contains(annas, "Hobby"), true);
	CHECK(Contains(annas, "Beruf"), false);
	const std::string carls = TraceOf(opening, "3_Carl/data.json");
	CHECK(Contains(carls, "Beruf"), true);
	CHECK(Contains(carls, "Hobby"), false);
	return true;
}

// docs/features/ftr_0001.md#a-malformed-person-file
bool
ReportsAMalformedPersonFileAndOpensTheRest() {
	const Opening opening = OpenTestData("malformed_person_file");
	CHECK(opening.result == OpenResult::Opened, true);
	CHECK(opening.context.PersonCount(), 2U);
	CHECK(TraceOf(opening, "2_Bernd_Berger/data.json").empty(), false);
	return true;
}

// docs/requirements/req_0049.md, docs/features/ftr_0001.md#without-a-relations-file
bool
ReportsAMissingRelationsFile() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna");
	const Opening opening = ContextAdapter::Open(folder.Text());
	CHECK(opening.result == OpenResult::Opened, true);
	CHECK(ReportedPaths(opening), (Strings{"relations.csv"}));
	return true;
}

// docs/requirements/req_0053.md, docs/features/ftr_0001.md#the-same-person-id-twice
bool
ReportsAPersonIdUsedTwice() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"])")
		.AddPerson(1, "2_Berta", R"("FirstNames": ["Berta"])")
		.SetRelations({});
	const Opening opening = ContextAdapter::Open(folder.Text());
	CHECK(opening.result == OpenResult::Opened, true);
	CHECK(opening.context.PersonCount(), 1U);
	CHECK(opening.context.FindPerson(1)->firstNames.Get(), (Strings{"Anna"}));
	CHECK(opening.reports.empty(), false);
	return true;
}

// docs/requirements/req_0047.md, docs/features/ftr_0001.md#seeing-what-conflicts
bool
ReportsConflictingRelationsAfterTheWarnings() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna", R"("Hobby": "Schach")")
		.AddPerson(2, "2_Berta")
		.SetRelations({"1,2,StrictlyLower", "2,1,StrictlyLower"});
	const Opening opening = ContextAdapter::Open(folder.Text());
	CHECK(opening.result == OpenResult::ConflictingRelations, true);
	CHECK(opening.context.PersonCount(), 0U);
	CHECK(ReportedPaths(opening), (Strings{"1_Anna/data.json", "relations.csv"}));
	const std::string& trace = opening.reports.back().trace;
	CHECK(Contains(trace, "FAIL"), true);
	CHECK(Contains(trace, "1"), true);
	CHECK(Contains(trace, "2"), true);
	return true;
}

// docs/features/ftr_0001.md#a-folder-that-cannot-be-read
bool
AFolderThatDoesNotExistCannotBeRead() {
	const DiskFolder folder;
	const std::string missing = folder.Text() + "/missing";
	const Opening opening = ContextAdapter::Open(missing);
	CHECK(opening.result == OpenResult::NotReadable, true);
	CHECK(opening.context.PersonCount(), 0U);
	CHECK(ReportedPaths(opening), (Strings{missing}));
	return true;
}

// docs/features/ftr_0001.md#a-folder-without-persons
bool
AFolderWithoutPersonsOpensWithNobody() {
	DiskFolder folder;
	CHECK(ContextAdapter::Open(folder.Text()).result == OpenResult::Opened, true);
	folder.SetRelations({});
	const Opening opening = ContextAdapter::Open(folder.Text());
	CHECK(opening.result == OpenResult::Opened, true);
	CHECK(opening.reports.empty(), true);
	CHECK(opening.context.PersonCount(), 0U);
	CHECK(opening.context.Search(Person(), 0).empty(), true);
	return true;
}

// docs/decisions/adr_0041.md
bool
ASeparatorAfterTheDataFolderIsNoPartOfThePaths() {
	DiskFolder folder;
	folder.AddPerson(1, "1_Anna");
	const Opening opening = ContextAdapter::Open(folder.Text() + "/");
	CHECK(ReportedPaths(opening), (Strings{"relations.csv"}));
	return true;
}

// docs/decisions/adr_0043.md, docs/decisions/adr_0025.md
bool
CopiesStayValidWhenTheContextIsReplaced() {
	Opening opening = OpenTestData("details");
	const std::optional<Person> person = opening.context.FindPerson(1);
	opening.context = OpenTestData("three_persons").context;
	CHECK(person->firstNames.Get(), (Strings{"Johanna", "Maria"}));
	CHECK(person->placesOfResidence.Get().at(0).name, "Nürnberg");
	CHECK(opening.context.FindPerson(1)->firstNames.Get(), (Strings{"Anna"}));
	return true;
}

// The Families of a Family Tree, each with its Parents and Children sorted, and sorted themselves,
// so that the order the Library returns them in does not matter.
std::vector<Ids>
Sorted(const std::vector<Family>& aFamilies) {
	std::vector<Ids> families;
	for (const Family& family : aFamilies) {
		Ids parents = family.parents;
		Ids children = family.children;
		std::sort(parents.begin(), parents.end());
		std::sort(children.begin(), children.end());
		parents.push_back(0); // between the Parents and the Children
		parents.insert(parents.end(), children.begin(), children.end());
		families.push_back(parents);
	}
	std::sort(families.begin(), families.end());
	return families;
}

// docs/decisions/adr_0047.md, docs/decisions/adr_0024.md
bool
CopiesTheFamiliesOfAFamilyTree() {
	const Opening opening = OpenTestData("family_tree");
	CHECK(
		Sorted(opening.context.FamilyTree(1, 0)),
		(std::vector<Ids>{{1, 2, 0, 3, 4}, {5, 6, 0, 1}}));
	CHECK(
		Sorted(opening.context.FamilyTree(1, 1)),
		(std::vector<Ids>{{1, 2, 0, 3, 4}, {3, 7, 0, 8}, {5, 6, 0, 1}}));
	return true;
}

// docs/features/ftr_0004.md#a-person-without-a-family
bool
APersonWithoutFamilyHasNoFamiliesInTheFamilyTree() {
	const Opening opening = OpenTestData("family_tree");
	CHECK(opening.context.FamilyTree(9, 3).empty(), true);
	return true;
}

// docs/requirements/req_0021.md
bool
CopiesTheRelativeGeneration() {
	const Opening opening = OpenTestData("family_tree");
	CHECK(opening.context.RelativeGeneration(1, 1), 0);
	CHECK(opening.context.RelativeGeneration(5, 1), -1);
	CHECK(opening.context.RelativeGeneration(8, 1), 2);
	CHECK(opening.context.RelativeGeneration(1, 8), -2);
	CHECK(opening.context.RelativeGeneration(9, 1), -1);
	return true;
}

// docs/decisions/adr_0043.md
bool
WithoutADataFolderThereIsNoFamilyTree() {
	const ContextAdapter context;
	CHECK(context.FamilyTree(1, 1).empty(), true);
	CHECK(context.RelativeGeneration(1, 2), 0);
	return true;
}

// docs/decisions/adr_0048.md, docs/requirements/req_0023.md: the Pictures whose files exist, in
// the order of the Person File.
bool
CopiesThePicturePaths() {
	const std::string example = std::string(FT_TEST_DATA) + "/example";
	const Opening opening = OpenTestData("example");
	CHECK(
		opening.context.PicturePaths(8),
		(Strings{
			example + "/8_Megan_Christensen/Portrait.png",
			example + "/8_Megan_Christensen/Bilder/Hochzeit 1846.png",
		}));
	CHECK(opening.context.PicturePaths(1), (Strings{example + "/1_Philippa_Perry/Trohnsaal.png"}));
	return true;
}

// docs/requirements/req_0025.md
bool
APersonWithoutPicturesHasNoPicturePaths() {
	const Opening opening = OpenTestData("media");
	CHECK(opening.context.PicturePaths(2).empty(), true);
	return true;
}

// docs/decisions/adr_0048.md, docs/requirements/req_0024.md
bool
CopiesTheRecordingPath() {
	const Opening opening = OpenTestData("example");
	CHECK(
		opening.context.RecordingPath(1),
		std::optional<std::string>(
			std::string(FT_TEST_DATA) + "/example/1_Philippa_Perry/Sunday_Plans.mp3"));
	return true;
}

// docs/decisions/adr_0048.md: no Recording is no path.
bool
APersonWithoutARecordingHasNoRecordingPath() {
	const Opening opening = OpenTestData("example");
	CHECK(opening.context.RecordingPath(8).has_value(), false);
	return true;
}

// docs/decisions/adr_0043.md
bool
WithoutADataFolderThereAreNoMedia() {
	const ContextAdapter context;
	CHECK(context.PicturePaths(1).empty(), true);
	CHECK(context.RecordingPath(1).has_value(), false);
	return true;
}

// docs/requirements/req_0027.md: the 18 Persons of the example data, with their edge cases.
bool
EveryPersonOfTheExampleDataCanBeRead() {
	const Opening opening = OpenTestData("example");
	CHECK(opening.result == OpenResult::Opened, true);
	const Ids everyone = opening.context.Search(Person(), 0);
	CHECK(everyone.size(), 18U);
	for (const PersonId person : everyone) {
		CHECK(opening.context.FindPerson(person).has_value(), true);
		for (const Relation& relation : opening.context.RelationsOf(person)) {
			CHECK(relation.first == person || relation.second == person, true);
		}
	}
	return true;
}

} // namespace

bool
ContextAdapterSuite() {
	auto result = SUITE("ContextAdapter");
	result &= RUN(WithoutADataFolderThereIsNobody);
	result &= RUN(OpensADataFolderWithoutReports);
	result &= RUN(CopiesEveryDetail);
	result &= RUN(AMissingDetailIsUnknown);
	result &= RUN(AnEmptyDetailIsKnownNotToExist);
	result &= RUN(TheMissingPartsOfAPlaceOfResidenceAreEmpty);
	result &= RUN(CopiesTheRelations);
	result &= RUN(FindsThePersonsWithEnoughMatches);
	result &= RUN(SearchesEveryDetail);
	result &= RUN(UnknownAndNotExistingDetailsAreNotSearchedFor);
	result &= RUN(ReportsEveryQuestionThatWarnedWithItsOwnTrace);
	result &= RUN(ReportsAMalformedPersonFileAndOpensTheRest);
	result &= RUN(ReportsAMissingRelationsFile);
	result &= RUN(ReportsAPersonIdUsedTwice);
	result &= RUN(ReportsConflictingRelationsAfterTheWarnings);
	result &= RUN(AFolderThatDoesNotExistCannotBeRead);
	result &= RUN(AFolderWithoutPersonsOpensWithNobody);
	result &= RUN(ASeparatorAfterTheDataFolderIsNoPartOfThePaths);
	result &= RUN(CopiesStayValidWhenTheContextIsReplaced);
	result &= RUN(EveryPersonOfTheExampleDataCanBeRead);
	result &= RUN(CopiesTheFamiliesOfAFamilyTree);
	result &= RUN(APersonWithoutFamilyHasNoFamiliesInTheFamilyTree);
	result &= RUN(CopiesTheRelativeGeneration);
	result &= RUN(WithoutADataFolderThereIsNoFamilyTree);
	result &= RUN(CopiesThePicturePaths);
	result &= RUN(APersonWithoutPicturesHasNoPicturePaths);
	result &= RUN(CopiesTheRecordingPath);
	result &= RUN(APersonWithoutARecordingHasNoRecordingPath);
	result &= RUN(WithoutADataFolderThereAreNoMedia);
	return result;
}
