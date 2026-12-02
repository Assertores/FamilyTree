// End-to-end tests of docs/features/ftr_0004.md, Exploring the Family Tree, in the window. The
// Persons of the scenarios have first names that start with their letter, e.g. A is Anna.

#include "family_tree_tests.hpp"

#include "browsing_application.hpp"

#include <check.hpp>
#include <person.hpp>

#include <QRect>
#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace {

using end_to_end::BrowsingApplication;
using end_to_end::DataFolder;
using end_to_end::Strings;
using end_to_end::TreeCard;
using Ids = std::vector<PersonId>;

constexpr PersonId theA = 1;
constexpr PersonId theB = 2;
constexpr PersonId theC = 3;
constexpr PersonId theD = 4;
constexpr PersonId theE = 5;
constexpr PersonId theF = 6;
constexpr PersonId theG = 7;
constexpr PersonId theH = 8;
constexpr PersonId theI = 9;
constexpr PersonId theJ = 10;
constexpr PersonId theK = 11;
constexpr PersonId theL = 12;
constexpr PersonId theP = 13;
constexpr PersonId theQ = 14;
constexpr PersonId theR = 15;
constexpr PersonId theS = 16;

const std::map<PersonId, std::string>&
Names() {
	static const std::map<PersonId, std::string> names{
		{theA, "Anna"},
		{theB, "Bernd"},
		{theC, "Carl"},
		{theD, "Dora"},
		{theE, "Emil"},
		{theF, "Frieda"},
		{theG, "Gustav"},
		{theH, "Hanna"},
		{theI, "Ida"},
		{theJ, "Jakob"},
		{theK, "Karl"},
		{theL, "Lena"},
		{theP, "Paul"},
		{theQ, "Quirin"},
		{theR, "Rosa"},
		{theS, "Sophie"},
	};
	return names;
}

// Every Person of the scenarios, in the Relations the Given of one names; the others are in none,
// which does not change any Family Tree.
void
Fill(DataFolder& aFolder, const Strings& aRelations) {
	for (const auto& [person, name] : Names()) {
		aFolder.AddPerson(
			person,
			std::to_string(person) + "_" + name,
			R"("FirstNames": [")" + name + R"("])");
	}
	aFolder.SetRelations(aRelations);
}

// A and B are the Parents of C and D, E and F the Parents of A, and C and G the Parents of H.
Strings
Family() {
	return {
		"1,3,StrictlyLower",
		"2,3,StrictlyLower",
		"1,4,StrictlyLower",
		"2,4,StrictlyLower",
		"5,1,StrictlyLower",
		"6,1,StrictlyLower",
		"3,8,StrictlyLower",
		"7,8,StrictlyLower",
	};
}

// A and B are the Parents of C.
Strings
ParentsOfC() {
	return {"1,3,StrictlyLower", "2,3,StrictlyLower"};
}

// A and B are the Parents of C, and C and G the Parents of H.
Strings
Grandchild() {
	return {
		"1,3,StrictlyLower",
		"2,3,StrictlyLower",
		"3,8,StrictlyLower",
		"7,8,StrictlyLower",
	};
}

// Opens the Data Folder, selects the Person through the search, and opens the tab "Stammbaum".
void
ShowFamilyTree(BrowsingApplication& aBrowsing, const DataFolder& aFolder, PersonId aPerson) {
	aBrowsing.Open(aFolder.Path());
	aBrowsing.Search();
	aBrowsing.ClickCard(Names().at(aPerson));
	aBrowsing.OpenTab("Stammbaum");
}

void
SetDistance(BrowsingApplication& aBrowsing, int aDistance) {
	aBrowsing.Replace("Entfernung:", std::to_string(aDistance));
}

Ids
Shown(const std::vector<TreeCard>& aCards) {
	Ids persons;
	for (const TreeCard& card : aCards) {
		persons.push_back(card.person);
	}
	std::sort(persons.begin(), persons.end());
	return persons;
}

// The row of each Person shown, counted from the top.
std::map<PersonId, int>
Rows(const std::vector<TreeCard>& aCards) {
	std::set<int> tops;
	for (const TreeCard& card : aCards) {
		tops.insert(card.place.top());
	}
	std::map<PersonId, int> rows;
	for (const TreeCard& card : aCards) {
		rows[card.person] =
			static_cast<int>(std::distance(tops.begin(), tops.find(card.place.top())));
	}
	return rows;
}

// The card of the Person; an empty one if it is not shown.
TreeCard
CardOf(const std::vector<TreeCard>& aCards, PersonId aPerson) {
	const auto found = std::find_if(aCards.begin(), aCards.end(), [aPerson](const TreeCard& aCard) {
		return aCard.person == aPerson;
	});
	return found == aCards.end() ? TreeCard() : *found;
}

// Whether only the card of this Person is highlighted.
bool
IsOnlyHighlighted(const std::vector<TreeCard>& aCards, PersonId aPerson) {
	return std::all_of(aCards.begin(), aCards.end(), [aPerson](const TreeCard& aCard) {
		return aCard.isHighlighted == (aCard.person == aPerson);
	});
}

// The cards together.
QRect
Extent(const std::vector<TreeCard>& aCards) {
	QRect all;
	for (const TreeCard& card : aCards) {
		all = all.united(card.place);
	}
	return all;
}

// Whether the card of the Person is in the middle of the viewport, or, in a direction in which the
// whole Family Tree fits, the Family Tree is.
bool
IsInTheMiddle(const BrowsingApplication& aBrowsing, PersonId aPerson) {
	// Half a pixel of rounding on either side, of what is in the middle and of the viewport.
	constexpr int near = 2;
	const QRect viewport = aBrowsing.Viewport();
	const auto cards = aBrowsing.TreeCards();
	const QRect all = Extent(cards);
	const QRect card = CardOf(cards, aPerson).place;
	const QRect& acrossInTheMiddle = all.width() <= viewport.width() ? all : card;
	const QRect& downInTheMiddle = all.height() <= viewport.height() ? all : card;
	return std::abs(acrossInTheMiddle.center().x() - viewport.center().x()) <= near
		   && std::abs(downInTheMiddle.center().y() - viewport.center().y()) <= near;
}

// A Family Tree wider than the viewport: a Parent with many Children.
constexpr PersonId theParent = 1;
constexpr PersonId theChildren = 30;

void
FillWide(DataFolder& aFolder) {
	Strings rows;
	aFolder.AddPerson(theParent, "1_Vater", R"("FirstNames": ["Vater"])");
	for (PersonId child = theParent + 1; child <= theParent + theChildren; ++child) {
		const std::string name = "Kind" + std::to_string(child);
		aFolder.AddPerson(
			child,
			std::to_string(child) + "_" + name,
			R"("FirstNames": [")" + name + R"("])");
		rows.push_back("1," + std::to_string(child) + ",StrictlyLower");
	}
	aFolder.SetRelations(rows);
}

// Selects the Parent through the search, as the cards of the Children would hide it.
void
SelectTheParent(BrowsingApplication& aBrowsing, const DataFolder& aFolder) {
	aBrowsing.Open(aFolder.Path());
	aBrowsing.Enter("Vornamen:", "Vater");
	aBrowsing.Search();
	aBrowsing.ClickCard("Vater");
}

// The card nearest to the middle of the viewport, other than the one of this Person.
TreeCard
NearestToTheMiddle(const BrowsingApplication& aBrowsing, PersonId aOther) {
	const int middle = aBrowsing.Viewport().center().x();
	TreeCard nearest;
	int distance = 0;
	for (const TreeCard& card : aBrowsing.TreeCards()) {
		const int cardDistance = std::abs(card.place.center().x() - middle);
		if (card.person != aOther && (nearest.person == 0 || cardDistance < distance)) {
			nearest = card;
			distance = cardDistance;
		}
	}
	return nearest;
}

// docs/features/ftr_0004.md#the-closest-family
bool
TheClosestFamilyIsShownInThreeRows() {
	DataFolder folder;
	Fill(folder, Family());
	BrowsingApplication browsing;
	ShowFamilyTree(browsing, folder, theA);
	SetDistance(browsing, 0);
	const auto cards = browsing.TreeCards();
	CHECK(Shown(cards), (Ids{theA, theB, theC, theD, theE, theF}));
	auto rows = Rows(cards);
	CHECK(rows[theE], 0);
	CHECK(rows[theF], 0);
	CHECK(rows[theA], 1);
	CHECK(rows[theB], 1);
	CHECK(rows[theC], 2);
	CHECK(rows[theD], 2);
	return true;
}

// docs/features/ftr_0004.md#one-step-further
bool
OneStepFurtherShowsTheFamilyOfAChild() {
	DataFolder folder;
	Fill(folder, Grandchild());
	BrowsingApplication browsing;
	ShowFamilyTree(browsing, folder, theA);
	SetDistance(browsing, 1);
	const auto cards = browsing.TreeCards();
	CHECK(Shown(cards), (Ids{theA, theB, theC, theG, theH}));
	auto rows = Rows(cards);
	CHECK(rows[theG], rows[theC]);
	return true;
}

// docs/features/ftr_0004.md#families-stay-whole
bool
BothParentsAreShownAboveTheirChild() {
	DataFolder folder;
	Fill(folder, ParentsOfC());
	BrowsingApplication browsing;
	ShowFamilyTree(browsing, folder, theC);
	SetDistance(browsing, 0);
	const auto cards = browsing.TreeCards();
	CHECK(Shown(cards), (Ids{theA, theB, theC}));
	auto rows = Rows(cards);
	CHECK(rows[theA] < rows[theC], true);
	CHECK(rows[theB] < rows[theC], true);
	return true;
}

// docs/features/ftr_0004.md#a-person-without-a-family
bool
APersonWithoutAFamilyIsShownAlone() {
	DataFolder folder;
	Fill(folder, ParentsOfC());
	BrowsingApplication browsing;
	ShowFamilyTree(browsing, folder, theI);
	CHECK(Shown(browsing.TreeCards()), Ids{theI});
	return true;
}

// docs/features/ftr_0004.md#changing-the-distance
bool
ALargerDistanceShowsTheFamilyOfAChild() {
	DataFolder folder;
	Fill(folder, Grandchild());
	BrowsingApplication browsing;
	ShowFamilyTree(browsing, folder, theA);
	SetDistance(browsing, 0);
	CHECK(Shown(browsing.TreeCards()), (Ids{theA, theB, theC}));
	SetDistance(browsing, 1);
	CHECK(Shown(browsing.TreeCards()), (Ids{theA, theB, theC, theG, theH}));
	return true;
}

// docs/features/ftr_0004.md#the-distance-stays-with-the-next-person
bool
TheDistanceStaysWithTheNextPerson() {
	DataFolder folder;
	Fill(folder, ParentsOfC());
	BrowsingApplication browsing;
	ShowFamilyTree(browsing, folder, theA);
	SetDistance(browsing, 2);
	browsing.ClickTreeCard(theC);
	CHECK(browsing.FieldText("Entfernung:"), "2");
	const auto cards = browsing.TreeCards();
	CHECK(Shown(cards), (Ids{theA, theB, theC}));
	CHECK(IsOnlyHighlighted(cards, theC), true);
	CHECK(IsInTheMiddle(browsing, theC), true);
	return true;
}

// docs/features/ftr_0004.md#selecting-a-person-in-the-family-tree
bool
AClickOnACardSelectsItsPerson() {
	DataFolder folder;
	Fill(folder, ParentsOfC());
	BrowsingApplication browsing;
	ShowFamilyTree(browsing, folder, theA);
	browsing.ClickTreeCard(theC);
	CHECK(browsing.Selected(), "Carl");
	CHECK(browsing.Detail("Vornamen:"), "Carl");
	const auto cards = browsing.TreeCards();
	CHECK(IsOnlyHighlighted(cards, theC), true);
	CHECK(IsInTheMiddle(browsing, theC), true);
	return true;
}

// docs/features/ftr_0004.md#the-distance-starts-at-1
// At the Distance 1, H shows the Families of C and G, but not the one of E and F.
bool
AnotherDataFolderStartsAtTheDistance1() {
	DataFolder folder("first");
	Fill(folder, Family());
	DataFolder other("other");
	Fill(other, Family());
	BrowsingApplication browsing;
	ShowFamilyTree(browsing, folder, theA);
	SetDistance(browsing, 3);
	browsing.OpenTab("Suche");
	ShowFamilyTree(browsing, other, theH);
	CHECK(browsing.FieldText("Entfernung:"), "1");
	CHECK(Shown(browsing.TreeCards()), (Ids{theA, theB, theC, theD, theG, theH}));
	return true;
}

// docs/features/ftr_0004.md#a-distance-beyond-the-family
bool
ADistanceBeyondTheFamilyShowsEverything() {
	DataFolder folder;
	Fill(folder, ParentsOfC());
	BrowsingApplication browsing;
	ShowFamilyTree(browsing, folder, theA);
	SetDistance(browsing, 7);
	CHECK(Shown(browsing.TreeCards()), (Ids{theA, theB, theC}));
	CHECK(browsing.FieldText("Entfernung:"), "7");
	return true;
}

// docs/features/ftr_0004.md#a-child-further-down
// S is the only card in its row, and the lines of R to S and of S to K end at its card, so a line
// that crosses the whole row beside it is the one from P and Q to J.
bool
TheLineToAChildFurtherDownPassesBesideTheCards() {
	DataFolder folder;
	Fill(
		folder,
		{
			"13,10,StrictlyLower",
			"14,10,StrictlyLower",
			"15,16,StrictlyLower",
			"16,11,StrictlyLower",
			"10,12,StrictlyLower",
			"11,12,StrictlyLower",
		});
	BrowsingApplication browsing;
	ShowFamilyTree(browsing, folder, theJ);
	SetDistance(browsing, 1);
	const auto cards = browsing.TreeCards();
	auto rows = Rows(cards);
	CHECK(rows[theP], rows[theJ] - 2);
	CHECK(rows[theQ], rows[theJ] - 2);
	CHECK(rows[theS], rows[theJ] - 1);
	CHECK(browsing.HasLineAcross(CardOf(cards, theS).place), true);
	return true;
}

// docs/features/ftr_0004.md#moving-the-family-tree
bool
ADragThatStartsOnACardMovesTheFamilyTree() {
	DataFolder folder;
	FillWide(folder);
	BrowsingApplication browsing;
	SelectTheParent(browsing, folder);
	browsing.OpenTab("Stammbaum");
	CHECK(Extent(browsing.TreeCards()).width() > browsing.Viewport().width(), true);
	const TreeCard card = NearestToTheMiddle(browsing, theParent);
	constexpr int distance = 150;
	browsing.DragTreeCard(card.person, {distance, 0});
	const TreeCard moved = CardOf(browsing.TreeCards(), card.person);
	CHECK(moved.place.left(), card.place.left() + distance);
	CHECK(moved.place.top(), card.place.top());
	CHECK(moved.isHighlighted, false);
	CHECK(browsing.Selected(), "Vater");
	return true;
}

// docs/features/ftr_0004.md#zooming
bool
TheZoomStaysWithTheNextPersonWithinItsLimits() {
	DataFolder folder;
	FillWide(folder);
	BrowsingApplication browsing;
	SelectTheParent(browsing, folder);
	browsing.OpenTab("Beziehungen");
	const int size = browsing.Places("Vater").front().height();
	browsing.OpenTab("Stammbaum");
	CHECK(CardOf(browsing.TreeCards(), theParent).place.height(), size);
	browsing.TurnWheel(-1);
	const TreeCard other = NearestToTheMiddle(browsing, theParent);
	browsing.ClickTreeCard(other.person);
	const auto cards = browsing.TreeCards();
	CHECK(IsOnlyHighlighted(cards, other.person), true);
	const int smaller = CardOf(cards, other.person).place.height();
	CHECK(smaller < size, true);
	// Zooming in stops at the size of the cards in the tab Relations.
	browsing.TurnWheel(10);
	CHECK(CardOf(browsing.TreeCards(), other.person).place.height(), size);
	// Zooming out stops once the whole Family Tree fits: further out changes nothing, and one step
	// back in does not fit any more.
	browsing.TurnWheel(-50);
	const int smallest = CardOf(browsing.TreeCards(), other.person).place.height();
	CHECK(browsing.Viewport().contains(Extent(browsing.TreeCards())), true);
	browsing.TurnWheel(-1);
	CHECK(CardOf(browsing.TreeCards(), other.person).place.height(), smallest);
	browsing.TurnWheel(1);
	CHECK(browsing.Viewport().contains(Extent(browsing.TreeCards())), false);
	return true;
}

} // namespace

bool
FamilyTreeSuite() {
	auto result = SUITE("Exploring the Family Tree");
	result &= RUN(TheClosestFamilyIsShownInThreeRows);
	result &= RUN(OneStepFurtherShowsTheFamilyOfAChild);
	result &= RUN(BothParentsAreShownAboveTheirChild);
	result &= RUN(APersonWithoutAFamilyIsShownAlone);
	result &= RUN(ALargerDistanceShowsTheFamilyOfAChild);
	result &= RUN(TheDistanceStaysWithTheNextPerson);
	result &= RUN(AClickOnACardSelectsItsPerson);
	result &= RUN(AnotherDataFolderStartsAtTheDistance1);
	result &= RUN(ADistanceBeyondTheFamilyShowsEverything);
	result &= RUN(TheLineToAChildFurtherDownPassesBesideTheCards);
	result &= RUN(ADragThatStartsOnACardMovesTheFamilyTree);
	result &= RUN(TheZoomStaysWithTheNextPersonWithinItsLimits);
	return result;
}
