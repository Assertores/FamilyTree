#include "spacing.hpp"

#include "drawing.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <deque>

// Minimizes the sum of right - left over all nets, where left <= x <= right for every member x, and
// the nodes of a row keep their distances. These are difference constraints, so the dual problem is
// a flow of the largest cost, with one unit from the left to the right end of every net; the
// positions are the potentials of that flow.
namespace {

struct Edge {
	int from;
	int to;
	double distance; // x[to] >= x[from] + distance
	int flow = 0;
};

// The longest paths along edges, and back along edges that carry flow.
void
PrivRelax(
	const std::vector<Edge>& aEdges,
	std::vector<double>& aOutX,
	std::vector<int>* aOutBy = nullptr) {
	std::vector<std::vector<int>> leaving(aOutX.size());
	for (int e = 0; e < static_cast<int>(aEdges.size()); ++e) {
		leaving[aEdges[e].from].push_back(e);
		leaving[aEdges[e].to].push_back(e);
	}
	std::deque<int> queue;
	std::vector<bool> waits(aOutX.size(), false);
	for (int v = 0; v < static_cast<int>(aOutX.size()); ++v) {
		if (aOutX[v] > -1e17) {
			queue.push_back(v);
			waits[v] = true;
		}
	}
	while (!queue.empty()) {
		const int v = queue.front();
		queue.pop_front();
		waits[v] = false;
		for (int e : leaving[v]) {
			const Edge& edge = aEdges[e];
			const bool forward = edge.from == v;
			if (!forward && edge.flow == 0) {
				continue;
			}
			const int to = forward ? edge.to : edge.from;
			const double x = aOutX[v] + (forward ? edge.distance : -edge.distance);
			if (x <= aOutX[to] + 1e-7) {
				continue;
			}
			aOutX[to] = x;
			if (aOutBy != nullptr) {
				(*aOutBy)[to] = e;
			}
			if (!waits[to]) {
				waits[to] = true;
				queue.push_back(to);
			}
		}
	}
}

} // namespace

std::vector<double>
Space(const Graph& aGraph, const Order& aOrder) {
	const int nodeCount = static_cast<int>(aGraph.nodes.size());
	const int netCount = static_cast<int>(aGraph.nets.size());
	const int count = nodeCount + 2 * netCount;
	const auto left = [&](int n) { return nodeCount + 2 * n; };
	const auto right = [&](int n) { return nodeCount + 2 * n + 1; };
	std::vector<Edge> edges;
	for (const std::vector<int>& row : aOrder) {
		for (std::size_t i = 1; i < row.size(); ++i) {
			const double widths =
				aGraph.nodes[row[i - 1]].width + aGraph.nodes[row[i]].width;
			edges.push_back({row[i - 1], row[i], widths / 2 + theGap});
		}
	}
	for (int n = 0; n < netCount; ++n) {
		const Net& net = aGraph.nets[n];
		const auto isConnection = [&](int aNode) { return aGraph.nodes[aNode].IsConnection(); };
		const bool connects = std::any_of(net.upper.begin(), net.upper.end(), isConnection)
			|| std::any_of(net.lower.begin(), net.lower.end(), isConnection);
		for (const std::vector<int>* members : {&aGraph.nets[n].upper, &aGraph.nets[n].lower}) {
			for (int node : *members) {
				// Lines leave a box left of its center and arrive right of it; that only matters for
				// the lines of connections, which are straight then.
				double port = 0;
				if (connects && !aGraph.nodes[node].IsConnection()) {
					// The place of a box's only line on that side.
					const double place = Ports() == PortStyle::Halves ? thePort
						: Ports() == PortStyle::Interlaced			   ? 5
																	   : 0;
					port = members == &aGraph.nets[n].upper ? -place : place;
				}
				edges.push_back({left(n), node, -port});
				edges.push_back({node, right(n), port});
			}
		}
	}
	// Successive best paths, each from the ends that still send to one that still receives.
	std::vector<int> open(netCount, 1);
	std::vector<int> missing(netCount, 1);
	for (int unit = 0; unit < netCount; ++unit) {
		std::vector<double> x(count, -1e18);
		std::vector<int> by(count, -1);
		for (int n = 0; n < netCount; ++n) {
			if (open[n] == 1) {
				x[left(n)] = 0;
			}
		}
		PrivRelax(edges, x, &by);
		int best = -1;
		for (int n = 0; n < netCount; ++n) {
			if (missing[n] == 1 && x[right(n)] > -1e17
				&& (best < 0 || x[right(n)] > x[right(best)])) {
				best = n;
			}
		}
		missing[best] = 0;
		int v = right(best);
		while (by[v] >= 0) {
			Edge& edge = edges[by[v]];
			if (edge.to == v) {
				++edge.flow;
				v = edge.from;
			} else {
				--edge.flow;
				v = edge.to;
			}
		}
		open[(v - nodeCount) / 2] = 0;
	}
	// The leftmost and the rightmost of the best positions; what is in the middle is as good, and
	// centers what is free to move.
	std::vector<double> leftmost(count, 0);
	PrivRelax(edges, leftmost);
	const double width = *std::max_element(leftmost.begin(), leftmost.end());
	std::vector<Edge> mirrored = edges;
	for (Edge& edge : mirrored) {
		std::swap(edge.from, edge.to);
	}
	std::vector<double> rightmost(count, -width);
	PrivRelax(mirrored, rightmost);
	std::vector<double> result(nodeCount);
	for (int v = 0; v < nodeCount; ++v) {
		result[v] = (leftmost[v] - rightmost[v]) / 2;
	}
	return result;
}
