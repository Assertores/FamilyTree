// End-to-end tests of docs/features/ftr_0003.md, Seeing the Details of a Person, in the window.

#include "details_tests.hpp"

#include "browsing_application.hpp"

#include <check.hpp>

#include <algorithm>
#include <filesystem>
#include <string>

namespace {

using end_to_end::BrowsingApplication;
using end_to_end::DataFolder;
using end_to_end::Strings;
using end_to_end::TestData;

// Selects the Person whose card has this name.
void
Select(
	BrowsingApplication& aBrowsing,
	const std::filesystem::path& aDataFolder,
	const std::string& aName) {
	aBrowsing.Open(aDataFolder);
	aBrowsing.Search();
	aBrowsing.ClickCard(aName);
}

// Whether the Details show every one of the texts beside this label, however they are separated.
bool
DetailHolds(
	const BrowsingApplication& aBrowsing,
	const std::string& aLabel,
	const Strings& aTexts) {
	const std::string shown = aBrowsing.Detail(aLabel).value_or("");
	return std::all_of(aTexts.begin(), aTexts.end(), [&shown](const std::string& aText) {
		return shown.find(aText) != std::string::npos;
	});
}

// docs/features/ftr_0003.md#seeing-every-detail
bool
EveryDetailOfTheSelectedPersonIsShown() {
	BrowsingApplication browsing;
	Select(browsing, TestData("details"), "Dr. Johanna von Weber");
	CHECK(browsing.Detail("Titel:"), "Dr.");
	CHECK(DetailHolds(browsing, "Vornamen:", {"Johanna", "Maria"}), true);
	CHECK(browsing.Detail("Adelstitel:"), "von");
	CHECK(browsing.Detail("Nachnamen:"), "Weber");
	CHECK(browsing.Detail("Geschlecht:"), "weiblich");
	CHECK(browsing.Detail("Geburtsdatum:"), "12.03.1851");
	CHECK(browsing.Detail("Geburtsort:"), "Nürnberg");
	CHECK(browsing.Detail("Sterbedatum:"), "07.09.1923");
	CHECK(browsing.Detail("Sterbeort:"), "Fürth");
	CHECK(DetailHolds(browsing, "Berufe:", {"Lehrerin", "Organistin"}), true);
	CHECK(
		DetailHolds(
			browsing,
			"Wohnorte:",
			{"Nürnberg, 12.03.1851 bis 1875", "Fürth, 1875 bis 07.09.1923"}),
		true);
	CHECK(browsing.Detail("Bemerkungen:"), "Spielte jeden Sonntag die Orgel.");
	return true;
}

// docs/features/ftr_0003.md#dates-are-shown-as-written
bool
ADateIsShownAsWritten() {
	BrowsingApplication browsing;
	Select(browsing, TestData("details"), "Georg Weber");
	CHECK(browsing.Detail("Geburtsdatum:"), "um 1850");
	return true;
}

// docs/features/ftr_0003.md#unknown-details
bool
AMissingDetailIsShownAsUnknown() {
	BrowsingApplication browsing;
	Select(browsing, TestData("details"), "Luise Weber");
	CHECK(browsing.Detail("Sterbedatum:"), "unbekannt");
	return true;
}

// docs/features/ftr_0003.md#a-detail-known-not-to-exist
bool
AnEmptyDetailIsShownAsNotExisting() {
	DataFolder folder;
	folder.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"], "TitleOfNobility": "")")
		.SetRelations({});
	BrowsingApplication browsing;
	Select(browsing, folder.Path(), "Anna");
	CHECK(browsing.Detail("Adelstitel:"), "gibt es nicht");
	return true;
}

// docs/features/ftr_0003.md#a-detail-in-another-script
bool
ADetailInAnotherScriptIsShownAsWritten() {
	DataFolder folder;
	folder.AddPerson(1, "1_Harmony", R"("LastNames": ["Βαλντέζ"])").SetRelations({});
	BrowsingApplication browsing;
	Select(browsing, folder.Path(), "Βαλντέζ");
	CHECK(browsing.Detail("Nachnamen:"), "Βαλντέζ");
	return true;
}

// docs/features/ftr_0003.md#nobody-selected
bool
NoDetailsAreShownWhileNobodyIsSelected() {
	BrowsingApplication browsing;
	browsing.Open(TestData("details"));
	CHECK(browsing.ShowsDetails(), false);
	return true;
}

// docs/features/ftr_0003.md#a-card-with-missing-parts
bool
ACardLeavesOutWhatIsMissing() {
	DataFolder folder;
	folder.AddPerson(1, "1_Huber", R"("LastNames": ["Huber"], "PlaceOfBirth": "Würzburg")")
		.SetRelations({});
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	browsing.Enter("Nachnamen:", "Huber");
	browsing.Search();
	CHECK(browsing.Cards(), Strings{"Huber\n* Würzburg"});
	return true;
}

// docs/features/ftr_0003.md#a-card-without-a-name
// Sara Paul of the example data has only "Version" and "Id" in her Person File.
bool
ACardWithoutANameShowsThePersonId() {
	BrowsingApplication browsing;
	browsing.Open(TestData("example"));
	browsing.Search();
	const Strings cards = browsing.Cards();
	CHECK(std::count(cards.begin(), cards.end(), "Name unbekannt (15)"), 1);
	return true;
}

} // namespace

bool
DetailsSuite() {
	auto result = SUITE("Seeing the Details of a Person");
	result &= RUN(EveryDetailOfTheSelectedPersonIsShown);
	result &= RUN(ADateIsShownAsWritten);
	result &= RUN(AMissingDetailIsShownAsUnknown);
	result &= RUN(AnEmptyDetailIsShownAsNotExisting);
	result &= RUN(ADetailInAnotherScriptIsShownAsWritten);
	result &= RUN(NoDetailsAreShownWhileNobodyIsSelected);
	result &= RUN(ACardLeavesOutWhatIsMissing);
	result &= RUN(ACardWithoutANameShowsThePersonId);
	return result;
}
