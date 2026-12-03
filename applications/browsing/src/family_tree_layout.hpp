#pragma once

// Where the boxes and the lines of a Family Tree go, without widgets (docs/decisions/adr_0047.md),
// drawn as docs/decisions/adr_0044.md, ordered as docs/decisions/adr_0045.md and spaced as
// docs/decisions/adr_0046.md describe it. Reads nothing but its input, so that it can run in
// another thread.

#include "person.hpp"

#include <QLineF>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

// A Person of the Family Tree, and the size of their box.
struct FamilyTreeBox {
	PersonId person = 0;
	// Relative to any one Person, as only the differences count.
	int generation = 0;
	QSizeF size;
};

struct FamilyTreeInput {
	std::vector<Family> families;
	// Every member of the Families, and any other Person to be shown, each once.
	std::vector<FamilyTreeBox> persons;
};

struct FamilyTreeLayout {
	struct Box {
		PersonId person = 0;
		QRectF rectangle;
	};

	struct Line {
		// The index of its Family in the input.
		std::size_t family = 0;
		// Horizontal or vertical.
		QLineF line;
	};

	// Where a vertical line joins a family line.
	struct Dot {
		std::size_t family = 0;
		QPointF center;
	};

	std::vector<Box> boxes;
	std::vector<Line> lines;
	std::vector<Dot> dots;
	// Everything lies between the origin and this size.
	QSizeF size;
};

// Nothing if aIsCancelled said so before the layout was done; it is asked now and then.
std::optional<FamilyTreeLayout> LayOutFamilyTree(
	const FamilyTreeInput& aTree,
	const std::function<bool()>& aIsCancelled);
