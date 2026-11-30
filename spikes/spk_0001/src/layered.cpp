#include "layered.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace {

// Rows of nodes and rows of net points take turns; a vertex is a node or, after them, a net.
class Layers {
public:
	Layers(const Graph& aGraph, bool aFromTop): myNodeCount(static_cast<int>(aGraph.nodes.size())) {
		const int count = myNodeCount + static_cast<int>(aGraph.nets.size());
		myUp.resize(count);
		myDown.resize(count);
		myPlace.resize(count);
		for (int n = 0; n < static_cast<int>(aGraph.nets.size()); ++n) {
			for (int node : aGraph.nets[n].upper) {
				myDown[node].push_back(myNodeCount + n);
				myUp[myNodeCount + n].push_back(node);
			}
			for (int node : aGraph.nets[n].lower) {
				myUp[node].push_back(myNodeCount + n);
				myDown[myNodeCount + n].push_back(node);
			}
		}
		std::vector<int> layerOf(count);
		const int layerCount = 2 * static_cast<int>(aGraph.rows.size()) - 1;
		myLayers.resize(layerCount);
		for (int n = 0; n < myNodeCount; ++n) {
			layerOf[n] = 2 * aGraph.nodes[n].row;
		}
		for (int n = 0; n < static_cast<int>(aGraph.nets.size()); ++n) {
			layerOf[myNodeCount + n] = 2 * aGraph.nets[n].section + 1;
		}
		// Breadth first, so that what is connected starts together.
		std::vector<bool> seen(count, false);
		std::vector<int> queue;
		const auto visit = [&](int aVertex) {
			if (!seen[aVertex]) {
				seen[aVertex] = true;
				queue.push_back(aVertex);
				myLayers[layerOf[aVertex]].push_back(aVertex);
			}
		};
		for (int step = 0; step < layerCount; ++step) {
			const int layer = aFromTop ? step : layerCount - 1 - step;
			for (int v = 0; v < count; ++v) {
				if (layerOf[v] != layer) {
					continue;
				}
				visit(v);
				for (std::size_t at = 0; at < queue.size(); ++at) {
					const int next = queue[at];
					for (int other : aFromTop ? myDown[next] : myUp[next]) {
						visit(other);
					}
					for (int other : aFromTop ? myUp[next] : myDown[next]) {
						visit(other);
					}
				}
				queue.clear();
			}
		}
		for (const std::vector<int>& layer : myLayers) {
			PrivPlace(layer);
		}
	}

	void Run() {
		std::vector<std::vector<int>> best = myLayers;
		long long fewest = Crossings();
		constexpr int theIterations = 60;
		for (int i = 0; i < theIterations && fewest > 0; ++i) {
			PrivMedians(i % 2 == 0, i % 4 < 2);
			PrivTranspose(i % 4 < 2);
			const long long crossings = Crossings();
			if (crossings < fewest) {
				fewest = crossings;
				best = myLayers;
			}
		}
		myLayers = best;
		for (const std::vector<int>& layer : myLayers) {
			PrivPlace(layer);
		}
	}

	long long Crossings() const {
		long long crossings = 0;
		for (std::size_t layer = 1; layer < myLayers.size(); ++layer) {
			std::vector<int> ends;
			for (int v : myLayers[layer - 1]) {
				std::vector<int> places;
				for (int other : myDown[v]) {
					places.push_back(myPlace[other]);
				}
				std::sort(places.begin(), places.end());
				ends.insert(ends.end(), places.begin(), places.end());
			}
			for (std::size_t i = 0; i < ends.size(); ++i) {
				for (std::size_t j = i + 1; j < ends.size(); ++j) {
					crossings += static_cast<int>(ends[i] > ends[j]);
				}
			}
		}
		return crossings;
	}

	Order NodeOrder() const {
		Order order;
		for (std::size_t layer = 0; layer < myLayers.size(); layer += 2) {
			order.push_back(myLayers[layer]);
		}
		return order;
	}

private:
	void PrivPlace(const std::vector<int>& aLayer) {
		for (std::size_t i = 0; i < aLayer.size(); ++i) {
			myPlace[aLayer[i]] = static_cast<int>(i);
		}
	}

	double PrivMedian(const std::vector<int>& aOthers) const {
		std::vector<int> p;
		for (int other : aOthers) {
			p.push_back(myPlace[other]);
		}
		if (p.empty()) {
			return -1;
		}
		std::sort(p.begin(), p.end());
		const std::size_t m = p.size() / 2;
		if (p.size() % 2 == 1) {
			return p[m];
		}
		if (p.size() == 2) {
			return (p[0] + p[1]) / 2.0;
		}
		const double left = p[m - 1] - p.front();
		const double right = p.back() - p[m];
		return left + right > 0 ? (p[m - 1] * right + p[m] * left) / (left + right)
								: (p[m - 1] + p[m]) / 2.0;
	}

	// Those without neighbours keep their place.
	void PrivMedians(bool aDown, bool aBackwards) {
		const int count = static_cast<int>(myLayers.size());
		for (int step = 1; step < count; ++step) {
			std::vector<int>& layer = myLayers[aDown ? step : count - 1 - step];
			std::vector<std::pair<double, int>> moving;
			std::vector<std::size_t> free;
			for (std::size_t i = 0; i < layer.size(); ++i) {
				const double median = PrivMedian(aDown ? myUp[layer[i]] : myDown[layer[i]]);
				if (median >= 0) {
					moving.emplace_back(median, layer[i]);
					free.push_back(i);
				}
			}
			if (aBackwards) {
				std::reverse(moving.begin(), moving.end());
			}
			std::stable_sort(moving.begin(), moving.end(), [](const auto& a, const auto& b) {
				return a.first < b.first;
			});
			for (std::size_t i = 0; i < free.size(); ++i) {
				layer[free[i]] = moving[i].second;
			}
			PrivPlace(layer);
		}
	}

	// The crossings between the lines of two neighbours, the first on the left.
	int PrivPair(const std::vector<int>& aLeft, const std::vector<int>& aRight) const {
		int crossings = 0;
		for (int a : aLeft) {
			for (int b : aRight) {
				crossings += static_cast<int>(myPlace[a] > myPlace[b]);
			}
		}
		return crossings;
	}

	void PrivTranspose(bool aEqualsToo) {
		constexpr int thePasses = 50;
		bool better = true;
		for (int pass = 0; pass < thePasses && better; ++pass) {
			better = false;
			for (std::vector<int>& layer : myLayers) {
				for (std::size_t i = 1; i < layer.size(); ++i) {
					const int a = layer[i - 1];
					const int b = layer[i];
					const int before = PrivPair(myUp[a], myUp[b]) + PrivPair(myDown[a], myDown[b]);
					const int after = PrivPair(myUp[b], myUp[a]) + PrivPair(myDown[b], myDown[a]);
					if (after < before || (aEqualsToo && pass == 0 && after == before)) {
						better = better || after < before;
						std::swap(layer[i - 1], layer[i]);
						myPlace[b] = static_cast<int>(i) - 1;
						myPlace[a] = static_cast<int>(i);
					}
				}
			}
		}
	}

	int myNodeCount;
	std::vector<std::vector<int>> myUp;
	std::vector<std::vector<int>> myDown;
	std::vector<int> myPlace;
	std::vector<std::vector<int>> myLayers;
};

} // namespace

Order
MakeLayeredOrder(const Graph& aGraph) {
	Layers top(aGraph, true);
	Layers bottom(aGraph, false);
	top.Run();
	bottom.Run();
	return top.Crossings() <= bottom.Crossings() ? top.NodeOrder() : bottom.NodeOrder();
}
