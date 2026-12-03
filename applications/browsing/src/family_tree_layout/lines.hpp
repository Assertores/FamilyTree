#pragma once

// The lines of the Family Tree once its entries have their positions (docs/decisions/adr_0044.md):
// where they leave the boxes, the order of the family lines in each section, and the geometry.

#include "family_tree_layout.hpp"
#include "graph.hpp"

#include <vector>

namespace family_tree_layout {

// aCenters are the horizontal centers of the entries.
FamilyTreeLayout
Draw(const FamilyTreeInput& aTree, const Graph& aGraph, const std::vector<double>& aCenters);

} // namespace family_tree_layout
