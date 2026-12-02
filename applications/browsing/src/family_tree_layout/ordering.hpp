#pragma once

// The order of the generation entries within each row (docs/decisions/adr_0045.md): the relaxed
// start, then swapping in rounds with the spacing between them.

#include "graph.hpp"

#include <functional>
#include <optional>

namespace family_tree_layout {

// Nothing if aIsCancelled said so; it is asked between the passes of the swapping.
std::optional<Order> MakeOrder(const Graph& aGraph, const std::function<bool()>& aIsCancelled);

} // namespace family_tree_layout
