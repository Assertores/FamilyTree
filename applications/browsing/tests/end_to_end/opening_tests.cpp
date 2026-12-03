// End-to-end tests of docs/features/ftr_0001.md, Opening a Data Folder, in the window.

#include "opening_tests.hpp"

#include "browsing_application.hpp"

#include <check.hpp>

#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

namespace {

using end_to_end::BrowsingApplication;
using end_to_end::DataFolder;
using end_to_end::Strings;
using end_to_end::TestData;

const char* const theNotice = "Nicht alles im Datenordner konnte gelesen werden.";

bool
Contains(const std::string& aText, const std::string& aPart) {
	return aText.find(aPart) != std::string::npos;
}

// The only message shown so far; empty if there is not exactly one.
std::string
OnlyMessage(const BrowsingApplication& aBrowsing) {
	return aBrowsing.Messages().size() == 1 ? aBrowsing.Messages().front() : std::string();
}

// A folder that may not be read, until the test is over, so that it can be removed.
class Unreadable {
public:
	explicit Unreadable(std::filesystem::path aFolder)
		: myFolder(std::move(aFolder)) {
		std::filesystem::permissions(myFolder, std::filesystem::perms::none);
		std::error_code error;
		const std::filesystem::directory_iterator content(myFolder, error);
		// Windows, and a user who may read everything, need another obstacle.
		if (!error) {
			std::filesystem::permissions(myFolder, std::filesystem::perms::owner_all);
			std::filesystem::remove_all(myFolder);
		}
	}
	Unreadable(const Unreadable&) = delete;
	Unreadable& operator=(const Unreadable&) = delete;
	Unreadable(Unreadable&&) = delete;
	Unreadable& operator=(Unreadable&&) = delete;
	~Unreadable() {
		// Gone already if it needed another obstacle.
		std::error_code ignored;
		std::filesystem::permissions(myFolder, std::filesystem::perms::owner_all, ignored);
	}

private:
	std::filesystem::path myFolder;
};

// Anna is a Parent of Bernd, and Bernd a Parent of Anna.
void
FillWithAConflict(DataFolder& aFolder) {
	aFolder.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"])")
		.AddPerson(2, "2_Bernd", R"("FirstNames": ["Bernd"])")
		.SetRelations({"1,2,StrictlyLower", "2,1,StrictlyLower"});
}

// docs/features/ftr_0001.md#opening-a-data-folder
bool
EveryPersonOfAnOpenedDataFolderIsFound() {
	BrowsingApplication browsing;
	browsing.Open(TestData("three_persons"));
	CHECK(browsing.Search(), (Strings{"Anna Berger", "Bernd Berger", "Clara Berger"}));
	return true;
}

// docs/features/ftr_0001.md#a-person-file-with-an-unsupported-format-version
bool
APersonFileWithAnUnsupportedFormatVersionIsNotFound() {
	BrowsingApplication browsing;
	browsing.Open(TestData("unsupported_format_version"));
	CHECK(browsing.Search(), (Strings{"Anna Berger", "Bernd Berger"}));
	return true;
}

// docs/features/ftr_0001.md#conflicting-generations
bool
ADataFolderWithConflictingGenerationsIsNotOpened() {
	DataFolder folder;
	FillWithAConflict(folder);
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	CHECK(Contains(OnlyMessage(browsing), "widersprechen sich"), true);
	CHECK(browsing.IsDataFolderOpen(), false);
	return true;
}

// docs/features/ftr_0001.md#seeing-what-conflicts
bool
TheRelationsThatConflictAreShown() {
	DataFolder folder;
	FillWithAConflict(folder);
	BrowsingApplication browsing;
	browsing.Answer("Anzeigen …");
	browsing.Open(folder.Path());
	const std::string trace = browsing.TraceOf("relations.csv");
	CHECK(Contains(trace, "makes 1 a Parent of 2"), true);
	CHECK(Contains(trace, "makes 2 a Parent of 1"), true);
	return true;
}

// docs/features/ftr_0001.md#closing-while-the-warnings-are-shown
bool
ClosingTheMainWindowClosesTheWarningsToo() {
	DataFolder folder;
	FillWithAConflict(folder);
	BrowsingApplication browsing;
	browsing.Answer("Anzeigen …");
	browsing.Open(folder.Path());
	CHECK(browsing.IsWarningsWindowOpen(), true);
	CHECK(browsing.EndsWhenClosed(), true);
	CHECK(browsing.IsWarningsWindowOpen(), false);
	return true;
}

// docs/features/ftr_0001.md#a-folder-that-cannot-be-read
bool
AFolderThatCannotBeReadIsNotOpened() {
	DataFolder folder;
	folder.AddPerson(1, "folder/1_Anna");
	const Unreadable unreadable(folder.Path() / "folder");
	BrowsingApplication browsing;
	browsing.Open(folder.Path() / "folder");
	CHECK(Contains(OnlyMessage(browsing), "konnte nicht gelesen werden"), true);
	CHECK(browsing.IsDataFolderOpen(), false);
	return true;
}

// docs/features/ftr_0001.md#a-folder-without-persons
bool
AFolderWithoutPersonsIsNotOpened() {
	const DataFolder folder;
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	CHECK(Contains(OnlyMessage(browsing), "wurden keine Personen gefunden"), true);
	CHECK(browsing.IsDataFolderOpen(), false);
	return true;
}

// docs/features/ftr_0001.md#keeping-the-open-data-folder
bool
AnEmptyFolderKeepsTheOpenDataFolder() {
	const DataFolder empty;
	BrowsingApplication browsing;
	browsing.Open(TestData("three_persons"));
	browsing.Search();
	browsing.ClickCard("Bernd Berger");
	browsing.Answer("OK");
	browsing.Open(empty.Path());
	CHECK(browsing.Messages().size(), 1U);
	CHECK(browsing.Selected(), "Bernd Berger");
	CHECK(browsing.Search(), (Strings{"Anna Berger", "Bernd Berger", "Clara Berger"}));
	return true;
}

// docs/features/ftr_0001.md#without-a-relations-file
bool
ADataFolderWithoutARelationsFileIsOpenedWithANotice() {
	DataFolder folder;
	folder.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"])")
		.AddPerson(2, "2_Bernd", R"("FirstNames": ["Bernd"])")
		.AddPerson(3, "3_Clara", R"("FirstNames": ["Clara"])");
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	CHECK(browsing.Search(), (Strings{"Anna", "Bernd", "Clara"}));
	CHECK(browsing.Shows(theNotice), true);
	return true;
}

// docs/features/ftr_0001.md#a-malformed-person-file
bool
AMalformedPersonFileIsListedWithItsTrace() {
	BrowsingApplication browsing;
	browsing.Open(TestData("malformed_person_file"));
	CHECK(browsing.Shows(theNotice), true);
	browsing.ClickButton("Anzeigen …");
	// Finds it only if it is listed; its Relations are listed, too, as they lead to nobody.
	const std::string trace = browsing.TraceOf("2_Bernd_Berger/data.json");
	CHECK(Contains(trace, "2_Bernd_Berger/data.json"), true);
	CHECK(browsing.Search(), (Strings{"Anna Berger", "Clara Berger"}));
	return true;
}

// docs/features/ftr_0001.md#the-same-person-id-twice
bool
OfTwoPersonsWithTheSamePersonIdTheFirstIsFound() {
	DataFolder folder;
	folder.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"])")
		.AddPerson(1, "2_Berta", R"("FirstNames": ["Berta"])")
		.SetRelations({});
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	CHECK(browsing.Search(), Strings{"Anna"});
	CHECK(browsing.Shows(theNotice), true);
	return true;
}

// docs/features/ftr_0001.md#the-runtime-dependencies-of-the-browsing-application
bool
AboutShowsTheRuntimeDependenciesAndTheirLicenses() {
	BrowsingApplication browsing;
	browsing.ChooseInMenu("Hilfe", "Über …");
	const std::string message = OnlyMessage(browsing);
	CHECK(Contains(message, "Qt"), true);
	CHECK(Contains(message, "GNU Lesser General Public License, Version 3"), true);
	CHECK(Contains(message, "FFmpeg"), true);
	CHECK(Contains(message, "GNU Lesser General Public License, Version 2.1 oder neuer"), true);
	CHECK(Contains(message, "Microsoft Visual C++ Runtime"), true);
	CHECK(Contains(message, "Microsoft-Software-Lizenzbedingungen"), true);
	return true;
}

} // namespace

bool
OpeningSuite() {
	auto result = SUITE("Opening a Data Folder");
	result &= RUN(EveryPersonOfAnOpenedDataFolderIsFound);
	result &= RUN(APersonFileWithAnUnsupportedFormatVersionIsNotFound);
	result &= RUN(ADataFolderWithConflictingGenerationsIsNotOpened);
	result &= RUN(TheRelationsThatConflictAreShown);
	result &= RUN(ClosingTheMainWindowClosesTheWarningsToo);
	result &= RUN(AFolderThatCannotBeReadIsNotOpened);
	result &= RUN(AFolderWithoutPersonsIsNotOpened);
	result &= RUN(AnEmptyFolderKeepsTheOpenDataFolder);
	result &= RUN(ADataFolderWithoutARelationsFileIsOpenedWithANotice);
	result &= RUN(AMalformedPersonFileIsListedWithItsTrace);
	result &= RUN(OfTwoPersonsWithTheSamePersonIdTheFirstIsFound);
	result &= RUN(AboutShowsTheRuntimeDependenciesAndTheirLicenses);
	return result;
}
