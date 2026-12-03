#pragma once

// The order that Graphviz dot computes, as a benchmark.

#include "ordering.hpp"

// Runs the program dot, with one point per net between the rows. Only its order is used.
Order MakeDotOrder(const Graph& aGraph);
