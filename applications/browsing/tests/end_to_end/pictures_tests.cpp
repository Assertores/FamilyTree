// End-to-end tests of docs/features/ftr_0006.md, Looking at the Pictures of a Person, in the
// window. What the window would open with the operating system is received instead, so that no
// program starts.

#include "pictures_tests.hpp"

#include "browsing_application.hpp"
#include "url_receiver.hpp"

#include <check.hpp>

#include <QString>
#include <filesystem>
#include <string>
#include <vector>

namespace {

using end_to_end::BrowsingApplication;
using end_to_end::DataFolder;
using end_to_end::TestData;
using Strings = std::vector<std::string>;

const char* const theFailure = "Das Bild konnte nicht angezeigt werden.";

// Anna with three Pictures, one of them in a folder of her Person Folder, Bernd without Pictures,
// Clara with one, and Dora with two, of which the first is no image.
void
AddFamily(DataFolder& aFolder) {
	aFolder
		.AddPerson(
			1,
			"1_Anna",
			R"("FirstNames": ["Anna"], )"
			R"("Images": ["Portrait.png", "Bilder/Garten.png", "Hochzeit.png"])")
		.CopyFile("1_Anna/Portrait.png", "media/1_Anna_Berger/Portrait.png")
		.CopyFile("1_Anna/Bilder/Garten.png", "media/1_Anna_Berger/Bilder/Garten.png")
		.CopyFile("1_Anna/Hochzeit.png", "example/8_Megan_Christensen/Bilder/Hochzeit 1846.png")
		.AddPerson(2, "2_Bernd", R"("FirstNames": ["Bernd"])")
		.AddPerson(3, "3_Clara", R"("FirstNames": ["Clara"], "Images": ["Clara.png"])")
		.CopyFile("3_Clara/Clara.png", "media/1_Anna_Berger/Portrait.png")
		.AddPerson(4, "4_Dora", R"("FirstNames": ["Dora"], "Images": ["Kaputt.png", "Dora.png"])")
		.AddFile("4_Dora/Kaputt.png", "no picture")
		.CopyFile("4_Dora/Dora.png", "media/1_Anna_Berger/Portrait.png")
		.SetRelations({"1,2,StrictlyLower,Sohn,,"});
}

// Opens the Data Folder, and selects the Person through the search, by the name on their card.
void
Select(
	BrowsingApplication& aBrowsing,
	const std::filesystem::path& aFolder,
	const std::string& aCard) {
	aBrowsing.Open(aFolder);
	aBrowsing.Search();
	aBrowsing.ClickCard(aCard);
}

// Whether this Picture is shown, and drawn.
bool
IsDrawn(const BrowsingApplication& aBrowsing, const std::string& aPicture) {
	return aBrowsing.ShownPicture() == aPicture && aBrowsing.DrawsPicture()
		   && !aBrowsing.Shows(theFailure);
}

// docs/features/ftr_0006.md#looking-at-the-pictures
bool
TheFirstPictureIsShown() {
	BrowsingApplication browsing;
	Select(browsing, TestData("media"), "Anna ♪");
	CHECK(IsDrawn(browsing, "1 / 2 Portrait.png"), true);
	return true;
}

// docs/features/ftr_0006.md#switching-between-the-pictures
bool
SwitchingShowsTheNextAndThePreviousPicture() {
	BrowsingApplication browsing;
	Select(browsing, TestData("media"), "Anna ♪");
	browsing.ClickButton(">");
	CHECK(IsDrawn(browsing, "2 / 2 Garten.png"), true);
	browsing.ClickButton("<");
	CHECK(IsDrawn(browsing, "1 / 2 Portrait.png"), true);
	return true;
}

// docs/features/ftr_0006.md#after-moving-the-data-folder: a copy of tests/data/media/ elsewhere.
bool
ThePicturesAreFoundInAMovedDataFolder() {
	DataFolder moved("moved");
	for (const char* file : {
			 "relations.csv",
			 "1_Anna_Berger/data.json",
			 "1_Anna_Berger/Geschichte.wav",
			 "1_Anna_Berger/Portrait.png",
			 "1_Anna_Berger/Bilder/Garten.png",
			 "2_Bernd_Berger/data.json",
		 }) {
		moved.CopyFile(file, std::string("media/") + file);
	}
	BrowsingApplication browsing;
	Select(browsing, moved.Path(), "Anna ♪");
	CHECK(IsDrawn(browsing, "1 / 2 Portrait.png"), true);
	browsing.ClickButton(">");
	CHECK(IsDrawn(browsing, "2 / 2 Garten.png"), true);
	return true;
}

// docs/features/ftr_0006.md#a-person-without-pictures
bool
APersonWithoutPicturesShowsNone() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder.Path(), "Bernd");
	CHECK(browsing.ShownPicture(), "-");
	CHECK(browsing.ShowsButton(">"), false);
	browsing.ClickCard("Clara");
	CHECK(browsing.Selected(), "Clara");
	CHECK(IsDrawn(browsing, "1 / 1 Clara.png"), true);
	return true;
}

// docs/features/ftr_0006.md#round-and-round
bool
SwitchingGoesRoundAndRound() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder.Path(), "Anna");
	browsing.ClickButton(">");
	browsing.ClickButton(">");
	CHECK(IsDrawn(browsing, "3 / 3 Hochzeit.png"), true);
	browsing.ClickButton(">");
	CHECK(IsDrawn(browsing, "1 / 3 Portrait.png"), true);
	browsing.ClickButton("<");
	CHECK(IsDrawn(browsing, "3 / 3 Hochzeit.png"), true);
	return true;
}

// docs/features/ftr_0006.md#another-person
bool
AnotherPersonStartsAtTheirFirstPicture() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder.Path(), "Dora");
	browsing.ClickButton(">");
	CHECK(IsDrawn(browsing, "2 / 2 Dora.png"), true);
	browsing.ClickCard("Anna");
	CHECK(IsDrawn(browsing, "1 / 3 Portrait.png"), true);
	return true;
}

// docs/features/ftr_0006.md#a-single-picture
bool
ASinglePictureOffersNoSwitching() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder.Path(), "Clara");
	CHECK(IsDrawn(browsing, "1 / 1 Clara.png"), true);
	CHECK(browsing.ShowsButton("<"), false);
	CHECK(browsing.ShowsButton(">"), false);
	return true;
}

// docs/features/ftr_0006.md#a-picture-whose-file-is-missing
bool
APictureWhoseFileIsMissingIsLeftOut() {
	DataFolder folder;
	folder
		.AddPerson(1, "1_Emil", R"("FirstNames": ["Emil"], "Images": ["verloren.png", "Emil.png"])")
		.CopyFile("1_Emil/Emil.png", "media/1_Anna_Berger/Portrait.png")
		.SetRelations({});
	BrowsingApplication browsing;
	browsing.Open(folder.Path());
	CHECK(browsing.Shows("Nicht alles im Datenordner konnte gelesen werden."), true);
	browsing.Search();
	browsing.ClickCard("Emil");
	CHECK(IsDrawn(browsing, "1 / 1 Emil.png"), true);
	CHECK(browsing.ShowsButton(">"), false);
	return true;
}

// docs/features/ftr_0006.md#a-picture-that-cannot-be-shown
bool
APictureThatCannotBeShownSaysSo() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder.Path(), "Dora");
	CHECK(browsing.ShownPicture(), "1 / 2 Kaputt.png");
	CHECK(browsing.Shows(theFailure), true);
	CHECK(browsing.DrawsPicture(), false);
	browsing.ClickButton(">");
	CHECK(IsDrawn(browsing, "2 / 2 Dora.png"), true);
	return true;
}

// docs/features/ftr_0006.md#opening-with-the-operating-system
bool
OpenAndShowInFolderHandThePictureToTheOperatingSystem() {
	DataFolder folder;
	AddFamily(folder);
	BrowsingApplication browsing;
	Select(browsing, folder.Path(), "Anna");
	browsing.ClickButton(">");
	const UrlReceiver operatingSystem;
	browsing.ClickButton("Öffnen");
	browsing.ClickButton("Im Ordner zeigen");
	Strings opened;
	for (const QString& path : operatingSystem.opened) {
		opened.push_back(path.toStdString());
	}
	const std::string person = folder.Text() + "/1_Anna";
	CHECK(opened, (Strings{person + "/Bilder/Garten.png", person + "/Bilder"}));
	return true;
}

} // namespace

bool
PicturesSuite() {
	auto result = SUITE("Looking at the Pictures of a Person");
	result &= RUN(TheFirstPictureIsShown);
	result &= RUN(SwitchingShowsTheNextAndThePreviousPicture);
	result &= RUN(ThePicturesAreFoundInAMovedDataFolder);
	result &= RUN(APersonWithoutPicturesShowsNone);
	result &= RUN(SwitchingGoesRoundAndRound);
	result &= RUN(AnotherPersonStartsAtTheirFirstPicture);
	result &= RUN(ASinglePictureOffersNoSwitching);
	result &= RUN(APictureWhoseFileIsMissingIsLeftOut);
	result &= RUN(APictureThatCannotBeShownSaysSo);
	result &= RUN(OpenAndShowInFolderHandThePictureToTheOperatingSystem);
	return result;
}
