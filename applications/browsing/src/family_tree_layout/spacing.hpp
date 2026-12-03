#pragma once

// The positions of the generation entries, once the order of every row is fixed
// (docs/decisions/adr_0046.md).

#include "graph.hpp"

#include <vector>

namespace family_tree_layout {

// Between two neighbouring entries of a row.
constexpr double theGap = 26;

// The centers of the entries, such that the total length of the family lines is the smallest one
// that the order and the smallest distances between neighbours allow; where several positions are
// as good, the middle of them.
std::vector<double> Space(const Graph& aGraph, const Order& aOrder);

} // namespace family_tree_layout
