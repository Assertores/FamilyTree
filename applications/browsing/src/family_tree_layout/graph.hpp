#pragma once

// The Family Tree as generation entries in rows, and family lines in the plumbing sections between
// them (docs/decisions/adr_0044.md).

#include "family_tree_layout.hpp"

#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace family_tree_layout {

// No entry, no Person, no Family.
constexpr std::size_t theNone = std::numeric_limits<std::size_t>::max();

// The box of a Person, or a family connector: the line of a Family that passes a Generation.
struct Entry {
	// The index of the Person in the input; theNone for a family connector.
	std::size_t person = theNone;
	// The index of the Family of a family connector.
	std::size_t family = theNone;
	std::size_t row = 0;
	double width = 0;
	double height = 0;
	// The family lines that the entry is an upper member of, i.e. that leave it downwards.
	std::vector<std::size_t> linesBelow;
	// The family lines that the entry is a lower member of.
	std::vector<std::size_t> linesAbove;

	[[nodiscard]] bool IsConnector() const { return person == theNone; }
};

// What one Family draws in one plumbing section.
struct FamilyLine {
	std::size_t family = 0;
	// Between the rows section and section + 1.
	std::size_t section = 0;
	std::vector<std::size_t> upper;
	std::vector<std::size_t> lower;
};

struct Graph {
	std::vector<Entry> entries;
	std::vector<FamilyLine> familyLines;
	// The entries of every row, from the top; the Persons in the order of the input, then the
	// family connectors.
	std::vector<std::vector<std::size_t>> rows;
	// The family lines of every section.
	std::vector<std::vector<std::size_t>> sectionLines;
	// Entries of Persons who are Parents of the same Family.
	std::vector<std::pair<std::size_t, std::size_t>> partners;
};

// The entries of every row, from left to right.
using Order = std::vector<std::vector<std::size_t>>;

// The width of a family connector.
constexpr double theConnectorWidth = 20;

// The rows are the Generations, from the highest one; a Generation without a Person in between
// keeps its row, which only family connectors pass.
Graph BuildGraph(const FamilyTreeInput& aTree);

} // namespace family_tree_layout
