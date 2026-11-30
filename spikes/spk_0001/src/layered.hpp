#pragma once

// An own version of the ordering of Graphviz dot (Gansner and others 1993): sweeps by the median of
// the neighbours, with swaps of neighbours in between, and one point per net between the rows.

#include "graph.hpp"

Order MakeLayeredOrder(const Graph& aGraph);
