#pragma once

// The Family Tree as rows of boxes and connections, and the nets between two rows.

#include "data.hpp"

#include <string>
#include <utility>
#include <vector>

// A place in a row: the box of a Person, or a connection, i.e. a line of a Family that passes the row.
struct Node {
	long long person = -1;
	int family = -1; // of a connection
	int row = 0;
	double width = 0;
	std::vector<int> netsBelow; // nets that the node is an upper member of
	std::vector<int> netsAbove; // nets that the node is a lower member of

	bool IsConnection() const { return person < 0; }
};

// What one Family draws in one plumbing section: a family line and its vertical lines.
struct Net {
	int family = 0;
	int section = 0; // between the rows section and section + 1
	std::vector<int> upper;
	std::vector<int> lower;
};

struct Graph {
	Tree tree;
	std::vector<Node> nodes;
	std::vector<Net> nets;
	std::vector<std::vector<int>> rows;			// nodes, by Person Id, then connections
	std::vector<std::vector<int>> sectionNets;	// the nets of a section
	std::vector<std::pair<int, int>> partners;	// nodes of Persons with a common Child
};

Graph BuildGraph(Tree aTree);

// The nodes of every row from left to right.
using Order = std::vector<std::vector<int>>;
