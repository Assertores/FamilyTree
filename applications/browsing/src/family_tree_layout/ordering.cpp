#include "ordering.hpp"

#include "graph.hpp"
#include "spacing.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace family_tree_layout {

namespace {

// Lengths that differ less are the same.
constexpr double theSame = 1e-9;
// Where the lines of an entry leave and arrive, left and right of its center, in columns, so that
// two lines at the same place are told apart when crossings are counted.
constexpr double thePortColumns = 0.1;
// How much a column of distance between the Parents of a Family counts, against a column of family
// line.
constexpr double thePartnerWeight = 1;
// The largest group of neighbours that is swapped with another.
constexpr std::size_t theLargestGroup = 6;
// Of the swapping and the spacing; the spike never needed more.
constexpr int theRounds = 6;
// Of the relaxed start.
constexpr int theRelaxedSteps = 400;

// The width of a column: an average box and a gap.
double
PrivPitch(const Graph& aGraph) {
	double widths = 0;
	std::size_t boxes = 0;
	for (const Entry& entry : aGraph.entries) {
		if (!entry.IsConnector()) {
			widths += entry.width;
			++boxes;
		}
	}
	return (boxes == 0 ? 0 : widths / static_cast<double>(boxes)) + theGap;
}

// The positions of the spacing, in columns.
std::vector<double>
PrivSpaced(const Graph& aGraph, const Order& aOrder, double aPitch) {
	std::vector<double> columns = Space(aGraph, aOrder);
	for (double& position : columns) {
		position /= aPitch;
	}
	return columns;
}

std::pair<double, double>
PrivSpan(const FamilyLine& aLine, const std::vector<double>& aColumns) {
	std::pair<double, double> span = {
		std::numeric_limits<double>::max(),
		std::numeric_limits<double>::lowest()};
	for (const std::size_t entry : aLine.upper) {
		span.first = std::min(span.first, aColumns.at(entry) - thePortColumns);
		span.second = std::max(span.second, aColumns.at(entry) - thePortColumns);
	}
	for (const std::size_t entry : aLine.lower) {
		span.first = std::min(span.first, aColumns.at(entry) + thePortColumns);
		span.second = std::max(span.second, aColumns.at(entry) + thePortColumns);
	}
	return span;
}

// From center to center.
double
PrivLength(const FamilyLine& aLine, const std::vector<double>& aColumns) {
	double left = std::numeric_limits<double>::max();
	double right = std::numeric_limits<double>::lowest();
	for (const std::vector<std::size_t>* members : {&aLine.upper, &aLine.lower}) {
		for (const std::size_t entry : *members) {
			left = std::min(left, aColumns.at(entry));
			right = std::max(right, aColumns.at(entry));
		}
	}
	return right - left;
}

// From the leftmost to the rightmost Parent.
double
PrivPartnerDistance(const FamilyLine& aLine, const std::vector<double>& aColumns) {
	const auto less = [&aColumns](std::size_t aOne, std::size_t aOther) {
		return aColumns.at(aOne) < aColumns.at(aOther);
	};
	const auto [left, right] = std::minmax_element(aLine.upper.begin(), aLine.upper.end(), less);
	return left == aLine.upper.end() ? 0 : aColumns.at(*right) - aColumns.at(*left);
}

// How often aBelow is crossed by the vertical lines of aAbove and the other way round, if the
// family line of aAbove is the upper one.
int
PrivCrossings(
	const FamilyLine& aAbove,
	const FamilyLine& aBelow,
	const std::vector<double>& aColumns,
	const std::pair<double, double>& aSpanAbove,
	const std::pair<double, double>& aSpanBelow) {
	int crossings = 0;
	for (const std::size_t entry : aBelow.upper) {
		const double column = aColumns.at(entry) - thePortColumns;
		crossings += static_cast<int>(aSpanAbove.first < column && column < aSpanAbove.second);
	}
	for (const std::size_t entry : aAbove.lower) {
		const double column = aColumns.at(entry) + thePortColumns;
		crossings += static_cast<int>(aSpanBelow.first < column && column < aSpanBelow.second);
	}
	return crossings;
}

// Two family lines cross as little as the better of their two heights allows.
int
PrivPairCrossings(
	const FamilyLine& aOne,
	const FamilyLine& aOther,
	const std::vector<double>& aColumns) {
	const auto one = PrivSpan(aOne, aColumns);
	const auto other = PrivSpan(aOther, aColumns);
	if (one.second <= other.first || other.second <= one.first) {
		return 0;
	}
	return std::min(
		PrivCrossings(aOne, aOther, aColumns, one, other),
		PrivCrossings(aOther, aOne, aColumns, other, one));
}

int
PrivSectionCrossings(
	const Graph& aGraph,
	std::size_t aSection,
	const std::vector<double>& aColumns) {
	const std::vector<std::size_t>& lines = aGraph.sectionLines.at(aSection);
	int crossings = 0;
	for (std::size_t one = 0; one < lines.size(); ++one) {
		for (std::size_t other = one + 1; other < lines.size(); ++other) {
			crossings += PrivPairCrossings(
				aGraph.familyLines.at(lines.at(one)),
				aGraph.familyLines.at(lines.at(other)),
				aColumns);
		}
	}
	return crossings;
}

// Places the entries of a row from left to right, each with the Partners who have no Parents in the
// picture beside it.
class RowPlacer {
public:
	explicit RowPlacer(const Graph& aGraph)
		: myGraph(&aGraph)
		, myPartnersOf(aGraph.entries.size())
		, myIsPlaced(aGraph.entries.size(), false) {
		for (const auto& [one, other] : aGraph.partners) {
			myPartnersOf.at(one).push_back(other);
			myPartnersOf.at(other).push_back(one);
		}
	}

	void Place(std::size_t aEntry, std::vector<std::size_t>& aRow) {
		if (myIsPlaced.at(aEntry)) {
			return;
		}
		myIsPlaced.at(aEntry) = true;
		aRow.push_back(aEntry);
		for (const std::size_t partner : myPartnersOf.at(aEntry)) {
			// Those with Parents are placed below them.
			if (!myIsPlaced.at(partner) && myGraph->entries.at(partner).linesAbove.empty()) {
				myIsPlaced.at(partner) = true;
				aRow.push_back(partner);
			}
		}
	}

	// The Children of every family line of aAbove, in the order of their Parents.
	void PlaceBelow(const std::vector<std::size_t>& aAbove, std::vector<std::size_t>& aRow) {
		std::set<std::size_t> seen;
		for (const std::size_t parent : aAbove) {
			for (const std::size_t line : myGraph->entries.at(parent).linesBelow) {
				if (!seen.insert(line).second) {
					continue;
				}
				for (const std::size_t child : myGraph->familyLines.at(line).lower) {
					Place(child, aRow);
				}
			}
		}
	}

private:
	const Graph* myGraph;
	std::vector<std::vector<std::size_t>> myPartnersOf;
	std::vector<bool> myIsPlaced;
};

// Every Family below its Parents, from the top.
Order
PrivSimple(const Graph& aGraph) {
	RowPlacer placer(aGraph);
	Order order(aGraph.rows.size());
	for (std::size_t row = 0; row < aGraph.rows.size(); ++row) {
		if (row > 0) {
			placer.PlaceBelow(order.at(row - 1), order.at(row));
		}
		for (const std::size_t entry : aGraph.rows.at(row)) {
			placer.Place(entry, order.at(row));
		}
	}
	return order;
}

// The connected parts of the Family Tree: the smallest entry of its part for every entry.
std::vector<std::size_t>
PrivParts(const Graph& aGraph) {
	std::vector<std::size_t> part(aGraph.entries.size());
	std::iota(part.begin(), part.end(), 0);
	// Ends, as every pass that goes on lowers a part, which cannot go below 0.
	for (bool again = true; again;) {
		again = false;
		for (const FamilyLine& line : aGraph.familyLines) {
			std::size_t lowest = aGraph.entries.size();
			for (const std::vector<std::size_t>* members : {&line.upper, &line.lower}) {
				for (const std::size_t entry : *members) {
					lowest = std::min(lowest, part.at(entry));
				}
			}
			for (const std::vector<std::size_t>* members : {&line.upper, &line.lower}) {
				for (const std::size_t entry : *members) {
					again = again || part.at(entry) != lowest;
					part.at(entry) = lowest;
				}
			}
		}
	}
	return part;
}

// One step of the springs: every family line pulls its members to their middle.
void
PrivPull(const Graph& aGraph, const std::vector<double>& aDegree, std::vector<double>& aColumns) {
	std::vector<double> pull(aColumns.size(), 0);
	for (const FamilyLine& line : aGraph.familyLines) {
		double sum = 0;
		double members = 0;
		for (const std::vector<std::size_t>* side : {&line.upper, &line.lower}) {
			for (const std::size_t entry : *side) {
				sum += aColumns.at(entry);
				members += 1;
			}
		}
		for (const std::vector<std::size_t>* side : {&line.upper, &line.lower}) {
			for (const std::size_t entry : *side) {
				pull.at(entry) += sum / members;
			}
		}
	}
	for (std::size_t entry = 0; entry < aColumns.size(); ++entry) {
		if (aDegree.at(entry) > 0) {
			aColumns.at(entry) = (aColumns.at(entry) + (pull.at(entry) / aDegree.at(entry))) / 2;
		}
	}
}

// Every part keeps its middle at 0 and its spread at 1, so that it does not collapse.
void
PrivKeepSpread(
	const std::vector<std::size_t>& aPart,
	const std::vector<double>& aDegree,
	std::vector<double>& aColumns) {
	// The sum and the weight of every part.
	std::map<std::size_t, std::pair<double, double>> middle;
	for (std::size_t entry = 0; entry < aColumns.size(); ++entry) {
		middle[aPart.at(entry)].first += aColumns.at(entry) * aDegree.at(entry);
		middle[aPart.at(entry)].second += aDegree.at(entry);
	}
	std::map<std::size_t, std::pair<double, double>> spread;
	for (std::size_t entry = 0; entry < aColumns.size(); ++entry) {
		const auto& [sum, weight] = middle[aPart.at(entry)];
		if (weight > 0) {
			aColumns.at(entry) -= sum / weight;
		}
		spread[aPart.at(entry)].first +=
			aColumns.at(entry) * aColumns.at(entry) * aDegree.at(entry);
		spread[aPart.at(entry)].second += aDegree.at(entry);
	}
	for (std::size_t entry = 0; entry < aColumns.size(); ++entry) {
		const auto& [sum, weight] = spread[aPart.at(entry)];
		if (sum > 0) {
			aColumns.at(entry) /= std::sqrt(sum / weight);
		}
	}
}

// Every Family as springs that pull its members to their middle, in all rows at once. Entries pass
// through each other; the spread of everything that is connected is kept.
Order
PrivRelaxed(const Graph& aGraph, double aPitch) {
	const Order simple = PrivSimple(aGraph);
	std::vector<double> columns = PrivSpaced(aGraph, simple, aPitch);
	const std::vector<std::size_t> part = PrivParts(aGraph);
	std::vector<double> degree(aGraph.entries.size());
	for (std::size_t entry = 0; entry < degree.size(); ++entry) {
		const Entry& one = aGraph.entries.at(entry);
		degree.at(entry) = static_cast<double>(one.linesAbove.size() + one.linesBelow.size());
	}
	for (int step = 0; step < theRelaxedSteps; ++step) {
		PrivPull(aGraph, degree, columns);
		PrivKeepSpread(part, degree, columns);
	}
	Order order = simple; // for those at the same place
	for (std::vector<std::size_t>& row : order) {
		std::stable_sort(row.begin(), row.end(), [&](std::size_t aOne, std::size_t aOther) {
			constexpr double same = 1e-6;
			return part.at(aOne) != part.at(aOther) ? part.at(aOne) < part.at(aOther)
													: columns.at(aOne) < columns.at(aOther) - same;
		});
	}
	return order;
}

// The column nearest to a position in columns. Positions of the spacing are never negative, and
// far below the largest column.
std::size_t
PrivColumn(double aPosition) {
	return static_cast<std::size_t>(std::lround(std::max(0.0, aPosition)));
}

// The swapping: rows of cells, each holding an entry or nothing.
class Swapping {
public:
	Swapping(const Graph& aGraph, const Order& aOrder, double aPitch)
		: myGraph(&aGraph)
		, myX(aGraph.entries.size()) {
		// Near the spacing of the order, so that the start is as good as the order itself.
		const std::vector<double> spaced = PrivSpaced(aGraph, aOrder, aPitch);
		std::vector<std::vector<std::size_t>> columns(aOrder.size());
		std::size_t last = 0;
		for (std::size_t row = 0; row < aOrder.size(); ++row) {
			std::size_t next = 0;
			for (const std::size_t entry : aOrder.at(row)) {
				const std::size_t column = std::max(next, PrivColumn(spaced.at(entry)));
				columns.at(row).push_back(column);
				next = column + 1;
				last = std::max(last, column);
			}
		}
		myWidth = last + 3; // a free column on each side
		myCells.assign(aOrder.size(), std::vector<std::size_t>(myWidth, theNone));
		for (std::size_t row = 0; row < aOrder.size(); ++row) {
			for (std::size_t i = 0; i < aOrder.at(row).size(); ++i) {
				myCells.at(row).at(columns.at(row).at(i) + 1) = aOrder.at(row).at(i);
				myX.at(aOrder.at(row).at(i)) = static_cast<double>(columns.at(row).at(i) + 1);
			}
		}
	}

	// Swaps two neighbouring groups of cells, in one row or in several at once, until no swap is
	// better any more; false if it was cancelled.
	bool Run(const std::function<bool()>& aIsCancelled) {
		// Ends, as every pass that goes on makes the total shorter, or keeps it and has fewer
		// crossings, and there are only so many orders.
		for (bool isBetter = true; isBetter;) {
			isBetter = false;
			for (std::size_t height = 1; height <= myCells.size(); ++height) {
				if (aIsCancelled()) {
					return false;
				}
				for (std::size_t top = 0; top + height <= myCells.size(); ++top) {
					isBetter = PrivTryAll(top, height) || isBetter;
				}
			}
		}
		return true;
	}

	[[nodiscard]] Order Result() const {
		Order order;
		for (const std::vector<std::size_t>& row : myCells) {
			order.emplace_back();
			std::copy_if(
				row.begin(),
				row.end(),
				std::back_inserter(order.back()),
				[](std::size_t aEntry) { return aEntry != theNone; });
		}
		return order;
	}

private:
	// Every pair of neighbouring groups in these rows.
	bool PrivTryAll(std::size_t aTop, std::size_t aHeight) {
		bool isBetter = false;
		for (std::size_t size = 2; size <= 2 * theLargestGroup; ++size) {
			const std::size_t smallest = size > theLargestGroup ? size - theLargestGroup : 1;
			for (std::size_t first = smallest; first <= std::min(theLargestGroup, size - 1);
				 ++first) {
				for (std::size_t at = 0; at + size <= myWidth; ++at) {
					isBetter = PrivTry(aTop, aHeight, at, first, size - first) || isBetter;
				}
			}
		}
		return isBetter;
	}

	// The family lines that a swap moves; false if the same swap exists with fewer rows.
	bool PrivCollect(std::size_t aTop, std::size_t aHeight, std::size_t aAt, std::size_t aCount) {
		for (std::size_t row = aTop; row < aTop + aHeight; ++row) {
			const auto begin = myCells.at(row).begin() + static_cast<std::ptrdiff_t>(aAt);
			const auto end = begin + static_cast<std::ptrdiff_t>(aCount);
			if (std::all_of(begin, end, [](std::size_t aEntry) { return aEntry == theNone; })) {
				return false;
			}
		}
		myLines.clear();
		for (std::size_t row = aTop; row < aTop + aHeight; ++row) {
			for (std::size_t i = aAt; i < aAt + aCount; ++i) {
				const std::size_t entry = myCells.at(row).at(i);
				if (entry != theNone) {
					const Entry& one = myGraph->entries.at(entry);
					myLines.insert(myLines.end(), one.linesAbove.begin(), one.linesAbove.end());
					myLines.insert(myLines.end(), one.linesBelow.begin(), one.linesBelow.end());
				}
			}
		}
		std::sort(myLines.begin(), myLines.end());
		myLines.erase(std::unique(myLines.begin(), myLines.end()), myLines.end());
		return true;
	}

	// Keeps a swap that makes the family lines shorter, or keeps their length and the crossings
	// fewer.
	bool PrivTry(
		std::size_t aTop,
		std::size_t aHeight,
		std::size_t aAt,
		std::size_t aFirst,
		std::size_t aSecond) {
		if (!PrivCollect(aTop, aHeight, aAt, aFirst + aSecond)) {
			return false;
		}
		const double before = PrivLengths();
		PrivRotate(aTop, aHeight, aAt, aFirst, aSecond);
		const double after = PrivLengths();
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

	[[nodiscard]] double PrivLengths() const {
		double length = 0;
		for (const std::size_t line : myLines) {
			const FamilyLine& familyLine = myGraph->familyLines.at(line);
			length += PrivLength(familyLine, myX)
					  + (thePartnerWeight * PrivPartnerDistance(familyLine, myX));
		}
		return length;
	}

	[[nodiscard]] int PrivCrossingsAround(std::size_t aTop, std::size_t aHeight) const {
		int crossings = 0;
		const std::size_t first = aTop > 0 ? aTop - 1 : 0;
		const std::size_t last = std::min(aTop + aHeight, myCells.size() - 1);
		for (std::size_t section = first; section < last; ++section) {
			crossings += PrivSectionCrossings(*myGraph, section, myX);
		}
		return crossings;
	}

	// The aLeft cells from aAt change sides with the aRight cells after them; the same with the
	// sizes swapped undoes it.
	void PrivRotate(
		std::size_t aTop,
		std::size_t aHeight,
		std::size_t aAt,
		std::size_t aLeft,
		std::size_t aRight) {
		for (std::size_t row = aTop; row < aTop + aHeight; ++row) {
			const auto begin = myCells.at(row).begin() + static_cast<std::ptrdiff_t>(aAt);
			std::rotate(
				begin,
				begin + static_cast<std::ptrdiff_t>(aLeft),
				begin + static_cast<std::ptrdiff_t>(aLeft + aRight));
			for (std::size_t i = aAt; i < aAt + aLeft + aRight; ++i) {
				if (myCells.at(row).at(i) != theNone) {
					myX.at(myCells.at(row).at(i)) = static_cast<double>(i);
				}
			}
		}
	}

	const Graph* myGraph;
	std::vector<double> myX;
	std::vector<std::vector<std::size_t>> myCells;
	std::size_t myWidth = 0;
	std::vector<std::size_t> myLines;
};

// What the rounds minimize, after the spacing; the crossings decide between equal ones.
std::pair<double, int>
PrivQuality(const Graph& aGraph, const Order& aOrder, double aPitch) {
	const std::vector<double> columns = PrivSpaced(aGraph, aOrder, aPitch);
	double length = 0;
	for (const FamilyLine& line : aGraph.familyLines) {
		length +=
			PrivLength(line, columns) + (thePartnerWeight * PrivPartnerDistance(line, columns));
	}
	int crossings = 0;
	for (std::size_t section = 0; section < aGraph.sectionLines.size(); ++section) {
		crossings += PrivSectionCrossings(aGraph, section, columns);
	}
	return {length, crossings};
}

} // namespace

std::optional<Order>
MakeOrder(const Graph& aGraph, const std::function<bool()>& aIsCancelled) {
	const double pitch = PrivPitch(aGraph);
	Order best = PrivRelaxed(aGraph, pitch);
	std::pair<double, int> bestQuality = {std::numeric_limits<double>::max(), 0};
	// The spacing moves the entries to other columns, where other swaps are better.
	for (int round = 0; round < theRounds; ++round) {
		Swapping swapping(aGraph, best, pitch);
		if (!swapping.Run(aIsCancelled)) {
			return std::nullopt;
		}
		Order order = swapping.Result();
		const std::pair<double, int> quality = PrivQuality(aGraph, order, pitch);
		if (quality >= bestQuality) {
			break;
		}
		bestQuality = quality;
		best = std::move(order);
	}
	return best;
}

} // namespace family_tree_layout
