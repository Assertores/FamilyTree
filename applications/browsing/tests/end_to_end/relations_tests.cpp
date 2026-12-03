// End-to-end tests of docs/features/ftr_0012.md, Exploring the Relations of a Person, in the
// window. A, B and C of the scenarios are Anna (1), Berta (2) and Carl (3).

#include "relations_tests.hpp"

#include "browsing_application.hpp"

#include <check.hpp>

#include <QRect>
#include <string>
#include <vector>

namespace {

using end_to_end::BrowsingApplication;
using end_to_end::DataFolder;
using end_to_end::Strings;

void
Fill(DataFolder& aFolder, const Strings& aRelations) {
	aFolder.AddPerson(1, "1_Anna", R"("FirstNames": ["Anna"])")
		.AddPerson(2, "2_Berta", R"("FirstNames": ["Berta"])")
		.AddPerson(3, "3_Carl", R"("FirstNames": ["Carl"])")
		.SetRelations(aRelations);
}

// Selects a Person and opens the tab "Beziehungen".
void
ShowRelations(BrowsingApplication& aBrowsing, const DataFolder& aFolder, const std::string& aName) {
	aBrowsing.Open(aFolder.Path());
	aBrowsing.Search();
	aBrowsing.ClickCard(aName);
	aBrowsing.OpenTab("Beziehungen");
}

// Where the only card with this name is; an empty place if there is not exactly one.
QRect
Place(const BrowsingApplication& aBrowsing, const std::string& aName) {
	const std::vector<QRect> places = aBrowsing.Places(aName);
	return places.size() == 1 ? places.front() : QRect();
}

bool
IsAbove(const QRect& aUpper, const QRect& aLower) {
	return !aUpper.isEmpty() && !aLower.isEmpty() && aUpper.bottom() < aLower.top();
}

bool
IsBeside(const QRect& aOne, const QRect& aOther) {
	const bool areApart = aOne.right() < aOther.left() || aOther.right() < aOne.left();
	const bool areOnOneHeight = aOne.top() <= aOther.bottom() && aOther.top() <= aOne.bottom();
	return !aOne.isEmpty() && !aOther.isEmpty() && areApart && areOnOneHeight;
}

// docs/features/ftr_0012.md#parents-above-and-children-below
bool
ParentsAreAboveAndChildrenBelow() {
	DataFolder folder;
	Fill(folder, {"2,1,StrictlyLower", "1,3,StrictlyLower"});
	BrowsingApplication browsing;
	ShowRelations(browsing, folder, "Anna");
	const QRect anna = Place(browsing, "Anna");
	CHECK(IsAbove(Place(browsing, "Berta"), anna), true);
	CHECK(IsAbove(anna, Place(browsing, "Carl")), true);
	return true;
}

// docs/features/ftr_0012.md#whichever-way-a-relation-is-written
bool
ARelationIsShownWhicheverWayItIsWritten() {
	DataFolder folder;
	Fill(folder, {"1,2,StrictlyHigher", "3,1,StrictlyLower"});
	BrowsingApplication browsing;
	ShowRelations(browsing, folder, "Anna");
	const QRect anna = Place(browsing, "Anna");
	CHECK(IsAbove(Place(browsing, "Berta"), anna), true);
	CHECK(IsAbove(Place(browsing, "Carl"), anna), true);
	return true;
}

// docs/features/ftr_0012.md#a-marriage
bool
AMarriageIsALineToThePersonBeside() {
	DataFolder folder;
	Fill(folder, {"1,2,Unrestricted,verheiratet,1872,"});
	BrowsingApplication browsing;
	ShowRelations(browsing, folder, "Anna");
	const QRect anna = Place(browsing, "Anna");
	const QRect berta = Place(browsing, "Berta");
	CHECK(IsBeside(anna, berta), true);
	CHECK(browsing.HasLine(anna, berta), true);
	const Strings texts = browsing.TextsBetween(anna, berta);
	CHECK(texts.size(), 1U);
	CHECK(texts.front().find("verheiratet") != std::string::npos, true);
	CHECK(texts.front().find("1872") != std::string::npos, true);
	return true;
}

// docs/features/ftr_0012.md#a-relation-from-the-other-person
bool
ARelationFromTheOtherPersonIsALineFromThem() {
	DataFolder folder;
	Fill(folder, {"2,1,Unrestricted,Patin,,"});
	BrowsingApplication browsing;
	ShowRelations(browsing, folder, "Anna");
	const QRect anna = Place(browsing, "Anna");
	const QRect berta = Place(browsing, "Berta");
	CHECK(IsBeside(anna, berta), true);
	CHECK(browsing.HasLine(berta, anna), true);
	CHECK(browsing.TextsBetween(anna, berta), Strings{"Patin"});
	return true;
}

// docs/features/ftr_0012.md#walking-from-person-to-person
bool
AClickOnACardSelectsTheOtherPerson() {
	DataFolder folder;
	Fill(folder, {"1,2,Unrestricted,verheiratet,,", "2,3,StrictlyLower"});
	BrowsingApplication browsing;
	ShowRelations(browsing, folder, "Anna");
	browsing.ClickCard("Berta");
	CHECK(browsing.Selected(), "Berta");
	CHECK(browsing.Detail("Vornamen:"), "Berta");
	CHECK(IsAbove(Place(browsing, "Berta"), Place(browsing, "Carl")), true);
	return true;
}

// docs/features/ftr_0012.md#going-back
// Carl is where the tab is opened, so that Anna and Berta are both selected in it.
bool
BackSelectsThePersonBeforeInTheSameTab() {
	DataFolder folder;
	Fill(folder, {"3,1,Unrestricted,Pate,,", "1,2,Unrestricted,verheiratet,,"});
	BrowsingApplication browsing;
	ShowRelations(browsing, folder, "Carl");
	browsing.ClickCard("Anna");
	browsing.ClickCard("Berta");
	CHECK(browsing.Selected(), "Berta");
	browsing.ClickButton("Zurück");
	CHECK(browsing.Selected(), "Anna");
	CHECK(browsing.OpenedTab(), "Beziehungen");
	return true;
}

// docs/features/ftr_0012.md#several-relations-to-the-same-person
bool
SeveralRelationsToAPersonAreSeveralLines() {
	DataFolder folder;
	Fill(folder, {"1,2,Unrestricted,verheiratet,,", "1,2,Unrestricted,Patin,,"});
	BrowsingApplication browsing;
	ShowRelations(browsing, folder, "Anna");
	const QRect anna = Place(browsing, "Anna");
	const QRect berta = Place(browsing, "Berta");
	CHECK(IsBeside(anna, berta), true);
	CHECK(browsing.LineCount(anna, berta), 2);
	CHECK(browsing.LineCount(berta, anna), 2);
	return true;
}

// docs/features/ftr_0012.md#relations-of-different-kinds-to-the-same-person
bool
RelationsOfDifferentKindsToAPersonShowThemTwice() {
	DataFolder folder;
	Fill(folder, {"2,1,StrictlyLower", "2,1,Unrestricted,Pate,,"});
	BrowsingApplication browsing;
	ShowRelations(browsing, folder, "Anna");
	const QRect anna = Place(browsing, "Anna");
	const std::vector<QRect> berta = browsing.Places("Berta");
	CHECK(berta.size(), 2U);
	CHECK(IsAbove(berta.front(), anna), true);
	CHECK(IsBeside(berta.back(), anna), true);
	return true;
}

// docs/features/ftr_0012.md#a-person-without-relations
bool
APersonWithoutRelationsIsShownAlone() {
	DataFolder folder;
	Fill(folder, {"2,3,StrictlyLower"});
	BrowsingApplication browsing;
	ShowRelations(browsing, folder, "Anna");
	CHECK(browsing.Names(), Strings{"Anna"});
	return true;
}

} // namespace

bool
RelationsSuite() {
	auto result = SUITE("Exploring the Relations of a Person");
	result &= RUN(ParentsAreAboveAndChildrenBelow);
	result &= RUN(ARelationIsShownWhicheverWayItIsWritten);
	result &= RUN(AMarriageIsALineToThePersonBeside);
	result &= RUN(ARelationFromTheOtherPersonIsALineFromThem);
	result &= RUN(AClickOnACardSelectsTheOtherPerson);
	result &= RUN(BackSelectsThePersonBeforeInTheSameTab);
	result &= RUN(SeveralRelationsToAPersonAreSeveralLines);
	result &= RUN(RelationsOfDifferentKindsToAPersonShowThemTwice);
	result &= RUN(APersonWithoutRelationsIsShownAlone);
	return result;
}
