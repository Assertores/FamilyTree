// End-to-end tests of docs/features/ftr_0002.md, Searching for a Person, in the window.

#include "searching_tests.hpp"

#include "browsing_application.hpp"

#include <check.hpp>

#include <algorithm>
#include <string>

namespace {

using end_to_end::BrowsingApplication;
using end_to_end::DataFolder;
using end_to_end::Strings;
using end_to_end::TestData;

bool
Contains(const Strings& aTexts, const std::string& aText) {
	return std::find(aTexts.begin(), aTexts.end(), aText) != aTexts.end();
}

// Philippa Rosa Polly Perry of the example data, who has a Recording.
const char* const thePhilippa = "Prof. Dr. Philippa von und zu Perry ♪";

// Anna Huber, born in Würzburg, Karl Huber, born in Hamburg, and Rosa Roth, born in Würzburg.
void
FillWithHubersAndRoth(DataFolder& aFolder) {
	const std::string huber = R"(, "LastNames": ["Huber"], "PlaceOfBirth": )";
	const std::string roth = R"(, "LastNames": ["Roth"], "PlaceOfBirth": )";
	aFolder.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"])" + huber + R"("Würzburg")")
		.AddPerson(2, "2_Karl", R"("FirstNames": ["Karl"])" + huber + R"("Hamburg")")
		.AddPerson(3, "3_Rosa", R"("FirstNames": ["Rosa"])" + roth + R"("Würzburg")")
		.SetRelations({});
}

// docs/features/ftr_0002.md#searching-for-a-second-first-name
bool
FindsAPersonByTheirSecondFirstName() {
	BrowsingApplication browsing;
	browsing.Open(TestData("example"));
	browsing.Enter("Vornamen:", "Rosa");
	CHECK(Contains(browsing.Search(), thePhilippa), true);
	return true;
}

// docs/features/ftr_0002.md#searching-for-part-of-a-name
bool
FindsAPersonByPartOfTheirLastName() {
	BrowsingApplication browsing;
	browsing.Open(TestData("example"));
	browsing.Enter("Nachnamen:", "Per");
	CHECK(Contains(browsing.Search(), thePhilippa), true);
	return true;
}

// docs/features/ftr_0002.md#empty-search-fields-are-ignored
bool
EmptySearchFieldsAreIgnored() {
	BrowsingApplication browsing;
	browsing.Open(TestData("three_persons"));
	browsing.Enter("Vornamen:", "Anna");
	CHECK(Contains(browsing.Search(), "Anna Berger"), true);
	return true;
}

// docs/features/ftr_0002.md#a-missing-detail-does-not-match
// Sara Paul of the example data has only "Version" and "Id" in her Person File.
bool
AMissingDetailDoesNotMatch() {
	BrowsingApplication browsing;
	browsing.Open(TestData("example"));
	CHECK(Contains(browsing.Search(), "Name unbekannt (15)"), true);
	browsing.Type("Geburtsort:", "a");
	CHECK(Contains(browsing.Search(), "Name unbekannt (15)"), false);
	return true;
}

// docs/features/ftr_0002.md#nothing-searched-yet
bool
NobodyIsListedOrSelectedBeforeTheFirstSearch() {
	BrowsingApplication browsing;
	browsing.Open(TestData("three_persons"));
	CHECK(browsing.Names(), Strings{});
	CHECK(browsing.Selected(), "");
	return true;
}

// docs/features/ftr_0002.md#searching-without-any-entry
bool
ASearchWithoutAnyEntryFindsEveryone() {
	BrowsingApplication browsing;
	browsing.Open(TestData("three_persons"));
	CHECK(browsing.Search(), (Strings{"Anna Berger", "Bernd Berger", "Clara Berger"}));
	return true;
}

// docs/features/ftr_0002.md#everything-must-match
bool
EveryEntryMustMatch() {
	DataFolder folder;
	FillWithHubersAndRoth(folder);
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	browsing.Enter("Nachnamen:", "Huber");
	browsing.Type("Geburtsort:", "Würzburg");
	CHECK(browsing.Search(), Strings{"Anna Huber"});
	return true;
}

// docs/features/ftr_0002.md#only-some-must-match
bool
WithTheSliderAtOneEntryOneMustMatch() {
	DataFolder folder;
	FillWithHubersAndRoth(folder);
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	browsing.Enter("Nachnamen:", "Huber");
	browsing.Type("Geburtsort:", "Würzburg");
	browsing.MoveSliderToOne();
	Strings found = browsing.Search();
	std::sort(found.begin(), found.end());
	CHECK(found, (Strings{"Anna Huber", "Karl Huber", "Rosa Roth"}));
	return true;
}

// docs/features/ftr_0002.md#several-first-names
bool
EveryFirstNameMustMatch() {
	DataFolder folder;
	// A card shows only the first of the first names, so the last names tell the Persons apart.
	folder.AddPerson(1, "1_Both", R"("FirstNames": ["Anna", "Maria"], "LastNames": ["Huber"])")
		.AddPerson(2, "2_Anna", R"("FirstNames": ["Anna"], "LastNames": ["Roth"])")
		.AddPerson(3, "3_Maria", R"("FirstNames": ["Maria"], "LastNames": ["Lang"])")
		.SetRelations({});
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	browsing.Enter("Vornamen:", "Anna");
	browsing.Enter("Vornamen:", "Maria");
	CHECK(browsing.Search(), Strings{"Anna Huber"});
	return true;
}

// docs/features/ftr_0002.md#a-name-without-enter
// Another Person shows that the name was searched for.
bool
ANameWithoutEnterIsSearchedFor() {
	BrowsingApplication browsing;
	browsing.Open(TestData("three_persons"));
	browsing.Type("Vornamen:", "Anna");
	CHECK(browsing.Search(), Strings{"Anna Berger"});
	return true;
}

// docs/features/ftr_0002.md#searching-for-a-place-of-residence
bool
FindsAPersonByTheirPlaceOfResidence() {
	DataFolder folder;
	folder
		.AddPerson(
			1,
			"1_Anna",
			R"("FirstNames": ["Anna"], )"
			R"("PlaceOfResidence": [{"Name": "Hamburg", "StartDate": "1871"}])")
		.SetRelations({});
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	browsing.Enter("Wohnorte:", "Hamburg");
	CHECK(browsing.Search(), Strings{"Anna"});
	return true;
}

// docs/features/ftr_0002.md#nobody-found
bool
TheNumberOfPersonsFoundIsZeroIfNobodyIsFound() {
	BrowsingApplication browsing;
	browsing.Open(TestData("three_persons"));
	browsing.Enter("Nachnamen:", "Roth");
	CHECK(browsing.Search(), Strings{});
	CHECK(browsing.Shows("0 Personen gefunden"), true);
	return true;
}

// docs/features/ftr_0002.md#the-order-of-the-persons-found
bool
ThePersonsFoundAreSortedAsGermanSorts() {
	DataFolder folder;
	folder.AddPerson(1, "1_Pohl", R"("LastNames": ["Pohl"])")
		.AddPerson(2, "2_Öztürk", R"("LastNames": ["Öztürk"])")
		.AddPerson(3, "3_Müller", R"("LastNames": ["Müller"])")
		.SetRelations({});
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	CHECK(browsing.Search(), (Strings{"Müller", "Öztürk", "Pohl"}));
	return true;
}

// docs/features/ftr_0002.md#changing-a-field-after-a-search
bool
AChangedFieldKeepsThePersonsFound() {
	BrowsingApplication browsing;
	browsing.Open(TestData("three_persons"));
	browsing.Enter("Vornamen:", "Anna");
	CHECK(browsing.Search(), Strings{"Anna Berger"});
	browsing.Enter("Vornamen:", "Maria");
	browsing.Type("Geburtsort:", "Würzburg");
	CHECK(browsing.Names(), Strings{"Anna Berger"});
	return true;
}

// docs/features/ftr_0002.md#selecting-a-person-found
bool
AClickOnACardSelectsThePerson() {
	BrowsingApplication browsing;
	browsing.Open(TestData("three_persons"));
	const Strings found = browsing.Search();
	browsing.ClickCard("Bernd Berger");
	CHECK(browsing.Selected(), "Bernd Berger");
	CHECK(browsing.Detail("Vornamen:"), "Bernd");
	CHECK(browsing.Names(), found);
	return true;
}

// docs/features/ftr_0002.md#searching-in-another-data-folder
bool
AnotherDataFolderStartsTheSearchAnew() {
	BrowsingApplication browsing;
	browsing.Open(TestData("three_persons"));
	browsing.Enter("Vornamen:", "Anna");
	browsing.Type("Nachnamen:", "Berger");
	CHECK(browsing.Search(), Strings{"Anna Berger"});
	browsing.Type("Berufe:", "Näherin");
	browsing.Type("Geburtsort:", "Würzburg");
	CHECK(browsing.Entered().size(), 4U);
	browsing.Open(TestData("details"));
	CHECK(browsing.Entered(), Strings{});
	CHECK(browsing.Names(), Strings{});
	return true;
}

} // namespace

bool
SearchingSuite() {
	auto result = SUITE("Searching for a Person");
	result &= RUN(FindsAPersonByTheirSecondFirstName);
	result &= RUN(FindsAPersonByPartOfTheirLastName);
	result &= RUN(EmptySearchFieldsAreIgnored);
	result &= RUN(AMissingDetailDoesNotMatch);
	result &= RUN(NobodyIsListedOrSelectedBeforeTheFirstSearch);
	result &= RUN(ASearchWithoutAnyEntryFindsEveryone);
	result &= RUN(EveryEntryMustMatch);
	result &= RUN(WithTheSliderAtOneEntryOneMustMatch);
	result &= RUN(EveryFirstNameMustMatch);
	result &= RUN(ANameWithoutEnterIsSearchedFor);
	result &= RUN(FindsAPersonByTheirPlaceOfResidence);
	result &= RUN(TheNumberOfPersonsFoundIsZeroIfNobodyIsFound);
	result &= RUN(ThePersonsFoundAreSortedAsGermanSorts);
	result &= RUN(AChangedFieldKeepsThePersonsFound);
	result &= RUN(AClickOnACardSelectsThePerson);
	result &= RUN(AnotherDataFolderStartsTheSearchAnew);
	return result;
}
