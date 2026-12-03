#include "spacing.hpp"

#include "graph.hpp"

#include <algorithm>
#include <cstddef>
#include <deque>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

// Minimizes the sum of right - left over all family lines, where left <= x <= right for each of
// their members, and the neighbours of a row keep their distances. These are difference
// constraints, so the dual problem is a flow of the largest cost, with one unit from the left to
// the right end of every family line; the positions are the potentials of that flow.
namespace family_tree_layout {

namespace {

// Not reached yet.
constexpr double theUnreached = -std::numeric_limits<double>::infinity();
// Positions that differ less are the same.
constexpr double theSame = 1e-7;

struct Edge {
	std::size_t from = 0;
	std::size_t to = 0;
	// position[to] >= position[from] + distance
	double distance = 0;
	int flow = 0;
};

// The longest paths along the edges, and back along edges that carry flow, from every position
// that is reached; aOutBy receives the edge each position was last reached by.
class Relaxation {
public:
	Relaxation(
		const std::vector<Edge>& aEdges,
		std::vector<double>& aOutPositions,
		std::vector<std::size_t>* aOutBy)
		: myEdges(&aEdges)
		, myPositions(&aOutPositions)
		, myBy(aOutBy)
		, myTouching(aOutPositions.size())
		, myWaits(aOutPositions.size(), false) {
		for (std::size_t edge = 0; edge < aEdges.size(); ++edge) {
			myTouching.at(aEdges.at(edge).from).push_back(edge);
			myTouching.at(aEdges.at(edge).to).push_back(edge);
		}
	}

	void Run() {
		for (std::size_t vertex = 0; vertex < myPositions->size(); ++vertex) {
			if (myPositions->at(vertex) != theUnreached) {
				PrivWait(vertex);
			}
		}
		// Ends, as the constraints of a feasible order hold no cycle of positive length, so every
		// position grows only a limited number of times.
		while (!myQueue.empty()) {
			const std::size_t vertex = myQueue.front();
			myQueue.pop_front();
			myWaits.at(vertex) = false;
			for (const std::size_t index : myTouching.at(vertex)) {
				PrivFollow(vertex, index);
			}
		}
	}

private:
	void PrivWait(std::size_t aVertex) {
		if (!myWaits.at(aVertex)) {
			myWaits.at(aVertex) = true;
			myQueue.push_back(aVertex);
		}
	}

	// Moves the other end of an edge further, if it leads there further than before.
	void PrivFollow(std::size_t aVertex, std::size_t aIndex) {
		const Edge& edge = myEdges->at(aIndex);
		const bool isForward = edge.from == aVertex;
		if (!isForward && edge.flow == 0) {
			return;
		}
		const std::size_t next = isForward ? edge.to : edge.from;
		const double position =
			myPositions->at(aVertex) + (isForward ? edge.distance : -edge.distance);
		if (position <= myPositions->at(next) + theSame) {
			return;
		}
		myPositions->at(next) = position;
		if (myBy != nullptr) {
			myBy->at(next) = aIndex;
		}
		PrivWait(next);
	}

	const std::vector<Edge>* myEdges;
	std::vector<double>* myPositions;
	std::vector<std::size_t>* myBy;
	std::vector<std::vector<std::size_t>> myTouching;
	std::vector<bool> myWaits;
	std::deque<std::size_t> myQueue;
};

void
PrivRelax(
	const std::vector<Edge>& aEdges,
	std::vector<double>& aOutPositions,
	std::vector<std::size_t>* aOutBy = nullptr) {
	Relaxation(aEdges, aOutPositions, aOutBy).Run();
}

// The ends of every family line come after the entries.
struct Vertices {
	std::size_t entries = 0;

	[[nodiscard]] std::size_t Left(std::size_t aLine) const { return entries + (2 * aLine); }
	[[nodiscard]] std::size_t Right(std::size_t aLine) const { return entries + (2 * aLine) + 1; }
	[[nodiscard]] std::size_t LineOf(std::size_t aVertex) const { return (aVertex - entries) / 2; }
};

std::vector<Edge>
PrivEdges(const Graph& aGraph, const Order& aOrder, const Vertices& aVertices) {
	std::vector<Edge> edges;
	for (const std::vector<std::size_t>& row : aOrder) {
		for (std::size_t i = 1; i < row.size(); ++i) {
			const double widths =
				aGraph.entries.at(row.at(i - 1)).width + aGraph.entries.at(row.at(i)).width;
			edges.push_back({row.at(i - 1), row.at(i), (widths / 2) + theGap});
		}
	}
	for (std::size_t line = 0; line < aGraph.familyLines.size(); ++line) {
		const FamilyLine& familyLine = aGraph.familyLines.at(line);
		for (const std::vector<std::size_t>* members : {&familyLine.upper, &familyLine.lower}) {
			for (const std::size_t entry : *members) {
				edges.push_back({aVertices.Left(line), entry, 0});
				edges.push_back({entry, aVertices.Right(line), 0});
			}
		}
	}
	return edges;
}

// The family line whose right end is reached furthest, of those that still miss their unit.
std::optional<std::size_t>
PrivFurthest(
	const std::vector<double>& aPositions,
	const std::vector<bool>& aMissing,
	const Vertices& aVertices) {
	std::optional<std::size_t> best;
	for (std::size_t line = 0; line < aMissing.size(); ++line) {
		const double position = aPositions.at(aVertices.Right(line));
		const bool isFurther = !best || position > aPositions.at(aVertices.Right(*best));
		if (aMissing.at(line) && position != theUnreached && isFurther) {
			best = line;
		}
	}
	return best;
}

// Successive best paths, each from the left ends that still send to a right end that still
// receives.
void
PrivSendFlow(std::vector<Edge>& aEdges, std::size_t aVertexCount, const Vertices& aVertices) {
	const std::size_t lineCount = (aVertexCount - aVertices.entries) / 2;
	std::vector<bool> isOpen(lineCount, true);
	std::vector<bool> isMissing(lineCount, true);
	for (std::size_t unit = 0; unit < lineCount; ++unit) {
		std::vector<double> positions(aVertexCount, theUnreached);
		std::vector<std::size_t> reachedBy(aVertexCount, theNone);
		for (std::size_t line = 0; line < lineCount; ++line) {
			if (isOpen.at(line)) {
				positions.at(aVertices.Left(line)) = 0;
			}
		}
		PrivRelax(aEdges, positions, &reachedBy);
		const std::optional<std::size_t> best = PrivFurthest(positions, isMissing, aVertices);
		if (!best) {
			return;
		}
		isMissing.at(*best) = false;
		std::size_t vertex = aVertices.Right(*best);
		// Ends at the left end the path started from, as each edge was reached from its other end.
		while (reachedBy.at(vertex) != theNone) {
			Edge& edge = aEdges.at(reachedBy.at(vertex));
			if (edge.to == vertex) {
				++edge.flow;
				vertex = edge.from;
			} else {
				--edge.flow;
				vertex = edge.to;
			}
		}
		isOpen.at(aVertices.LineOf(vertex)) = false;
	}
}

} // namespace

std::vector<double>
Space(const Graph& aGraph, const Order& aOrder) {
	const Vertices vertices{aGraph.entries.size()};
	const std::size_t count = aGraph.entries.size() + (2 * aGraph.familyLines.size());
	std::vector<Edge> edges = PrivEdges(aGraph, aOrder, vertices);
	PrivSendFlow(edges, count, vertices);
	// The leftmost and the rightmost of the best positions.
	std::vector<double> leftmost(count, 0);
	PrivRelax(edges, leftmost);
	const double width = *std::max_element(leftmost.begin(), leftmost.end());
	std::vector<Edge> mirrored = edges;
	for (Edge& edge : mirrored) {
		std::swap(edge.from, edge.to);
	}
	std::vector<double> rightmost(count, -width);
	PrivRelax(mirrored, rightmost);
	std::vector<double> centers(aGraph.entries.size());
	for (std::size_t entry = 0; entry < centers.size(); ++entry) {
		centers.at(entry) = (leftmost.at(entry) - rightmost.at(entry)) / 2;
	}
	return centers;
}

} // namespace family_tree_layout
