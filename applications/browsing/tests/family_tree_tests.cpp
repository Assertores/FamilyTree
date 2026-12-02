// Unit tests of the tab Family Tree (docs/user_interface.md#tab-family-tree,
// docs/decisions/adr_0047.md), with simulated input.

#include "family_tree_tests.hpp"

#include "disk_folder.hpp"
#include "window_test_support.hpp"

#include <check.hpp>
#include <person.hpp>
#include <qtestkeyboard.h>
#include <qtestmouse.h>
#include <widgets/family_tree_card.hpp>
#include <widgets/family_tree_view.hpp>

#include <QApplication>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QLineEdit>
#include <QObject>
#include <QPoint>
#include <QPointF>
#include <QRect>
#include <QScrollBar>
#include <QSpinBox>
#include <QString>
#include <QThreadPool>
#include <QWheelEvent>
#include <QWidget>
#include <Qt>
#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

using Ids = std::vector<PersonId>;

// The Persons of the scenarios of docs/features/ftr_0004.md: A = 1 and B = 2 are the Parents of
// C = 3 and D = 4, E = 5 and F = 6 the Parents of A, and C and G = 7 the Parents of H = 8; I = 9 is
// in no Relation.
void
AddFamily(DiskFolder& aFolder) {
	for (PersonId person = 1; person <= 9; ++person) {
		aFolder.AddPerson(person, std::to_string(person) + "_Person");
	}
	aFolder.SetRelations({
		"1,3,StrictlyLower,,,",
		"2,3,StrictlyLower,,,",
		"1,4,StrictlyLower,,,",
		"2,4,StrictlyLower,,,",
		"5,1,StrictlyLower,,,",
		"6,1,StrictlyLower,,,",
		"3,8,StrictlyLower,,,",
		"7,8,StrictlyLower,,,",
	});
}

// Until the layouts asked for are done and shown.
void
WaitForFamilyTree() {
	QThreadPool::globalInstance()->waitForDone();
	HandleEvents();
}

FamilyTreeView&
View(Browser& aBrowser) {
	return dynamic_cast<FamilyTreeView&>(*aBrowser.Window().findChild<QGraphicsView*>());
}

QSpinBox&
DistanceField(Browser& aBrowser) {
	return *qobject_cast<QSpinBox*>(aBrowser.Field("Distance:"));
}

// The cards of the Family Tree, Generation by Generation from the top, each from left to right.
std::vector<FamilyTreeCard*>
TreeCards(Browser& aBrowser) {
	std::vector<FamilyTreeCard*> cards;
	for (QGraphicsItem* item : View(aBrowser).scene()->items()) {
		auto* card = dynamic_cast<FamilyTreeCard*>(item);
		if (card != nullptr) {
			cards.push_back(card);
		}
	}
	std::sort(
		cards.begin(),
		cards.end(),
		[](const FamilyTreeCard* aOne, const FamilyTreeCard* aOther) {
			const QPointF one = aOne->pos();
			const QPointF other = aOther->pos();
			return one.y() < other.y() || (one.y() == other.y() && one.x() < other.x());
		});
	return cards;
}

Ids
TreePersons(Browser& aBrowser) {
	Ids persons;
	for (const FamilyTreeCard* card : TreeCards(aBrowser)) {
		persons.push_back(card->ShownPerson());
	}
	std::sort(persons.begin(), persons.end());
	return persons;
}

FamilyTreeCard*
TreeCardOf(Browser& aBrowser, PersonId aPerson) {
	for (FamilyTreeCard* card : TreeCards(aBrowser)) {
		if (card->ShownPerson() == aPerson) {
			return card;
		}
	}
	return nullptr;
}

// Where the card is in the viewport.
QPoint
PlaceOf(Browser& aBrowser, const FamilyTreeCard& aCard) {
	return View(aBrowser).mapFromScene(aCard.sceneBoundingRect().center());
}

// Opens the Data Folder, selects the Person through the search, and shows the tab Family Tree.
void
ShowFamilyTree(Browser& aBrowser, const DiskFolder& aFolder, PersonId aPerson) {
	aBrowser.Open(aFolder);
	aBrowser.Press("Search");
	aBrowser.Click(aPerson);
	aBrowser.ShowTab("Family Tree");
	WaitForFamilyTree();
}

void
SetDistance(Browser& aBrowser, int aDistance) {
	DistanceField(aBrowser).setValue(aDistance);
	WaitForFamilyTree();
}

double
Zoom(Browser& aBrowser) {
	return View(aBrowser).transform().m11();
}

void
Wheel(Browser& aBrowser, int aSteps) {
	QWidget* viewport = View(aBrowser).viewport();
	const QPointF middle = QRect(QPoint(0, 0), viewport->size()).center();
	constexpr int step = 120;
	for (int i = 0; i < std::abs(aSteps); ++i) {
		QWheelEvent event(
			middle,
			viewport->mapToGlobal(middle),
			QPoint(),
			QPoint(0, aSteps > 0 ? step : -step),
			Qt::NoButton,
			Qt::NoModifier,
			Qt::NoScrollPhase,
			false);
		QApplication::sendEvent(viewport, &event);
	}
	HandleEvents();
}

// A Family Tree wider than the viewport: Person 1 with many Children.
void
AddWideFamily(DiskFolder& aFolder) {
	std::vector<std::string> rows;
	constexpr PersonId children = 30;
	aFolder.AddPerson(1, "1_Parent");
	for (PersonId child = 2; child <= children + 1; ++child) {
		aFolder.AddPerson(child, std::to_string(child) + "_Child");
		rows.push_back("1," + std::to_string(child) + ",StrictlyLower,,,");
	}
	aFolder.SetRelations(rows);
}

// docs/features/ftr_0004.md#the-closest-family, docs/requirements/req_0029.md
bool
ShowsTheFamilyTreeOfTheSelectedPerson() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 1);
	SetDistance(browser, 0);
	CHECK(TreePersons(browser), (Ids{1, 2, 3, 4, 5, 6}));
	for (const FamilyTreeCard* card : TreeCards(browser)) {
		CHECK(card->IsHighlighted(), card->ShownPerson() == 1);
	}
	const std::vector<FamilyTreeCard*> cards = TreeCards(browser);
	CHECK(cards.front()->pos().y() < TreeCardOf(browser, 1)->pos().y(), true);
	return true;
}

// docs/features/ftr_0004.md#changing-the-distance, docs/user_interface.md#tab-family-tree
bool
TheDistanceStartsAt1() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 1);
	CHECK(DistanceField(browser).value(), 1);
	CHECK(TreePersons(browser), (Ids{1, 2, 3, 4, 5, 6, 7, 8}));
	return true;
}

// docs/features/ftr_0004.md#a-person-without-a-family
bool
APersonWithoutFamilyIsShownAlone() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 9);
	CHECK(TreePersons(browser), (Ids{9}));
	return true;
}

// docs/features/ftr_0004.md#the-distance-stays-with-the-next-person
bool
TheDistanceStaysWithTheNextPerson() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 8);
	SetDistance(browser, 0);
	browser.ShowTab("Search");
	browser.Click(5);
	browser.ShowTab("Family Tree");
	WaitForFamilyTree();
	CHECK(DistanceField(browser).value(), 0);
	CHECK(TreePersons(browser), (Ids{1, 5, 6}));
	return true;
}

// docs/features/ftr_0004.md#the-distance-starts-at-1
bool
AnotherDataFolderSetsTheDistanceBackTo1() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 1);
	SetDistance(browser, 3);
	browser.Open(folder);
	WaitForFamilyTree();
	CHECK(DistanceField(browser).value(), 1);
	CHECK(TreeCards(browser).empty(), true);
	return true;
}

// docs/user_interface.md#tab-family-tree: typed digits take effect with Enter.
bool
TypedDigitsTakeEffectWithEnter() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 1);
	QSpinBox& field = DistanceField(browser);
	field.setFocus();
	field.selectAll();
	QTest::keyClicks(&field, QStringLiteral("0"));
	WaitForFamilyTree();
	CHECK(TreePersons(browser).size(), 8U);
	QTest::keyClick(&field, Qt::Key_Return);
	WaitForFamilyTree();
	CHECK(TreePersons(browser), (Ids{1, 2, 3, 4, 5, 6}));
	return true;
}

// docs/features/ftr_0004.md#a-distance-beyond-the-family
bool
ADistanceBeyondTheFamilyShowsEverything() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 1);
	SetDistance(browser, 7);
	CHECK(DistanceField(browser).value(), 7);
	CHECK(TreePersons(browser), (Ids{1, 2, 3, 4, 5, 6, 7, 8}));
	return true;
}

// docs/features/ftr_0004.md#selecting-a-person-in-the-family-tree
bool
AClickOnACardSelectsItsPerson() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 1);
	QTest::mouseClick(
		View(browser).viewport(),
		Qt::LeftButton,
		Qt::NoModifier,
		PlaceOf(browser, *TreeCardOf(browser, 3)));
	WaitForFamilyTree();
	CHECK(TreeCardOf(browser, 3)->IsHighlighted(), true);
	CHECK(TreeCardOf(browser, 1)->IsHighlighted(), false);
	return true;
}

// docs/features/ftr_0004.md#selecting-a-person-in-the-family-tree: in the middle of the viewport.
bool
TheSelectedPersonIsInTheMiddle() {
	DiskFolder folder;
	AddWideFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 25);
	const QPoint middle = View(browser).viewport()->rect().center();
	const QPoint place = PlaceOf(browser, *TreeCardOf(browser, 25));
	constexpr int near = 2;
	CHECK(std::abs(place.x() - middle.x()) <= near, true);
	return true;
}

// docs/features/ftr_0004.md#moving-the-family-tree
bool
ADragThatStartsOnACardMovesWithoutSelecting() {
	DiskFolder folder;
	AddWideFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 1);
	QWidget* viewport = View(browser).viewport();
	// A card of a Child that is not selected, near the middle, where it is in view.
	const QPoint middle = viewport->rect().center();
	const FamilyTreeCard* card = TreeCardOf(browser, 2);
	for (const FamilyTreeCard* other : TreeCards(browser)) {
		const int distanceOfOther = std::abs(PlaceOf(browser, *other).x() - middle.x());
		if (other->ShownPerson() != 1
			&& distanceOfOther < std::abs(PlaceOf(browser, *card).x() - middle.x())) {
			card = other;
		}
	}
	const QPoint start = PlaceOf(browser, *card);
	const int before = View(browser).horizontalScrollBar()->value();
	constexpr int distance = 150;
	QTest::mousePress(viewport, Qt::LeftButton, Qt::NoModifier, start);
	for (int moved = 10; moved <= distance; moved += 10) {
		QTest::mouseMove(viewport, start + QPoint(moved, 0));
	}
	QTest::mouseRelease(viewport, Qt::LeftButton, Qt::NoModifier, start + QPoint(distance, 0));
	WaitForFamilyTree();
	CHECK(View(browser).horizontalScrollBar()->value(), before - distance);
	CHECK(TreeCardOf(browser, 1)->IsHighlighted(), true);
	CHECK(card->IsHighlighted(), false);
	return true;
}

// docs/features/ftr_0004.md#zooming
bool
TheZoomStaysWithinItsLimitsAndWithTheNextPerson() {
	DiskFolder folder;
	AddWideFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 1);
	CHECK(Zoom(browser), 1.0);
	Wheel(browser, 3);
	CHECK(Zoom(browser), 1.0);
	Wheel(browser, -1);
	const double smaller = Zoom(browser);
	CHECK(smaller < 1.0, true);
	browser.ShowTab("Search");
	browser.Click(2);
	browser.ShowTab("Family Tree");
	WaitForFamilyTree();
	CHECK(Zoom(browser), smaller);
	Wheel(browser, -50);
	const QRectF all = View(browser).mapFromScene(View(browser).sceneRect()).boundingRect();
	const QRect viewport = View(browser).viewport()->rect();
	constexpr int near = 2;
	CHECK(all.width() <= viewport.width() + near, true);
	CHECK(all.width() >= viewport.width() - near || all.height() >= viewport.height() - near, true);
	const double smallest = Zoom(browser);
	QTest::keyClick(&View(browser), Qt::Key_Minus, Qt::ControlModifier);
	CHECK(Zoom(browser), smallest);
	QTest::keyClick(&View(browser), Qt::Key_Plus, Qt::ControlModifier);
	CHECK(Zoom(browser) > smallest, true);
	return true;
}

// docs/features/ftr_0004.md#zooming: another Data Folder starts at the size of the cards.
bool
AnotherDataFolderStartsAtTheSizeOfTheCards() {
	DiskFolder folder;
	AddWideFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 1);
	Wheel(browser, -2);
	browser.Open(folder);
	browser.Press("Search");
	browser.Click(1);
	WaitForFamilyTree();
	CHECK(Zoom(browser), 1.0);
	return true;
}

// docs/decisions/adr_0047.md: only the last request is shown.
bool
OnlyTheLastRequestIsShown() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 8);
	DistanceField(browser).setValue(0);
	DistanceField(browser).setValue(3);
	DistanceField(browser).setValue(0);
	WaitForFamilyTree();
	CHECK(TreePersons(browser), (Ids{3, 7, 8}));
	return true;
}

// docs/user_interface.md#tab-family-tree: while nobody is selected, the field can be changed.
bool
WhileNobodyIsSelectedNothingIsShown() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	browser.Open(folder);
	browser.ShowTab("Family Tree");
	SetDistance(browser, 2);
	CHECK(TreeCards(browser).empty(), true);
	browser.ShowTab("Search");
	browser.Press("Search");
	browser.Click(1);
	browser.ShowTab("Family Tree");
	WaitForFamilyTree();
	CHECK(TreePersons(browser).size(), 8U);
	return true;
}

// docs/requirements/req_0057.md, docs/user_interface.md#tab-family-tree
bool
TabGoesFromTheDistanceToTheCardsGenerationByGeneration() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 1);
	const QWidget& window = browser.Window();
	DistanceField(browser).setFocus();
	for (const FamilyTreeCard* card : TreeCards(browser)) {
		QTest::keyClick(window.focusWidget(), Qt::Key_Tab);
		CHECK(View(browser).scene()->focusItem() == card, true);
		CHECK(window.focusWidget() == &View(browser), true);
	}
	return true;
}

// docs/user_interface.md#tab-family-tree: Enter selects, and the focus goes on to the card of the
// selected Person.
bool
EnterSelectsAndTheFocusGoesOnToTheSelectedCard() {
	DiskFolder folder;
	AddFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 1);
	View(browser).setFocus();
	TreeCardOf(browser, 3)->setFocus(Qt::TabFocusReason);
	QTest::keyClick(&View(browser), Qt::Key_Return);
	WaitForFamilyTree();
	CHECK(TreeCardOf(browser, 3)->IsHighlighted(), true);
	CHECK(View(browser).scene()->focusItem() == TreeCardOf(browser, 3), true);
	CHECK(browser.Window().focusWidget() == &View(browser), true);
	return true;
}

// docs/user_interface.md#tab-family-tree: what gets the focus is scrolled into view.
bool
ACardThatGetsTheFocusIsScrolledIntoView() {
	DiskFolder folder;
	AddWideFamily(folder);
	Browser browser;
	ShowFamilyTree(browser, folder, 2);
	View(browser).setFocus();
	FamilyTreeCard* last = TreeCards(browser).back();
	last->setFocus(Qt::TabFocusReason);
	HandleEvents();
	const QRect viewport = View(browser).viewport()->rect();
	CHECK(
		viewport.contains(View(browser).mapFromScene(last->sceneBoundingRect()).boundingRect()),
		true);
	return true;
}

} // namespace

bool
FamilyTreeSuite() {
	bool result = true;
	result &= RUN(ShowsTheFamilyTreeOfTheSelectedPerson);
	result &= RUN(TheDistanceStartsAt1);
	result &= RUN(APersonWithoutFamilyIsShownAlone);
	result &= RUN(TheDistanceStaysWithTheNextPerson);
	result &= RUN(AnotherDataFolderSetsTheDistanceBackTo1);
	result &= RUN(TypedDigitsTakeEffectWithEnter);
	result &= RUN(ADistanceBeyondTheFamilyShowsEverything);
	result &= RUN(AClickOnACardSelectsItsPerson);
	result &= RUN(TheSelectedPersonIsInTheMiddle);
	result &= RUN(ADragThatStartsOnACardMovesWithoutSelecting);
	result &= RUN(TheZoomStaysWithinItsLimitsAndWithTheNextPerson);
	result &= RUN(AnotherDataFolderStartsAtTheSizeOfTheCards);
	result &= RUN(OnlyTheLastRequestIsShown);
	result &= RUN(WhileNobodyIsSelectedNothingIsShown);
	result &= RUN(TabGoesFromTheDistanceToTheCardsGenerationByGeneration);
	result &= RUN(EnterSelectsAndTheFocusGoesOnToTheSelectedCard);
	result &= RUN(ACardThatGetsTheFocusIsScrolledIntoView);
	return result;
}
