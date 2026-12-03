#pragma once

// The ways to order the rows that the spike compares.

#include "graph.hpp"

#include <string>
#include <vector>

enum class Ordering {
	ById,				// the arbitrary start
	Simple,				// every Family below its Parents
	Averaging,			// layered, by the average position of the neighbours
	SwapNeighbours,		// from the arbitrary start, neighbours only
	SwapBlocks,			// also groups of neighbours in one row
	SwapBranches,		// also groups over several rows
	SimpleSwap,			// from Simple, as SwapBranches
	AveragingNeighbours, // from Averaging, as SwapNeighbours
	AveragingSwap,		// from Averaging, as SwapBranches
	SimpleSwapAgain,	// as SimpleSwap, again from the spacing of the result until nothing changes
	SimpleSwapPartners, // as SimpleSwapAgain, the distance of Partners counts as length, too
	AveragingSwapPartners, // the same from Averaging
	ByIdSwapPartners, // the same from the arbitrary start
	Dot,			  // by Graphviz dot
	DotSwapPartners,  // the same from Dot
	DotSwapWeighted,  // the same, with the weights below
	Layered,		  // by the own version of dot
	LayeredSwapPartners, // SimpleSwapPartners from Layered
	LayeredSwapWeighted, // the same, with the weights below
	Relaxed,			 // every Family pulls its members together, in all rows at once
	RelaxedSwapPartners, // SimpleSwapPartners from Relaxed
	RelaxedSwapWeighted, // the same, with the weights below
	Annealing,			 // simulated annealing from Layered, with the weights below; a benchmark
};

const std::vector<std::pair<Ordering, std::string>>& Orderings();

// What a column of distance between Partners, and a crossing, cost in columns of family line.
struct Weights {
	double partners = 1;
	double crossings = 0;
};
Weights& TheWeights();

struct OrderingStatistics {
	int swaps = 0;
	int passes = 0;
};

Order MakeOrder(const Graph& aGraph, Ordering aOrdering, OrderingStatistics* aOutStatistics = nullptr);

// The order of a larger graph, for a graph that shows a part of it.
// The best of aStarts runs of simulated annealing with aMoves moves each, then swap-weighted.
struct AnnealingEffort {
	long long moves = 300000;
	int runs = 3;
};
AnnealingEffort& TheAnnealingEffort();

// What the weights minimize, after the spacing; crossings as two nets on their own.
double WeightedSum(const Graph& aGraph, const Order& aOrder);

// The order of the previous picture, with new nodes near the Families that they share with nodes of
// the previous picture; aX are the positions there.
Order StartFromPrevious(
	const Graph& aPrevious,
	const std::vector<double>& aX,
	const Graph& aGraph);
// The same, then swap-weighted.
Order SwapFromPrevious(
	const Graph& aPrevious,
	const std::vector<double>& aX,
	const Graph& aGraph,
	OrderingStatistics* aOutStatistics = nullptr);

// Swapping with the weights from any order.
Order SwapFrom(const Graph& aGraph, const Order& aStart);

Order PartOf(const Graph& aWhole, const Order& aOrder, const Graph& aPart);
