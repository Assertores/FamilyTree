#include "relations_layout.hpp"

#include "person.hpp"

#include <QLineF>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

// The four sides of the selected card are arranged alike, so positions are kept as two distances
// from its center until the end: "along" the row or column of the other cards, and "out" from the
// selected card towards them.
//
// A line leaves the selected card straight, between the two columns, and fans out in the free space
// in front of the cards. Then it is straight for a piece, which has room for its text and its
// arrow, and ends at the card of the other Person. The lines of a side have the same order at
// every distance, so that none can cross.

namespace {

// Between two cards, or a card and what stands beside it.
constexpr double theCardSpace = 24;
// Between a line and its text.
constexpr double theTextSpace = 6;
// Between a line, or its text, and the next line to the same card. Wider, so that it is clear to
// which of the two lines a text belongs.
constexpr double theLaneSpace = 14;
constexpr double theArrowLength = 10;
// The least length of a line within the two parts in which it need not be straight.
constexpr double theFanLength = 32;
constexpr double theEndLength = 10;
// A wider fan is also longer, so that its lines stay apart.
constexpr double theFanSlope = 0.2;

enum class Side : std::uint8_t { Above, Below, Left, Right };

bool
PrivIsRow(Side aSide) {
	return aSide == Side::Above || aSide == Side::Below;
}

QPointF
PrivPoint(Side aSide, double aAlong, double aOut) {
	switch (aSide) {
	case Side::Above:
		return {aAlong, -aOut};
	case Side::Below:
		return {aAlong, aOut};
	case Side::Left:
		return {-aOut, aAlong};
	case Side::Right:
		return {aOut, aAlong};
	}
	return {}; // a value outside the enum
}

QRectF
PrivRectangle(Side aSide, double aAlong, double aOut, double aAlongSize, double aOutSize) {
	const QPointF one = PrivPoint(aSide, aAlong, aOut);
	const QPointF other = PrivPoint(aSide, aAlong + aAlongSize, aOut + aOutSize);
	return QRectF(one, other).normalized();
}

// The room of one line in front of the card it leads to.
struct Lane {
	std::size_t relation = 0;
	// How far its text reaches along from the line, in the two directions.
	double before = 0;
	double after = 0;
	// How long the line has to be straight beside its text.
	double length = 0;
	double along = 0;
};

// A card with the lines that lead to it.
struct Group {
	PersonId person = 0;
	double alongSize = 0;
	double outSize = 0;
	std::vector<Lane> lanes;
	double center = 0;

	[[nodiscard]] double First() const { return center - (alongSize / 2); }
	[[nodiscard]] double Last() const { return center + (alongSize / 2); }
};

// The row or column on one side of the selected card.
struct CardLine {
	Side side = Side::Above;
	std::vector<Group> groups;
	// How far everything in it reaches along.
	double first = 0;
	double last = 0;
};

Lane
PrivLane(Side aSide, std::size_t aRelation, const QSizeF& aText) {
	Lane lane;
	lane.relation = aRelation;
	if (PrivIsRow(aSide)) {
		// The text stands on the right of its line.
		lane.after = theTextSpace + aText.width();
		lane.length = std::max(aText.height(), theArrowLength) + (2 * theTextSpace);
	} else {
		// The text stands above its line.
		lane.before = theTextSpace + aText.height();
		lane.length = std::max(aText.width(), theArrowLength) + (2 * theTextSpace);
	}
	return lane;
}

void
PrivAdd(CardLine& aLine, PersonId aPerson, std::size_t aRelation, const RelationsSizes& aSizes) {
	const Lane lane = PrivLane(aLine.side, aRelation, aSizes.texts.at(aRelation));
	const auto found =
		std::find_if(aLine.groups.begin(), aLine.groups.end(), [aPerson](const Group& aGroup) {
			return aGroup.person == aPerson;
		});
	if (found != aLine.groups.end()) {
		found->lanes.push_back(lane);
		return;
	}
	const QSizeF size = aSizes.card(aPerson);
	Group group;
	group.person = aPerson;
	group.alongSize = PrivIsRow(aLine.side) ? size.width() : size.height();
	group.outSize = PrivIsRow(aLine.side) ? size.height() : size.width();
	group.lanes.push_back(lane);
	aLine.groups.push_back(group);
}

// Whether the column of the Person already has a card of them.
bool
PrivHolds(const CardLine& aLine, PersonId aPerson) {
	return std::any_of(aLine.groups.begin(), aLine.groups.end(), [aPerson](const Group& aGroup) {
		return aGroup.person == aPerson;
	});
}

// Places the lines of a card around its center, and returns how far they and the card reach.
double
PrivPlaceLanes(Group& aGroup) {
	double along = 0;
	for (std::size_t i = 1; i < aGroup.lanes.size(); ++i) {
		along += aGroup.lanes.at(i - 1).after + theLaneSpace + aGroup.lanes.at(i).before;
		aGroup.lanes.at(i).along = along;
	}
	for (Lane& lane : aGroup.lanes) {
		lane.along -= along / 2;
	}
	return along / 2;
}

// Places everything along, with the cards as a whole centered on the selected one.
void
PrivPlaceAlong(CardLine& aLine) {
	if (aLine.groups.empty()) {
		return;
	}
	double next = 0;
	for (Group& group : aLine.groups) {
		const double reach = PrivPlaceLanes(group);
		const double half = group.alongSize / 2;
		group.center = next + std::max(half, reach + group.lanes.front().before);
		next = group.center + std::max(half, reach + group.lanes.back().after) + theCardSpace;
	}
	const double shift = -(aLine.groups.front().First() + aLine.groups.back().Last()) / 2;
	for (Group& group : aLine.groups) {
		group.center += shift;
		for (Lane& lane : group.lanes) {
			lane.along += group.center;
		}
	}
	aLine.first = shift;
	aLine.last = next - theCardSpace + shift;
}

// The places, evenly along, at which aCount lines meet a card.
double
PrivEvenly(double aFirst, double aSize, std::size_t aIndex, std::size_t aCount) {
	return aFirst + (aSize * static_cast<double>(aIndex + 1) / static_cast<double>(aCount + 1));
}

// Whether each line of a card meets it where it arrives, without a turn.
bool
PrivMeetsStraight(const Group& aGroup) {
	return std::all_of(aGroup.lanes.begin(), aGroup.lanes.end(), [&aGroup](const Lane& aLane) {
		return aLane.along > aGroup.First() && aLane.along < aGroup.Last();
	});
}

QRectF
PrivText(Side aSide, const Lane& aLane, double aOut, const QSizeF& aSize) {
	if (aSize.isEmpty()) {
		return {};
	}
	if (PrivIsRow(aSide)) {
		const double out = aOut + ((aLane.length - aSize.height()) / 2);
		return PrivRectangle(aSide, aLane.along + theTextSpace, out, aSize.width(), aSize.height());
	}
	const double along = aLane.along - theTextSpace - aSize.height();
	const double out = aOut + aLane.length - theTextSpace - aSize.width();
	return PrivRectangle(aSide, along, out, aSize.height(), aSize.width());
}

// The distances out at which the lines of a side change.
struct Distances {
	double selectedCard = 0;
	double fan = 0;
	double straight = 0;
	double end = 0;
	double cards = 0;
};

class Composition {
public:
	Composition(PersonId aSelected, std::vector<Relation> aRelations, RelationsSizes aSizes)
		: mySelected(aSelected)
		, myRelations(std::move(aRelations))
		, mySizes(std::move(aSizes)) {
		const QSizeF size = mySizes.selectedCard;
		myLayout.selectedCard =
			QRectF(-size.width() / 2, -size.height() / 2, size.width(), size.height());
	}

	// Puts everything in aLine into the layout. Its lines stay straight until aFree, from where on
	// nothing else is beside the selected card.
	void Add(const CardLine& aLine, double aFree) {
		if (aLine.groups.empty()) {
			return;
		}
		std::size_t count = 0;
		for (const Group& group : aLine.groups) {
			count += group.lanes.size();
		}
		const bool isRow = PrivIsRow(aLine.side);
		const QSizeF selected = mySizes.selectedCard;
		const double width = isRow ? selected.width() : selected.height();
		const Distances distances = PrivDistances(aLine, aFree, width, count);
		std::size_t index = 0;
		for (const Group& group : aLine.groups) {
			PrivAddCard(aLine.side, group, distances.cards);
			const bool isStraight = PrivMeetsStraight(group);
			for (std::size_t i = 0; i < group.lanes.size(); ++i, ++index) {
				const Lane& lane = group.lanes.at(i);
				const double start = PrivEvenly(-width / 2, width, index, count);
				const double meets =
					isStraight ? lane.along
							   : PrivEvenly(group.First(), group.alongSize, i, group.lanes.size());
				PrivAddLine(aLine.side, lane, start, meets, distances);
			}
		}
	}

	RelationsLayout Finish() {
		QRectF bounds = myLayout.selectedCard;
		for (const RelationsLayout::Card& card : myLayout.cards) {
			bounds = bounds.united(card.rectangle);
		}
		for (const RelationsLayout::Line& line : myLayout.lines) {
			bounds = bounds.united(line.text);
			for (const QPointF& point : line.points) {
				bounds.setLeft(std::min(bounds.left(), point.x()));
				bounds.setRight(std::max(bounds.right(), point.x()));
				bounds.setTop(std::min(bounds.top(), point.y()));
				bounds.setBottom(std::max(bounds.bottom(), point.y()));
			}
		}
		myLayout.bounds = bounds;
		return myLayout;
	}

private:
	[[nodiscard]] Distances
	PrivDistances(const CardLine& aLine, double aFree, double aWidth, std::size_t aCount) const {
		double widest = 0;
		double longest = 0;
		std::size_t index = 0;
		for (const Group& group : aLine.groups) {
			for (const Lane& lane : group.lanes) {
				const double start = PrivEvenly(-aWidth / 2, aWidth, index, aCount);
				widest = std::max(widest, std::abs(lane.along - start));
				longest = std::max(longest, lane.length);
				++index;
			}
		}
		const QSizeF selected = mySizes.selectedCard;
		Distances distances;
		distances.selectedCard = (PrivIsRow(aLine.side) ? selected.height() : selected.width()) / 2;
		distances.fan = std::max(aFree, distances.selectedCard);
		distances.straight = distances.fan + std::max(theFanLength, widest * theFanSlope);
		distances.end = distances.straight + longest;
		distances.cards = distances.end + theEndLength;
		return distances;
	}

	void PrivAddCard(Side aSide, const Group& aGroup, double aOut) {
		RelationsLayout::Card card;
		card.person = aGroup.person;
		card.place = PrivPlace(aSide);
		card.rectangle =
			PrivRectangle(aSide, aGroup.First(), aOut, aGroup.alongSize, aGroup.outSize);
		myLayout.cards.push_back(card);
	}

	static Place PrivPlace(Side aSide) {
		switch (aSide) {
		case Side::Above:
			return Place::Above;
		case Side::Below:
			return Place::Below;
		case Side::Left:
		case Side::Right:
			return Place::Beside;
		}
		return Place::Beside; // a value outside the enum
	}

	void PrivAddLine(
		Side aSide,
		const Lane& aLane,
		double aStart,
		double aMeets,
		const Distances& aDistances) {
		RelationsLayout::Line line;
		line.relation = aLane.relation;
		line.points = {
			PrivPoint(aSide, aStart, aDistances.selectedCard),
			PrivPoint(aSide, aStart, aDistances.fan),
			PrivPoint(aSide, aLane.along, aDistances.straight),
			PrivPoint(aSide, aLane.along, aDistances.end),
			PrivPoint(aSide, aMeets, aDistances.cards),
		};
		// Where its own straight piece starts, at the end of the one that all lines share.
		const double out = aDistances.end - aLane.length;
		const double middle = out + (aLane.length / 2);
		line.arrow = QLineF(
			PrivPoint(aSide, aLane.along, middle - (theArrowLength / 2)),
			PrivPoint(aSide, aLane.along, middle + (theArrowLength / 2)));
		// Away from the selected Person only if they are the first.
		if (myRelations.at(aLane.relation).first != mySelected) {
			line.arrow = QLineF(line.arrow.p2(), line.arrow.p1());
		}
		line.text = PrivText(aSide, aLane, out, mySizes.texts.at(aLane.relation));
		myLayout.lines.push_back(line);
	}

	PersonId mySelected;
	std::vector<Relation> myRelations;
	RelationsSizes mySizes;
	RelationsLayout myLayout;
};

} // namespace

Place
PlaceSeenFrom(PersonId aPerson, const Relation& aRelation) {
	const bool isFirst = aRelation.first == aPerson;
	switch (aRelation.type) {
	case RelationType::Unrestricted:
		return Place::Beside;
	case RelationType::StrictlyLower:
		return isFirst ? Place::Below : Place::Above;
	case RelationType::StrictlyHigher:
		return isFirst ? Place::Above : Place::Below;
	}
	return Place::Beside; // a value outside the enum
}

PersonId
OtherPerson(PersonId aPerson, const Relation& aRelation) {
	return aRelation.first == aPerson ? aRelation.second : aRelation.first;
}

RelationsLayout
LayOutRelations(
	PersonId aSelected,
	const std::vector<Relation>& aRelations,
	const RelationsSizes& aSizes) {
	CardLine above{Side::Above, {}, 0, 0};
	CardLine below{Side::Below, {}, 0, 0};
	CardLine left{Side::Left, {}, 0, 0};
	CardLine right{Side::Right, {}, 0, 0};
	for (std::size_t i = 0; i < aRelations.size(); ++i) {
		const PersonId other = OtherPerson(aSelected, aRelations.at(i));
		switch (PlaceSeenFrom(aSelected, aRelations.at(i))) {
		case Place::Above:
			PrivAdd(above, other, i, aSizes);
			break;
		case Place::Below:
			PrivAdd(below, other, i, aSizes);
			break;
		case Place::Beside: {
			// By turns, but further Relations to the same Person lead to the card they have.
			const bool isRightsTurn = left.groups.size() == right.groups.size();
			const bool isRight =
				PrivHolds(right, other) || (isRightsTurn && !PrivHolds(left, other));
			PrivAdd(isRight ? right : left, other, i, aSizes);
			break;
		}
		}
	}
	for (CardLine* line : {&above, &below, &left, &right}) {
		PrivPlaceAlong(*line);
	}
	Composition composition(aSelected, aRelations, aSizes);
	composition.Add(above, theCardSpace - std::min(left.first, right.first));
	composition.Add(below, theCardSpace + std::max(left.last, right.last));
	composition.Add(left, 0);
	composition.Add(right, 0);
	return composition.Finish();
}
