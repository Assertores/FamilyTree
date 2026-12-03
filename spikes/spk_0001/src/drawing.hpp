#pragma once

// The lines of the plumbing sections, what can be measured of them, and the picture.

#include "graph.hpp"

#include <QGraphicsScene>

#include <map>
#include <string>
#include <vector>

struct Line {
	int net;
	double x;
	bool fromAbove; // leaves an upper member downwards, else arrives at a lower member
	int node;
};

struct Route {
	std::vector<double> x;				// of the nodes
	std::vector<Line> lines;			// the vertical ones
	std::vector<int> trackOf;			// of the nets, from the top of their section
	std::vector<std::pair<double, double>> spanOf; // of the nets
	std::vector<int> trackCount;		// of the sections
	std::vector<std::pair<double, std::pair<int, int>>> crossings; // x, section and track
	bool shared = false; // one line for all nets of a node on a side
	int tracksFound = 0; // crossings in the sections whose best order of family lines is known
	int tracksBest = 0;
	int tracksSearched = 0;
	int separated = 0; // moves of lines that would have lain on each other
};

struct Measures {
	double length = 0; // of the family lines, in boxes
	int crossings = 0;
	int crossingsOfBestTracks = 0; // with the best order of the family lines, where it was searched
	int sectionsSearched = 0;
	int overlaps = 0; // vertical lines of two nets that lie on each other
	int separated = 0; // moves of lines that would have lain on each other
	int partnersApart = 0; // beyond what cannot be avoided
	int partners = 0;	   // pairs
	double width = 0;  // in pixels
	double height = 0; // in pixels
};

// Where the lines leave a box: down left and up right of the center; on places every 20 pixels from
// the center, the top ones 5 pixels right and the bottom ones 5 left; or on the same places on both.
enum class PortStyle { Halves, Interlaced, Centered };
PortStyle& Ports();

Route MakeRoute(const Graph& aGraph, const Order& aOrder, bool aShared = false);
Measures Measure(const Graph& aGraph, const Order& aOrder, const Route& aRoute);
// Every box holds its Person Id as data 0.
void Draw(const Graph& aGraph, const Route& aRoute, bool aShowCrossings, QGraphicsScene& aScene);
