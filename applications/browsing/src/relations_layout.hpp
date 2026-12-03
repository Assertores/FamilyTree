#pragma once

// Where the cards and the lines of the Relations of a Person go, without widgets
// (docs/decisions/adr_0043.md, docs/user_interface.md#main-window-1).

#include "person.hpp"

#include <QLineF>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

// Where the other Person of a Relation is, seen from one of the two.
enum class Place : std::uint8_t { Above, Beside, Below };

// The Relation Type of aRelation as seen from aPerson, one of its two Persons.
Place PlaceSeenFrom(PersonId aPerson, const Relation& aRelation);

// The Person Id of the other Person of aRelation.
PersonId OtherPerson(PersonId aPerson, const Relation& aRelation);

// How much room everything takes.
struct RelationsSizes {
	QSizeF selectedCard;
	std::function<QSizeF(PersonId)> card;
	// One for each Relation; empty for a Relation without a text.
	std::vector<QSizeF> texts;
};

struct RelationsLayout {
	struct Card {
		PersonId person = 0;
		Place place = Place::Beside;
		QRectF rectangle;
	};

	struct Line {
		// The index of its Relation.
		std::size_t relation = 0;
		// From the selected Person to the card of the other one.
		std::vector<QPointF> points;
		// A short piece of the line, from the first Person to the second.
		QLineF arrow;
		QRectF text;
	};

	// Its center is the origin, as everything is arranged around the selected Person.
	QRectF selectedCard;
	// One for each Person and place, however many Relations lead there.
	std::vector<Card> cards;
	// One for each Relation. No line crosses another, or runs through a card or a text.
	std::vector<Line> lines;
	// Holds everything.
	QRectF bounds;
};

// aRelations are the Relations of aSelected, in the order the Library returns them.
RelationsLayout LayOutRelations(
	PersonId aSelected,
	const std::vector<Relation>& aRelations,
	const RelationsSizes& aSizes);
