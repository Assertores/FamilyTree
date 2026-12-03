// Unit tests of the layout of the Relations (docs/decisions/adr_0043.md), as
// docs/user_interface.md#main-window-1 describes it.

#include "relations_layout_tests.hpp"

#include <check.hpp>
#include <person.hpp>
#include <relations_layout.hpp>

#include <QLineF>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <string>
#include <vector>

namespace {

using Relations = std::vector<Relation>;

constexpr double theTolerance = 0.001;

const QSizeF theSelectedSize(120, 50);
const QSizeF theCardSize(100, 40);
const QSizeF theTextSize(60, 14);

Relation
Unrestricted(PersonId aFirst, PersonId aSecond) {
	return {aFirst, aSecond, RelationType::Unrestricted, "", "", ""};
}

Relation
Lower(PersonId aFirst, PersonId aSecond) {
	return {aFirst, aSecond, RelationType::StrictlyLower, "", "", ""};
}

Relation
Higher(PersonId aFirst, PersonId aSecond) {
	return {aFirst, aSecond, RelationType::StrictlyHigher, "", "", ""};
}

RelationsSizes
Sizes(const Relations& aRelations) {
	return {
		theSelectedSize,
		[](PersonId) { return theCardSize; },
		std::vector<QSizeF>(aRelations.size(), theTextSize),
	};
}

// The layout around the Person 1.
RelationsLayout
LayOut(const Relations& aRelations) {
	return LayOutRelations(1, aRelations, Sizes(aRelations));
}

const RelationsLayout::Card*
CardOf(const RelationsLayout& aLayout, PersonId aPerson, Place aPlace) {
	for (const RelationsLayout::Card& card : aLayout.cards) {
		if (card.person == aPerson && card.place == aPlace) {
			return &card;
		}
	}
	return nullptr;
}

bool
IsNear(double aOne, double aOther) {
	return std::abs(aOne - aOther) < theTolerance;
}

// A card that only its edge touches is not entered.
QRectF
Inside(const QRectF& aRectangle) {
	constexpr double edge = 0.01;
	return aRectangle.adjusted(edge, edge, -edge, -edge);
}

std::vector<QLineF>
Pieces(const RelationsLayout::Line& aLine) {
	std::vector<QLineF> pieces;
	for (std::size_t i = 1; i < aLine.points.size(); ++i) {
		const QLineF piece(aLine.points.at(i - 1), aLine.points.at(i));
		if (piece.length() > theTolerance) {
			pieces.push_back(piece);
		}
	}
	return pieces;
}

bool
Meet(const QLineF& aOne, const QLineF& aOther) {
	QPointF point;
	return aOne.intersects(aOther, &point) == QLineF::BoundedIntersection;
}

bool
Meet(const QLineF& aPiece, const QRectF& aRectangle) {
	if (aRectangle.contains(aPiece.p1()) || aRectangle.contains(aPiece.p2())) {
		return true;
	}
	const QLineF edges[] = {
		{aRectangle.topLeft(), aRectangle.topRight()},
		{aRectangle.topRight(), aRectangle.bottomRight()},
		{aRectangle.bottomRight(), aRectangle.bottomLeft()},
		{aRectangle.bottomLeft(), aRectangle.topLeft()},
	};
	return std::any_of(std::begin(edges), std::end(edges), [&aPiece](const QLineF& aEdge) {
		return Meet(aPiece, aEdge);
	});
}

// Every card and text, which nothing may run through.
std::vector<QRectF>
Boxes(const RelationsLayout& aLayout) {
	std::vector<QRectF> boxes{aLayout.selectedCard};
	for (const RelationsLayout::Card& card : aLayout.cards) {
		boxes.push_back(card.rectangle);
	}
	for (const RelationsLayout::Line& line : aLayout.lines) {
		if (!line.text.isEmpty()) {
			boxes.push_back(line.text);
		}
	}
	return boxes;
}

// What is wrong with the geometry of the layout; empty if nothing is.
std::string
Overlaps(const RelationsLayout& aLayout) {
	const std::vector<QRectF> boxes = Boxes(aLayout);
	for (std::size_t i = 0; i < boxes.size(); ++i) {
		for (std::size_t j = i + 1; j < boxes.size(); ++j) {
			if (Inside(boxes.at(i)).intersects(Inside(boxes.at(j)))) {
				return "two boxes overlap";
			}
		}
		if (!aLayout.bounds.contains(Inside(boxes.at(i)))) {
			return "a box is out of bounds";
		}
	}
	for (const RelationsLayout::Line& line : aLayout.lines) {
		for (const QLineF& piece : Pieces(line)) {
			if (std::any_of(boxes.begin(), boxes.end(), [&piece](const QRectF& aBox) {
					return Meet(piece, Inside(aBox));
				})) {
				return "a line runs through a box";
			}
			for (const RelationsLayout::Line& other : aLayout.lines) {
				const std::vector<QLineF> otherPieces = Pieces(other);
				if (&other != &line
					&& std::any_of(
						otherPieces.begin(),
						otherPieces.end(),
						[&piece](const QLineF& aOther) { return Meet(piece, aOther); })) {
					return "two lines cross";
				}
			}
		}
	}
	return "";
}

// Whether every line goes from the edge of the selected card to the one of its other Person.
bool
AllConnected(const Relations& aRelations, const RelationsLayout& aLayout) {
	constexpr double edge = 0.01;
	return std::all_of(
		aLayout.lines.begin(),
		aLayout.lines.end(),
		[&](const RelationsLayout::Line& aLine) {
			const Relation& relation = aRelations.at(aLine.relation);
			const auto* card =
				CardOf(aLayout, OtherPerson(1, relation), PlaceSeenFrom(1, relation));
			return card != nullptr
				   && aLayout.selectedCard.adjusted(-edge, -edge, edge, edge)
						  .contains(aLine.points.front())
				   && card->rectangle.adjusted(-edge, -edge, edge, edge)
						  .contains(aLine.points.back());
		});
}

// docs/features/ftr_0012.md#a-person-without-relations
bool
APersonWithoutRelationsIsAlone() {
	const RelationsLayout layout = LayOut({});
	CHECK(layout.cards.empty(), true);
	CHECK(layout.lines.empty(), true);
	CHECK(layout.selectedCard.size() == theSelectedSize, true);
	CHECK(layout.selectedCard.center() == QPointF(0, 0), true);
	CHECK(layout.bounds == layout.selectedCard, true);
	return true;
}

// docs/requirements/req_0060.md, docs/features/ftr_0012.md#whichever-way-a-relation-is-written
bool
ThePlaceDoesNotDependOnTheWayARelationIsWritten() {
	CHECK(PlaceSeenFrom(1, Higher(1, 2)) == Place::Above, true);
	CHECK(PlaceSeenFrom(1, Lower(2, 1)) == Place::Above, true);
	CHECK(PlaceSeenFrom(1, Lower(1, 2)) == Place::Below, true);
	CHECK(PlaceSeenFrom(1, Higher(2, 1)) == Place::Below, true);
	CHECK(PlaceSeenFrom(1, Unrestricted(1, 2)) == Place::Beside, true);
	CHECK(PlaceSeenFrom(1, Unrestricted(2, 1)) == Place::Beside, true);
	CHECK(OtherPerson(1, Lower(1, 2)), 2);
	CHECK(OtherPerson(1, Lower(2, 1)), 2);
	return true;
}

// docs/features/ftr_0012.md#parents-above-and-children-below
bool
ParentsAreAboveAndChildrenBelow() {
	const RelationsLayout layout = LayOut({Lower(2, 1), Lower(1, 3)});
	const auto* parent = CardOf(layout, 2, Place::Above);
	const auto* child = CardOf(layout, 3, Place::Below);
	CHECK(parent != nullptr && child != nullptr, true);
	CHECK(parent->rectangle.bottom() < layout.selectedCard.top(), true);
	CHECK(child->rectangle.top() > layout.selectedCard.bottom(), true);
	CHECK(parent->rectangle.size() == theCardSize, true);
	return true;
}

// docs/user_interface.md#main-window-1: both rows are centered on the selected Person.
bool
TheCardsOfARowAreCenteredInTheOrderOfTheRelations() {
	const RelationsLayout layout = LayOut({Lower(2, 1), Lower(3, 1), Lower(4, 1), Lower(1, 5)});
	const QRectF first = CardOf(layout, 2, Place::Above)->rectangle;
	const QRectF second = CardOf(layout, 3, Place::Above)->rectangle;
	const QRectF third = CardOf(layout, 4, Place::Above)->rectangle;
	CHECK(first.right() < second.left() && second.right() < third.left(), true);
	CHECK(IsNear(first.bottom(), second.bottom()) && IsNear(first.bottom(), third.bottom()), true);
	CHECK(IsNear(first.left(), -third.right()), true);
	CHECK(IsNear(CardOf(layout, 5, Place::Below)->rectangle.center().x(), 0), true);
	return true;
}

// docs/user_interface.md#main-window-1: by turns in the right and in the left column.
bool
TheColumnsAreFilledByTurns() {
	const RelationsLayout layout =
		LayOut({Unrestricted(1, 2), Unrestricted(3, 1), Unrestricted(1, 4), Unrestricted(5, 1)});
	const auto rectangle = [&layout](PersonId aPerson) {
		return CardOf(layout, aPerson, Place::Beside)->rectangle;
	};
	CHECK(rectangle(2).left() > layout.selectedCard.right(), true);
	CHECK(rectangle(3).right() < layout.selectedCard.left(), true);
	CHECK(rectangle(4).left() > layout.selectedCard.right(), true);
	CHECK(rectangle(5).right() < layout.selectedCard.left(), true);
	CHECK(rectangle(2).bottom() < rectangle(4).top(), true);
	CHECK(IsNear(rectangle(2).top(), -rectangle(4).bottom()), true);
	return true;
}

// docs/features/ftr_0012.md#several-relations-to-the-same-person
bool
SeveralRelationsToTheSamePersonShareACard() {
	const Relations relations{Unrestricted(1, 2), Unrestricted(1, 2), Unrestricted(1, 3)};
	const RelationsLayout layout = LayOut(relations);
	CHECK(layout.cards.size(), 2U);
	CHECK(layout.lines.size(), 3U);
	CHECK(AllConnected(relations, layout), true);
	// The second line takes no turn.
	CHECK(CardOf(layout, 3, Place::Beside)->rectangle.right() < layout.selectedCard.left(), true);
	return true;
}

// docs/features/ftr_0012.md#relations-of-different-kinds-to-the-same-person
bool
RelationsOfDifferentKindsToTheSamePersonHaveACardEach() {
	const RelationsLayout layout = LayOut({Lower(2, 1), Unrestricted(2, 1)});
	CHECK(layout.cards.size(), 2U);
	CHECK(CardOf(layout, 2, Place::Above) != nullptr, true);
	CHECK(CardOf(layout, 2, Place::Beside) != nullptr, true);
	return true;
}

// Whether the arrow of the only line, from the selected Person 1 to the Person 2 or back, points
// away from the selected Person.
bool
PointsAway(const Relation& aRelation) {
	const RelationsLayout layout = LayOut({aRelation});
	const QLineF arrow = layout.lines.at(0).arrow;
	return std::hypot(arrow.x2(), arrow.y2()) > std::hypot(arrow.x1(), arrow.y1());
}

// docs/features/ftr_0012.md#a-marriage, docs/features/ftr_0012.md#a-relation-from-the-other-person
bool
TheArrowPointsFromTheFirstPersonToTheSecond() {
	CHECK(PointsAway(Unrestricted(1, 2)), true);
	CHECK(PointsAway(Unrestricted(2, 1)), false);
	CHECK(PointsAway(Lower(1, 2)), true);
	CHECK(PointsAway(Lower(2, 1)), false);
	CHECK(PointsAway(Higher(1, 2)), true);
	CHECK(PointsAway(Higher(2, 1)), false);
	return true;
}

// docs/user_interface.md#main-window-1: the text stands near the card of the other Person.
bool
TheTextStandsNearTheCardOfTheOtherPerson() {
	const RelationsLayout layout =
		LayOut({Lower(2, 1), Lower(1, 3), Unrestricted(1, 4), Unrestricted(1, 5)});
	const bool isEachNear = std::all_of(
		layout.lines.begin(),
		layout.lines.end(),
		[](const RelationsLayout::Line& aLine) {
			const QPointF text = aLine.text.center();
			return aLine.text.size() == theTextSize
				   && QLineF(text, aLine.points.back()).length()
						  < QLineF(text, aLine.points.front()).length();
		});
	CHECK(isEachNear, true);
	return true;
}

// A Relation of a Person to themselves is in no scenario, but must not be lost
// (docs/requirements/req_0060.md).
bool
ARelationToThemselvesIsShown() {
	const Relations relations{Unrestricted(1, 1)};
	const RelationsLayout layout = LayOut(relations);
	CHECK(CardOf(layout, 1, Place::Beside) != nullptr, true);
	CHECK(Overlaps(layout), "");
	return true;
}

// Made-up numbers, the same in every run and with every standard library.
class Numbers {
public:
	int Between(int aFirst, int aLast) {
		constexpr unsigned factor = 1103515245;
		constexpr unsigned addend = 12345;
		constexpr unsigned lowBits = 16;
		myState = (myState * factor) + addend;
		const unsigned range = static_cast<unsigned>(aLast - aFirst) + 1;
		return aFirst + static_cast<int>((myState >> lowBits) % range);
	}

private:
	unsigned myState = 1;
};

// Made-up Relations of the Person 1, with made-up sizes.
struct Case {
	Case(Numbers& aNumbers, int aMaximum) {
		const int count = aNumbers.Between(0, aMaximum);
		const int persons = aNumbers.Between(2, 25);
		for (int i = 0; i < count; ++i) {
			const PersonId other = aNumbers.Between(2, persons + 1);
			const bool isFirst = aNumbers.Between(0, 1) == 0;
			Relation relation = isFirst ? Unrestricted(1, other) : Unrestricted(other, 1);
			relation.type = static_cast<RelationType>(aNumbers.Between(0, 2));
			relations.push_back(relation);
			const bool hasText = aNumbers.Between(0, 3) > 0;
			sizes.texts.emplace_back(hasText ? aNumbers.Between(5, 300) : 0, 14);
		}
		std::vector<QSizeF> cards;
		for (PersonId person = 2; person <= persons + 1; ++person) {
			cards.emplace_back(aNumbers.Between(60, 300), aNumbers.Between(20, 60));
		}
		sizes.selectedCard = QSizeF(aNumbers.Between(60, 300), aNumbers.Between(20, 60));
		sizes.card = [cards](PersonId aPerson) {
			return cards.at(static_cast<std::size_t>(aPerson - 2));
		};
	}

	Relations relations;
	RelationsSizes sizes;
};

// docs/user_interface.md#main-window-1: no line crosses another or runs through a card. Few
// Relations, then many, of every kind, with cards and texts of every size, also none.
bool
NoLineCrossesAnotherOrRunsThroughACard() {
	Numbers numbers;
	for (int pass = 0; pass < 300; ++pass) {
		const Case example(numbers, pass / 10);
		const RelationsLayout layout = LayOutRelations(1, example.relations, example.sizes);
		CHECK(layout.lines.size(), example.relations.size());
		CHECK(AllConnected(example.relations, layout), true);
		CHECK(Overlaps(layout), "");
	}
	return true;
}

} // namespace

bool
RelationsLayoutSuite() {
	auto result = SUITE("RelationsLayout");
	result &= RUN(APersonWithoutRelationsIsAlone);
	result &= RUN(ThePlaceDoesNotDependOnTheWayARelationIsWritten);
	result &= RUN(ParentsAreAboveAndChildrenBelow);
	result &= RUN(TheCardsOfARowAreCenteredInTheOrderOfTheRelations);
	result &= RUN(TheColumnsAreFilledByTurns);
	result &= RUN(SeveralRelationsToTheSamePersonShareACard);
	result &= RUN(RelationsOfDifferentKindsToTheSamePersonHaveACardEach);
	result &= RUN(TheArrowPointsFromTheFirstPersonToTheSecond);
	result &= RUN(TheTextStandsNearTheCardOfTheOtherPerson);
	result &= RUN(ARelationToThemselvesIsShown);
	result &= RUN(NoLineCrossesAnotherOrRunsThroughACard);
	return result;
}
