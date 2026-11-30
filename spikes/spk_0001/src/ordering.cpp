#include "ordering.hpp"

#include "dot.hpp"
#include "layered.hpp"
#include "spacing.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <tuple>

const std::vector<std::pair<Ordering, std::string>>&
Orderings() {
	static const std::vector<std::pair<Ordering, std::string>> theOrderings = {
		{Ordering::ById, "by-id"},
		{Ordering::Simple, "simple"},
		{Ordering::Averaging, "averaging"},
		{Ordering::SwapNeighbours, "by-id+swap-neighbours"},
		{Ordering::SwapBlocks, "by-id+swap-groups"},
		{Ordering::SwapBranches, "by-id+swap-length"},
		{Ordering::SimpleSwap, "simple+swap-length"},
		{Ordering::AveragingNeighbours, "averaging+swap-neighbours"},
		{Ordering::AveragingSwap, "averaging+swap-length"},
		{Ordering::SimpleSwapAgain, "simple+swap-length-repeated"},
		{Ordering::SimpleSwapPartners, "simple+swap-partners"},
		{Ordering::AveragingSwapPartners, "averaging+swap-partners"},
		{Ordering::ByIdSwapPartners, "by-id+swap-partners"},
		{Ordering::Dot, "dot"},
		{Ordering::DotSwapPartners, "dot+swap-partners"},
		{Ordering::DotSwapWeighted, "dot+swap-weighted"},
		{Ordering::Layered, "layered"},
		{Ordering::LayeredSwapPartners, "layered+swap-partners"},
		{Ordering::LayeredSwapWeighted, "layered+swap-weighted"},
		{Ordering::Relaxed, "relaxed"},
		{Ordering::RelaxedSwapPartners, "relaxed+swap-partners"},
		{Ordering::RelaxedSwapWeighted, "relaxed+swap-weighted"},
		{Ordering::Annealing, "annealing"},
	};
	return theOrderings;
}

AnnealingEffort&
TheAnnealingEffort() {
	static AnnealingEffort theEffort;
	return theEffort;
}

Weights&
TheWeights() {
	static Weights theWeights;
	return theWeights;
}

namespace {

// Where the lines of a box leave and arrive, left and right of its center, in columns.
constexpr double thePortColumns = 0.1;

// How often one net of a section crosses another if its family line is the upper one.
int
PrivCrossings(
	const Net& aAbove,
	const Net& aBelow,
	const std::vector<double>& aX,
	const std::pair<double, double>& aSpanAbove,
	const std::pair<double, double>& aSpanBelow) {
	int crossings = 0;
	for (int node : aBelow.upper) {
		const double x = aX[node] - thePortColumns;
		crossings += static_cast<int>(aSpanAbove.first < x && x < aSpanAbove.second);
	}
	for (int node : aAbove.lower) {
		const double x = aX[node] + thePortColumns;
		crossings += static_cast<int>(aSpanBelow.first < x && x < aSpanBelow.second);
	}
	return crossings;
}

std::pair<double, double>
PrivSpan(const Net& aNet, const std::vector<double>& aX) {
	std::pair<double, double> span = {1e18, -1e18};
	for (int node : aNet.upper) {
		span.first = std::min(span.first, aX[node] - thePortColumns);
		span.second = std::max(span.second, aX[node] - thePortColumns);
	}
	for (int node : aNet.lower) {
		span.first = std::min(span.first, aX[node] + thePortColumns);
		span.second = std::max(span.second, aX[node] + thePortColumns);
	}
	return span;
}

// The length of a family line, from center to center.
double
PrivLength(const Net& aNet, const std::vector<double>& aX) {
	double left = 1e18;
	double right = -1e18;
	for (const std::vector<int>* members : {&aNet.upper, &aNet.lower}) {
		for (int node : *members) {
			left = std::min(left, aX[node]);
			right = std::max(right, aX[node]);
		}
	}
	return right - left;
}

// Two nets on their own cross as little as the better order of their family lines allows.
int
PrivSectionCrossings(const Graph& aGraph, int aSection, const std::vector<double>& aX) {
	const std::vector<int>& nets = aGraph.sectionNets[aSection];
	std::vector<std::pair<double, double>> spans;
	spans.reserve(nets.size());
	for (int net : nets) {
		spans.push_back(PrivSpan(aGraph.nets[net], aX));
	}
	int crossings = 0;
	for (std::size_t i = 0; i < nets.size(); ++i) {
		for (std::size_t j = i + 1; j < nets.size(); ++j) {
			if (spans[i].second <= spans[j].first || spans[j].second <= spans[i].first) {
				continue;
			}
			const Net& a = aGraph.nets[nets[i]];
			const Net& b = aGraph.nets[nets[j]];
			crossings += std::min(
				PrivCrossings(a, b, aX, spans[i], spans[j]),
				PrivCrossings(b, a, aX, spans[j], spans[i]));
		}
	}
	return crossings;
}

// In columns, as the order is drawn. The places in the row alone would mislead, as rows differ in
// how many nodes they hold.
std::vector<double>
PrivSpaced(const Graph& aGraph, const Order& aOrder) {
	constexpr double thePitch = 156;
	std::vector<double> x = Space(aGraph, aOrder);
	for (double& position : x) {
		position /= thePitch;
	}
	return x;
}

std::pair<int, double>
PrivQuality(const Graph& aGraph, const Order& aOrder) {
	const std::vector<double> x = PrivSpaced(aGraph, aOrder);
	int crossings = 0;
	double length = 0;
	for (std::size_t s = 0; s < aGraph.sectionNets.size(); ++s) {
		crossings += PrivSectionCrossings(aGraph, static_cast<int>(s), x);
	}
	for (const Net& net : aGraph.nets) {
		length += PrivLength(net, x);
	}
	return {crossings, length};
}

// Every Family below its Parents, Partners without a place of their own beside the Child.
Order
PrivSimple(const Graph& aGraph) {
	std::vector<std::vector<int>> partnersOf(aGraph.nodes.size());
	for (const auto& [a, b] : aGraph.partners) {
		partnersOf[a].push_back(b);
		partnersOf[b].push_back(a);
	}
	std::vector<bool> placed(aGraph.nodes.size(), false);
	Order order(aGraph.rows.size());
	for (std::size_t row = 0; row < aGraph.rows.size(); ++row) {
		const auto place = [&](int aNode) {
			if (placed[aNode]) {
				return;
			}
			placed[aNode] = true;
			order[row].push_back(aNode);
			for (int partner : partnersOf[aNode]) {
				// Those with Parents are placed below them.
				if (!placed[partner] && aGraph.nodes[partner].netsAbove.empty()) {
					placed[partner] = true;
					order[row].push_back(partner);
				}
			}
		};
		if (row > 0) {
			std::set<int> seen;
			for (int parent : order[row - 1]) {
				for (int net : aGraph.nodes[parent].netsBelow) {
					if (!seen.insert(net).second) {
						continue;
					}
					for (int child : aGraph.nets[net].lower) {
						place(child);
					}
				}
			}
		}
		for (int node : aGraph.rows[row]) {
			if (row == 0) {
				place(node);
			}
		}
		for (int node : aGraph.rows[row]) {
			place(node);
		}
	}
	return order;
}

Order
PrivAveraging(const Graph& aGraph, Order aOrder) {
	Order best = aOrder;
	std::pair<int, double> bestQuality = PrivQuality(aGraph, best);
	constexpr int theSweeps = 40;
	for (int sweep = 0; sweep < theSweeps; ++sweep) {
		const bool down = sweep % 2 == 0;
		const int rowCount = static_cast<int>(aOrder.size());
		for (int step = 1; step < rowCount; ++step) {
			const int row = down ? step : rowCount - 1 - step;
			const std::vector<double> x = PrivSpaced(aGraph, aOrder);
			// The nets on the side the sweep comes from; the others only hold Partners together.
			const auto average = [&](int aNode, bool aAbove) {
				const Node& node = aGraph.nodes[aNode];
				double sum = 0;
				int count = 0;
				for (int net : aAbove ? node.netsAbove : node.netsBelow) {
					const std::vector<int>& others =
						aAbove ? aGraph.nets[net].upper : aGraph.nets[net].lower;
					double of = 0;
					for (int other : others) {
						of += x[other];
					}
					sum += of / static_cast<double>(others.size());
					++count;
				}
				return std::pair<double, int>(count > 0 ? sum / count : 0, count);
			};
			std::map<int, double> values;
			for (int node : aOrder[row]) {
				const auto [value, count] = average(node, down);
				if (count > 0) {
					values[node] = value;
				}
			}
			std::map<int, double> keys;
			for (int node : aOrder[row]) {
				if (values.count(node) != 0) {
					keys[node] = values[node];
					continue;
				}
				// Without a neighbour on that side: beside the Partners, else where it is.
				double sum = 0;
				int count = 0;
				for (int net : aGraph.nodes[node].netsBelow) {
					for (int partner : aGraph.nets[net].upper) {
						if (values.count(partner) != 0) {
							sum += values[partner];
							++count;
						}
					}
				}
				keys[node] = count > 0 ? sum / count + 0.01 : x[node];
			}
			std::stable_sort(aOrder[row].begin(), aOrder[row].end(), [&](int a, int b) {
				return keys[a] < keys[b];
			});
		}
		const std::pair<int, double> quality = PrivQuality(aGraph, aOrder);
		if (quality < bestQuality) {
			bestQuality = quality;
			best = aOrder;
		}
	}
	return best;
}

// The swapping: rows of cells, a cell holds a node or nothing (-1).
class Swapping {
public:
	Swapping(const Graph& aGraph, const Order& aOrder, Weights aWeights)
		: myGraph(aGraph), myX(aGraph.nodes.size()), myPartnerWeight(aWeights.partners),
		  myCrossingWeight(aWeights.crossings) {
		// Near the spacing of the order, so that the start is as good as the order itself.
		const std::vector<double> x = Space(aGraph, aOrder);
		constexpr double thePitch = 156;
		std::vector<std::vector<int>> columns(aOrder.size());
		int last = 0;
		for (std::size_t row = 0; row < aOrder.size(); ++row) {
			int next = 0;
			for (int node : aOrder[row]) {
				const int column =
					std::max(next, static_cast<int>(std::lround(x[node] / thePitch)));
				columns[row].push_back(column);
				next = column + 1;
				last = std::max(last, column);
			}
		}
		myWidth = last + 3; // a free column on each side
		myCells.assign(aOrder.size(), std::vector<int>(myWidth, -1));
		for (std::size_t row = 0; row < aOrder.size(); ++row) {
			for (std::size_t i = 0; i < aOrder[row].size(); ++i) {
				myCells[row][columns[row][i] + 1] = aOrder[row][i];
				myX[aOrder[row][i]] = columns[row][i] + 1;
			}
		}
	}

	// Swaps two neighbouring groups of up to aLargest cells, in up to aRows rows at once, until no
	// swap is better any more.
	void Run(int aLargest, int aRows, OrderingStatistics& aStatistics) {
		const int rowCount = static_cast<int>(myCells.size());
		bool better = true;
		while (better) {
			better = false;
			++aStatistics.passes;
			for (int height = 1; height <= std::min(aRows, rowCount); ++height) {
				for (int top = 0; top + height <= rowCount; ++top) {
					for (int size = 2; size <= 2 * aLargest; ++size) {
						for (int a = std::max(1, size - aLargest); a <= std::min(aLargest, size - 1);
							 ++a) {
							for (int at = 0; at + size <= myWidth; ++at) {
								if (PrivTry(top, height, at, a, size - a)) {
									better = true;
									++aStatistics.swaps;
								}
							}
						}
					}
				}
			}
		}
	}

	// Random swaps of the same kinds, worse ones the less often the colder it gets; keeps the best.
	void Anneal(long long aMoves, unsigned aSeed) {
		std::mt19937 random(aSeed);
		const auto below = [&](int aEnd) {
			return static_cast<int>(random() % static_cast<unsigned>(aEnd));
		};
		constexpr int theLargest = 6;
		constexpr double theHot = 3;
		constexpr double theCold = 0.05;
		const int rowCount = static_cast<int>(myCells.size());
		double sum = 0;
		double bestSum = 0;
		std::vector<std::vector<int>> best = myCells;
		for (long long move = 0; move < aMoves; ++move) {
			const double done = static_cast<double>(move) / static_cast<double>(aMoves);
			const double heat = theHot * std::pow(theCold / theHot, done);
			// Mostly small groups in one row.
			const int a = random() % 2 == 0 ? 1 : 1 + below(theLargest);
			const int b = random() % 2 == 0 ? 1 : 1 + below(theLargest);
			const int height = random() % 3 != 0 ? 1 : 1 + below(rowCount);
			if (a + b > myWidth) {
				continue;
			}
			const int top = below(rowCount - height + 1);
			const int at = below(myWidth - a - b + 1);
			if (!PrivCollect(top, height, at, a, b)) {
				continue;
			}
			const double change = PrivChange(top, height, at, a, b);
			const double chance = static_cast<double>(random()) / 4294967296.0;
			if (change > 0 && chance >= std::exp(-change / heat)) {
				PrivRotate(top, height, at, b, a);
				continue;
			}
			sum += change;
			if (sum < bestSum - 1e-9) {
				bestSum = sum;
				best = myCells;
			}
		}
		myCells = best;
		for (const std::vector<int>& row : myCells) {
			for (int i = 0; i < myWidth; ++i) {
				if (row[i] >= 0) {
					myX[row[i]] = i;
				}
			}
		}
	}

	Order Result() const {
		Order order;
		for (const std::vector<int>& row : myCells) {
			order.emplace_back();
			std::copy_if(row.begin(), row.end(), std::back_inserter(order.back()), [](int aNode) {
				return aNode >= 0;
			});
		}
		return order;
	}

private:
	// Makes the swap, and returns how the weighted sum changes.
	double PrivChange(int aTop, int aHeight, int aAt, int aFirst, int aSecond) {
		const double length = PrivLengths();
		const int crossings = PrivCrossingsOfNets();
		PrivRotate(aTop, aHeight, aAt, aFirst, aSecond);
		return PrivLengths() - length
			+ myCrossingWeight * (PrivCrossingsOfNets() - crossings);
	}

	// The nets that a swap moves; false if it needs fewer rows.
	bool PrivCollect(int aTop, int aHeight, int aAt, int aFirst, int aSecond) {
		// Every row must hold something, else the same swap exists with fewer rows; and the ends
		// must, else with smaller groups.
		for (int row = aTop; row < aTop + aHeight; ++row) {
			const auto begin = myCells[row].begin() + aAt;
			if (std::all_of(begin, begin + aFirst + aSecond, [](int aNode) { return aNode < 0; })) {
				return false;
			}
		}
		myNets.clear();
		for (int row = aTop; row < aTop + aHeight; ++row) {
			for (int i = aAt; i < aAt + aFirst + aSecond; ++i) {
				const int node = myCells[row][i];
				if (node >= 0) {
					const Node& n = myGraph.nodes[node];
					myNets.insert(myNets.end(), n.netsAbove.begin(), n.netsAbove.end());
					myNets.insert(myNets.end(), n.netsBelow.begin(), n.netsBelow.end());
				}
			}
		}
		std::sort(myNets.begin(), myNets.end());
		myNets.erase(std::unique(myNets.begin(), myNets.end()), myNets.end());
		return true;
	}

	bool PrivTry(int aTop, int aHeight, int aAt, int aFirst, int aSecond) {
		if (!PrivCollect(aTop, aHeight, aAt, aFirst, aSecond)) {
			return false;
		}
		if (myCrossingWeight > 0) {
			const double lengthBefore = PrivLengths();
			PrivRotate(aTop, aHeight, aAt, aFirst, aSecond);
			const double lengthChange = PrivLengths() - lengthBefore;
			const int crossingsAfter = PrivCrossingsOfNets();
			PrivRotate(aTop, aHeight, aAt, aSecond, aFirst);
			const int change = crossingsAfter - PrivCrossingsOfNets();
			if (lengthChange + myCrossingWeight * change < -1e-9) {
				PrivRotate(aTop, aHeight, aAt, aFirst, aSecond);
				return true;
			}
			return false;
		}
		const double before = PrivLengths();
		PrivRotate(aTop, aHeight, aAt, aFirst, aSecond);
		const double after = PrivLengths();
		constexpr double theSame = 1e-9;
		if (after < before - theSame) {
			return true;
		}
		if (after < before + theSame) {
			const int crossingsAfter = PrivCrossingsAround(aTop, aHeight);
			PrivRotate(aTop, aHeight, aAt, aSecond, aFirst);
			if (crossingsAfter < PrivCrossingsAround(aTop, aHeight)) {
				PrivRotate(aTop, aHeight, aAt, aFirst, aSecond);
				return true;
			}
			return false;
		}
		PrivRotate(aTop, aHeight, aAt, aSecond, aFirst);
		return false;
	}

	double PrivLengths() const {
		double length = 0;
		for (int net : myNets) {
			length += PrivLength(myGraph.nets[net], myX);
			if (myPartnerWeight > 0) {
				const auto& upper = myGraph.nets[net].upper;
				const auto less = [&](int a, int b) { return myX[a] < myX[b]; };
				const auto ends = std::minmax_element(upper.begin(), upper.end(), less);
				length += myPartnerWeight * (myX[*ends.second] - myX[*ends.first]);
			}
		}
		return length;
	}

	// The crossings that the nets of myNets take part in.
	int PrivCrossingsOfNets() const {
		int crossings = 0;
		for (int net : myNets) {
			const Net& a = myGraph.nets[net];
			const auto span = PrivSpan(a, myX);
			for (int other : myGraph.sectionNets[a.section]) {
				const bool both = std::binary_search(myNets.begin(), myNets.end(), other);
				if (other == net || (both && other < net)) {
					continue;
				}
				const Net& b = myGraph.nets[other];
				const auto otherSpan = PrivSpan(b, myX);
				if (span.second <= otherSpan.first || otherSpan.second <= span.first) {
					continue;
				}
				crossings += std::min(
					PrivCrossings(a, b, myX, span, otherSpan),
					PrivCrossings(b, a, myX, otherSpan, span));
			}
		}
		return crossings;
	}

	int PrivCrossingsAround(int aTop, int aHeight) const {
		int crossings = 0;
		const int last = std::min(aTop + aHeight, static_cast<int>(myCells.size()) - 1);
		for (int section = std::max(0, aTop - 1); section < last; ++section) {
			crossings += PrivSectionCrossings(myGraph, section, myX);
		}
		return crossings;
	}

	void PrivRotate(int aTop, int aHeight, int aAt, int aFirst, int aSecond) {
		for (int row = aTop; row < aTop + aHeight; ++row) {
			const auto begin = myCells[row].begin() + aAt;
			std::rotate(begin, begin + aFirst, begin + aFirst + aSecond);
			for (int i = aAt; i < aAt + aFirst + aSecond; ++i) {
				if (myCells[row][i] >= 0) {
					myX[myCells[row][i]] = i;
				}
			}
		}
	}

	const Graph& myGraph;
	std::vector<double> myX;
	std::vector<std::vector<int>> myCells;
	int myWidth = 0;
	std::vector<int> myNets;
	double myPartnerWeight = 0;
	double myCrossingWeight = 0;
};

Order
PrivSwap(
	const Graph& aGraph,
	const Order& aStart,
	int aLargest,
	int aRows,
	OrderingStatistics& aStatistics,
	Weights aWeights = {0, 0}) {
	Swapping swapping(aGraph, aStart, aWeights);
	swapping.Run(aLargest, aRows, aStatistics);
	return swapping.Result();
}

// The spacing moves the nodes to other columns, where other swaps are better.
Order
PrivSwapAgain(
	const Graph& aGraph,
	int aLargest,
	OrderingStatistics& aStatistics,
	Weights aWeights,
	Order best) {
	std::pair<double, int> bestQuality = {1e18, 0};
	constexpr int theRounds = 6;
	for (int round = 0; round < theRounds; ++round) {
		const Order order = PrivSwap(
			aGraph, best, aLargest, static_cast<int>(aGraph.rows.size()), aStatistics,
			aWeights);
		const auto [crossings, length] = PrivQuality(aGraph, order);
		double quality = length + aWeights.crossings * crossings;
		if (aWeights.partners > 0) {
			const std::vector<double> x = PrivSpaced(aGraph, order);
			for (const Net& net : aGraph.nets) {
				const auto less = [&](int a, int b) { return x[a] < x[b]; };
				const auto ends = std::minmax_element(net.upper.begin(), net.upper.end(), less);
				quality += aWeights.partners * (x[*ends.second] - x[*ends.first]);
			}
		}
		if (std::pair<double, int>(quality, crossings) >= bestQuality) {
			break;
		}
		bestQuality = {quality, crossings};
		best = order;
	}
	return best;
}

// Every Family as springs that pull its members to their middle, in all rows at once. Boxes pass
// through each other; the spread of all that is connected is kept, so that nothing collapses.
Order
PrivRelaxed(const Graph& aGraph) {
	const std::size_t count = aGraph.nodes.size();
	std::vector<double> x = PrivSpaced(aGraph, PrivSimple(aGraph));
	// What is connected.
	std::vector<int> part(count);
	std::iota(part.begin(), part.end(), 0);
	for (bool again = true; again;) {
		again = false;
		for (const Net& net : aGraph.nets) {
			int lowest = static_cast<int>(count);
			for (const std::vector<int>* members : {&net.upper, &net.lower}) {
				for (int node : *members) {
					lowest = std::min(lowest, part[node]);
				}
			}
			for (const std::vector<int>* members : {&net.upper, &net.lower}) {
				for (int node : *members) {
					again = again || part[node] != lowest;
					part[node] = lowest;
				}
			}
		}
	}
	std::vector<double> degree(count);
	for (std::size_t n = 0; n < count; ++n) {
		degree[n] = static_cast<double>(
			aGraph.nodes[n].netsAbove.size() + aGraph.nodes[n].netsBelow.size());
	}
	constexpr int theSteps = 400;
	for (int step = 0; step < theSteps; ++step) {
		std::vector<double> pull(count, 0);
		for (const Net& net : aGraph.nets) {
			double sum = 0;
			int members = 0;
			for (const std::vector<int>* side : {&net.upper, &net.lower}) {
				for (int node : *side) {
					sum += x[node];
					++members;
				}
			}
			for (const std::vector<int>* side : {&net.upper, &net.lower}) {
				for (int node : *side) {
					pull[node] += sum / members;
				}
			}
		}
		std::map<int, std::pair<double, double>> middle; // sum, weight
		for (std::size_t n = 0; n < count; ++n) {
			if (degree[n] > 0) {
				x[n] = (x[n] + pull[n] / degree[n]) / 2;
			}
			middle[part[n]].first += x[n] * degree[n];
			middle[part[n]].second += degree[n];
		}
		std::map<int, std::pair<double, double>> spread;
		for (std::size_t n = 0; n < count; ++n) {
			const auto& [sum, weight] = middle[part[n]];
			if (weight > 0) {
				x[n] -= sum / weight;
			}
			spread[part[n]].first += x[n] * x[n] * degree[n];
			spread[part[n]].second += degree[n];
		}
		for (std::size_t n = 0; n < count; ++n) {
			const auto& [sum, weight] = spread[part[n]];
			if (sum > 0) {
				x[n] /= std::sqrt(sum / weight);
			}
		}
	}
	Order order = PrivSimple(aGraph); // for those at the same place
	for (std::vector<int>& row : order) {
		std::stable_sort(row.begin(), row.end(), [&](int a, int b) {
			constexpr double theSame = 1e-6;
			return part[a] != part[b] ? part[a] < part[b] : x[a] < x[b] - theSame;
		});
	}
	return order;
}

double
PrivWeightedSum(const Graph& aGraph, const Order& aOrder, Weights aWeights) {
	const auto [crossings, length] = PrivQuality(aGraph, aOrder);
	const std::vector<double> x = PrivSpaced(aGraph, aOrder);
	double sum = length + aWeights.crossings * crossings;
	for (const Net& net : aGraph.nets) {
		const auto less = [&](int a, int b) { return x[a] < x[b]; };
		const auto ends = std::minmax_element(net.upper.begin(), net.upper.end(), less);
		sum += aWeights.partners * (x[*ends.second] - x[*ends.first]);
	}
	return sum;
}

Order
PrivAnnealing(const Graph& aGraph, OrderingStatistics& aStatistics) {
	constexpr int theLargest = 6;
	const Order start = PrivSwapAgain(
		aGraph, theLargest, aStatistics, TheWeights(), MakeLayeredOrder(aGraph));
	Order best = start;
	double bestSum = PrivWeightedSum(aGraph, best, TheWeights());
	for (int run = 0; run < TheAnnealingEffort().runs; ++run) {
		Swapping swapping(aGraph, start, TheWeights());
		swapping.Anneal(TheAnnealingEffort().moves, 1U + static_cast<unsigned>(run));
		const Order order = PrivSwapAgain(
			aGraph, theLargest, aStatistics, TheWeights(), swapping.Result());
		const double sum = PrivWeightedSum(aGraph, order, TheWeights());
		if (sum < bestSum) {
			bestSum = sum;
			best = order;
		}
	}
	return best;
}

// A node in pictures of different parts of the data: a Person, or a connection, known by its Family
// and its distance from its Parents.
using Key = std::tuple<long long, std::vector<long long>, int>;

Key
PrivKey(const Graph& aGraph, int aNode) {
	const Node& node = aGraph.nodes[aNode];
	if (!node.IsConnection()) {
		return Key(node.person, {}, 0);
	}
	const Family& family = aGraph.tree.families[node.family];
	// Families differ in their Parents.
	return Key(-1, family.parents, node.row - aGraph.tree.rows.at(family.parents.front()));
}

} // namespace

double
WeightedSum(const Graph& aGraph, const Order& aOrder) {
	return PrivWeightedSum(aGraph, aOrder, TheWeights());
}

Order
StartFromPrevious(
	const Graph& aPrevious,
	const std::vector<double>& aX,
	const Graph& aGraph) {
	std::map<Key, double> before;
	for (std::size_t n = 0; n < aPrevious.nodes.size(); ++n) {
		before[PrivKey(aPrevious, static_cast<int>(n))] = aX[n];
	}
	const std::size_t count = aGraph.nodes.size();
	std::vector<double> x(count, 0);
	std::vector<bool> known(count, false);
	for (std::size_t n = 0; n < count; ++n) {
		const auto found = before.find(PrivKey(aGraph, static_cast<int>(n)));
		if (found != before.end()) {
			x[n] = found->second;
			known[n] = true;
		}
	}
	// From what is known outwards: the middle of the known members of a Family.
	for (bool again = true; again;) {
		std::vector<std::pair<std::size_t, double>> found;
		for (std::size_t n = 0; n < count; ++n) {
			if (known[n]) {
				continue;
			}
			double sum = 0;
			int members = 0;
			for (const std::vector<int>* nets : {&aGraph.nodes[n].netsAbove, &aGraph.nodes[n].netsBelow}) {
				for (int net : *nets) {
					for (const std::vector<int>* side : {&aGraph.nets[net].upper, &aGraph.nets[net].lower}) {
						for (int node : *side) {
							if (known[node]) {
								sum += x[node];
								++members;
							}
						}
					}
				}
			}
			if (members > 0) {
				found.emplace_back(n, sum / members);
			}
		}
		for (const auto& [n, at] : found) {
			x[n] = at;
			known[n] = true;
		}
		again = !found.empty();
	}
	Order order = aGraph.rows;
	for (std::vector<int>& row : order) {
		std::stable_sort(row.begin(), row.end(), [&](int a, int b) { return x[a] < x[b]; });
	}
	return order;
}

Order
SwapFromPrevious(
	const Graph& aPrevious,
	const std::vector<double>& aX,
	const Graph& aGraph,
	OrderingStatistics* aOutStatistics) {
	OrderingStatistics statistics;
	constexpr int theLargest = 6;
	Order order = PrivSwapAgain(
		aGraph, theLargest, statistics, TheWeights(), StartFromPrevious(aPrevious, aX, aGraph));
	if (aOutStatistics != nullptr) {
		*aOutStatistics = statistics;
	}
	return order;
}

Order
SwapFrom(const Graph& aGraph, const Order& aStart) {
	OrderingStatistics statistics;
	constexpr int theLargest = 6;
	return PrivSwapAgain(aGraph, theLargest, statistics, TheWeights(), aStart);
}

Order
MakeOrder(const Graph& aGraph, Ordering aOrdering, OrderingStatistics* aOutStatistics) {
	constexpr int theLargest = 6;
	const int all = static_cast<int>(aGraph.rows.size());
	OrderingStatistics statistics;
	Order order;
	switch (aOrdering) {
	case Ordering::ById:
		order = aGraph.rows;
		break;
	case Ordering::Simple:
		order = PrivSimple(aGraph);
		break;
	case Ordering::Averaging:
		order = PrivAveraging(aGraph, PrivSimple(aGraph));
		break;
	case Ordering::SwapNeighbours:
		order = PrivSwap(aGraph, aGraph.rows, 1, 1, statistics);
		break;
	case Ordering::SwapBlocks:
		order = PrivSwap(aGraph, aGraph.rows, theLargest, 1, statistics);
		break;
	case Ordering::SwapBranches:
		order = PrivSwap(aGraph, aGraph.rows, theLargest, all, statistics);
		break;
	case Ordering::SimpleSwap:
		order = PrivSwap(aGraph, PrivSimple(aGraph), theLargest, all, statistics);
		break;
	case Ordering::AveragingNeighbours:
		order = PrivSwap(aGraph, PrivAveraging(aGraph, PrivSimple(aGraph)), 1, 1, statistics);
		break;
	case Ordering::AveragingSwap:
		order =
			PrivSwap(aGraph, PrivAveraging(aGraph, PrivSimple(aGraph)), theLargest, all, statistics);
		break;
	case Ordering::SimpleSwapAgain:
		order = PrivSwapAgain(aGraph, theLargest, statistics, {0, 0}, PrivSimple(aGraph));
		break;
	case Ordering::SimpleSwapPartners:
		order = PrivSwapAgain(aGraph, theLargest, statistics, {1, 0}, PrivSimple(aGraph));
		break;
	case Ordering::AveragingSwapPartners:
		order = PrivSwapAgain(
			aGraph, theLargest, statistics, {1, 0}, PrivAveraging(aGraph, PrivSimple(aGraph)));
		break;
	case Ordering::ByIdSwapPartners:
		order = PrivSwapAgain(aGraph, theLargest, statistics, {1, 0}, aGraph.rows);
		break;
	case Ordering::Dot:
		order = MakeDotOrder(aGraph);
		break;
	case Ordering::DotSwapPartners:
		order = PrivSwapAgain(aGraph, theLargest, statistics, {1, 0}, MakeDotOrder(aGraph));
		break;
	case Ordering::DotSwapWeighted:
		order = PrivSwapAgain(aGraph, theLargest, statistics, TheWeights(), MakeDotOrder(aGraph));
		break;
	case Ordering::Layered:
		order = MakeLayeredOrder(aGraph);
		break;
	case Ordering::LayeredSwapPartners:
		order = PrivSwapAgain(aGraph, theLargest, statistics, {1, 0}, MakeLayeredOrder(aGraph));
		break;
	case Ordering::LayeredSwapWeighted:
		order =
			PrivSwapAgain(aGraph, theLargest, statistics, TheWeights(), MakeLayeredOrder(aGraph));
		break;
	case Ordering::Relaxed:
		order = PrivRelaxed(aGraph);
		break;
	case Ordering::RelaxedSwapPartners:
		order = PrivSwapAgain(aGraph, theLargest, statistics, {1, 0}, PrivRelaxed(aGraph));
		break;
	case Ordering::RelaxedSwapWeighted:
		order = PrivSwapAgain(aGraph, theLargest, statistics, TheWeights(), PrivRelaxed(aGraph));
		break;
	case Ordering::Annealing:
		order = PrivAnnealing(aGraph, statistics);
		break;
	}
	if (aOutStatistics != nullptr) {
		*aOutStatistics = statistics;
	}
	return order;
}

Order
PartOf(const Graph& aWhole, const Order& aOrder, const Graph& aPart) {
	std::map<Key, std::size_t> positions;
	for (const std::vector<int>& row : aOrder) {
		for (std::size_t i = 0; i < row.size(); ++i) {
			positions[PrivKey(aWhole, row[i])] = i;
		}
	}
	Order order = aPart.rows;
	for (std::vector<int>& row : order) {
		std::sort(row.begin(), row.end(), [&](int a, int b) {
			return positions.at(PrivKey(aPart, a)) < positions.at(PrivKey(aPart, b));
		});
	}
	return order;
}
