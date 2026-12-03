#pragma once

// The horizontal position of every node, once the order of the rows is fixed.

#include "graph.hpp"

#include <vector>

constexpr double theGap = 26;
constexpr double thePort = 7; // of the first line of a box, from its center

// The centers of the nodes, such that the total length of the family lines is the smallest one that
// the order and the smallest distances between the nodes allow.
std::vector<double> Space(const Graph& aGraph, const Order& aOrder);
