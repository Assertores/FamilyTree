#include "lines.hpp"

#include "family_tree_layout.hpp"
#include "graph.hpp"

#include <QLineF>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

namespace family_tree_layout {

namespace {

// Between the points where the lines leave one side of a box.
constexpr double thePortStep = 20;
// Between the outline of a box and the outermost line that leaves it.
constexpr double thePortInset = 4;
// Closer than this, vertical lines of different Families are moved apart.
constexpr double theApart = 5;
// The passes of moving lines apart; the spike never needed more than a few.
constexpr int theSeparatingPasses = 40;
// Family lines closer than this get heights of their own, else they look joined.
constexpr double theTrackSpace = 60;
// Between the boxes and the nearest family line, above and below.
constexpr double theSectionMargin = 16;
// Between the family lines of a section.
constexpr double theTrackStep = 14;
// Lengths that differ less are the same.
constexpr double theSame = 1e-6;

// A vertical line that leaves an entry downwards to its family line, or arrives at it from above.
struct Stub {
	std::size_t line = 0;
	double x = 0;
	bool isFromAbove = false;
	std::size_t entry = 0;
};

struct Lines {
	std::vector<Stub> stubs;
	// Of the family lines.
	std::vector<std::pair<double, double>> spans;
	std::vector<std::size_t> tracks;
	// Of the sections.
	std::vector<std::size_t> trackCounts;
};

// The middle of the other members of a family line, which the line of aWithout leans towards.
double
PrivMiddle(const FamilyLine& aLine, const std::vector<double>& aCenters, std::size_t aWithout) {
	double sum = 0;
	double count = 0;
	for (const std::vector<std::size_t>* members : {&aLine.upper, &aLine.lower}) {
		for (const std::size_t entry : *members) {
			if (entry != aWithout) {
				sum += aCenters.at(entry);
				count += 1;
			}
		}
	}
	return count > 0 ? sum / count : aCenters.at(aWithout);
}

// One line per family line on each side of an entry, spread around its center, ordered by where
// their family lines lie; a family connector is one line through its row.
void
PrivAddStubs(
	const Graph& aGraph,
	const std::vector<double>& aCenters,
	std::size_t aEntry,
	Lines& aLines) {
	const Entry& entry = aGraph.entries.at(aEntry);
	for (const bool isFromAbove : {true, false}) {
		std::vector<std::size_t> lines = isFromAbove ? entry.linesBelow : entry.linesAbove;
		std::stable_sort(lines.begin(), lines.end(), [&](std::size_t aOne, std::size_t aOther) {
			return PrivMiddle(aGraph.familyLines.at(aOne), aCenters, aEntry)
				   < PrivMiddle(aGraph.familyLines.at(aOther), aCenters, aEntry);
		});
		const double gaps = static_cast<double>(std::max<std::size_t>(lines.size(), 1) - 1);
		const double room = std::max(0.0, entry.width - (2 * thePortInset));
		const double step =
			entry.IsConnector() || gaps == 0 ? 0 : std::min(thePortStep, room / gaps);
		const double first = aCenters.at(aEntry) - (step * gaps / 2);
		for (std::size_t i = 0; i < lines.size(); ++i) {
			aLines.stubs.push_back(
				{lines.at(i), first + (step * static_cast<double>(i)), isFromAbove, aEntry});
		}
	}
}

// Moves aStub to aPosition, and with it every line of its family connector, which is one line.
void
PrivMove(const Graph& aGraph, Lines& aLines, const Stub& aStub, double aPosition) {
	const bool isConnector = aGraph.entries.at(aStub.entry).IsConnector();
	for (Stub& stub : aLines.stubs) {
		if (&stub == &aStub || (isConnector && stub.entry == aStub.entry)) {
			stub.x = aPosition;
		}
	}
}

// Whether aStub can move to aPosition within its entry.
bool
PrivHasRoom(
	const Graph& aGraph,
	const std::vector<double>& aCenters,
	const Stub& aStub,
	double aPosition) {
	const double half = (aGraph.entries.at(aStub.entry).width / 2) - thePortInset;
	return std::abs(aPosition - aCenters.at(aStub.entry)) <= half;
}

bool
PrivAreClose(const Graph& aGraph, const Stub& aLeft, const Stub& aRight) {
	const FamilyLine& left = aGraph.familyLines.at(aLeft.line);
	const FamilyLine& right = aGraph.familyLines.at(aRight.line);
	if (left.family == right.family || left.section != right.section) {
		return false;
	}
	if (aLeft.x > aRight.x || aRight.x - aLeft.x >= theApart - theSame) {
		return false;
	}
	return aLeft.x != aRight.x || aLeft.line < aRight.line;
}

// Moves vertical lines of different Families that would lie on each other apart, within their
// entries.
void
PrivSeparate(const Graph& aGraph, const std::vector<double>& aCenters, Lines& aLines) {
	bool again = true;
	for (int pass = 0; pass < theSeparatingPasses && again; ++pass) {
		again = false;
		for (const Stub& left : aLines.stubs) {
			for (const Stub& right : aLines.stubs) {
				if (!PrivAreClose(aGraph, left, right)) {
					continue;
				}
				if (PrivHasRoom(aGraph, aCenters, right, left.x + theApart)) {
					PrivMove(aGraph, aLines, right, left.x + theApart);
					again = true;
				} else if (PrivHasRoom(aGraph, aCenters, left, right.x - theApart)) {
					PrivMove(aGraph, aLines, left, right.x - theApart);
					again = true;
				}
			}
		}
	}
}

bool
PrivInside(const std::pair<double, double>& aSpan, double aPosition) {
	return aSpan.first < aPosition - theSame && aPosition + theSame < aSpan.second;
}

// How many vertical lines cross, for every pair of family lines of a section, if the first one lies
// above the second.
std::vector<std::vector<int>>
PrivCosts(const Graph& aGraph, std::size_t aSection, const Lines& aLines) {
	const std::vector<std::size_t>& lines = aGraph.sectionLines.at(aSection);
	std::vector<std::vector<int>> cost(lines.size(), std::vector<int>(lines.size(), 0));
	for (const Stub& stub : aLines.stubs) {
		const auto found = std::find(lines.begin(), lines.end(), stub.line);
		if (found == lines.end()) {
			continue;
		}
		const auto own = static_cast<std::size_t>(found - lines.begin());
		for (std::size_t other = 0; other < lines.size(); ++other) {
			if (other == own || !PrivInside(aLines.spans.at(lines.at(other)), stub.x)) {
				continue;
			}
			// A line from above crosses the family lines above its own one.
			++(stub.isFromAbove ? cost.at(other).at(own) : cost.at(own).at(other));
		}
	}
	return cost;
}

// From top to bottom: one family line at a time moves to the place where it crosses fewest
// vertical lines, until none moves.
std::vector<std::size_t>
PrivSift(
	const std::vector<std::vector<int>>& aCost,
	const std::vector<std::pair<double, double>>& aSpans) {
	std::vector<std::size_t> order(aCost.size());
	std::iota(order.begin(), order.end(), 0);
	// The short ones first, as they have the fewest crossings above the long ones.
	std::stable_sort(order.begin(), order.end(), [&](std::size_t aOne, std::size_t aOther) {
		return aSpans.at(aOne).second - aSpans.at(aOne).first
			   < aSpans.at(aOther).second - aSpans.at(aOther).first;
	});
	// Ends, as every move lowers the crossings, which cannot go below 0.
	for (bool isBetter = true; isBetter;) {
		isBetter = false;
		for (std::size_t from = 0; from < order.size(); ++from) {
			int change = 0;
			int best = 0;
			std::size_t bestAt = from;
			for (std::size_t at = from; at-- > 0;) {
				change += aCost.at(order.at(from)).at(order.at(at))
						  - aCost.at(order.at(at)).at(order.at(from));
				if (change < best) {
					best = change;
					bestAt = at;
				}
			}
			change = 0;
			for (std::size_t at = from + 1; at < order.size(); ++at) {
				change += aCost.at(order.at(at)).at(order.at(from))
						  - aCost.at(order.at(from)).at(order.at(at));
				if (change < best) {
					best = change;
					bestAt = at;
				}
			}
			if (bestAt != from) {
				const std::size_t moved = order.at(from);
				order.erase(order.begin() + static_cast<std::ptrdiff_t>(from));
				order.insert(order.begin() + static_cast<std::ptrdiff_t>(bestAt), moved);
				isBetter = true;
			}
		}
	}
	return order;
}

// The heights of the family lines of a section; lines far apart share one.
void
PrivAssignTracks(const Graph& aGraph, std::size_t aSection, Lines& aLines) {
	const std::vector<std::size_t>& lines = aGraph.sectionLines.at(aSection);
	std::vector<std::pair<double, double>> spans;
	spans.reserve(lines.size());
	for (const std::size_t line : lines) {
		spans.push_back(aLines.spans.at(line));
	}
	const std::vector<std::size_t> order = PrivSift(PrivCosts(aGraph, aSection, aLines), spans);
	const auto isApart = [&spans](std::size_t aOne, std::size_t aOther) {
		return spans.at(aOne).second + theTrackSpace < spans.at(aOther).first
			   || spans.at(aOther).second + theTrackSpace < spans.at(aOne).first;
	};
	std::vector<std::size_t> track(lines.size(), 0);
	std::size_t count = 0;
	for (std::size_t i = 0; i < order.size(); ++i) {
		for (std::size_t j = 0; j < i; ++j) {
			if (!isApart(order.at(i), order.at(j))) {
				track.at(order.at(i)) = std::max(track.at(order.at(i)), track.at(order.at(j)) + 1);
			}
		}
		count = std::max(count, track.at(order.at(i)) + 1);
		aLines.tracks.at(lines.at(order.at(i))) = track.at(order.at(i));
	}
	aLines.trackCounts.at(aSection) = count;
}

Lines
PrivRoute(const Graph& aGraph, const std::vector<double>& aCenters) {
	Lines lines;
	for (std::size_t entry = 0; entry < aGraph.entries.size(); ++entry) {
		PrivAddStubs(aGraph, aCenters, entry, lines);
	}
	PrivSeparate(aGraph, aCenters, lines);
	lines.spans.assign(
		aGraph.familyLines.size(),
		{std::numeric_limits<double>::max(), std::numeric_limits<double>::lowest()});
	for (const Stub& stub : lines.stubs) {
		auto& span = lines.spans.at(stub.line);
		span.first = std::min(span.first, stub.x);
		span.second = std::max(span.second, stub.x);
	}
	lines.tracks.assign(aGraph.familyLines.size(), 0);
	lines.trackCounts.assign(aGraph.rows.size(), 0);
	for (std::size_t section = 0; section < aGraph.rows.size(); ++section) {
		PrivAssignTracks(aGraph, section, lines);
	}
	return lines;
}

// The heights of the rows and the sections, from the top.
struct Heights {
	std::vector<double> rowTops;
	std::vector<double> rowHeights;
	std::vector<double> sectionTops;
	double total = 0;

	[[nodiscard]] double TrackY(std::size_t aSection, std::size_t aTrack) const {
		return sectionTops.at(aSection) + theSectionMargin
			   + (theTrackStep * static_cast<double>(aTrack));
	}
};

Heights
PrivHeights(const Graph& aGraph, const Lines& aLines) {
	// A row that only family connectors pass is as high as the lowest box.
	double lowest = std::numeric_limits<double>::max();
	for (const Entry& entry : aGraph.entries) {
		if (!entry.IsConnector()) {
			lowest = std::min(lowest, entry.height);
		}
	}
	Heights heights;
	double top = 0;
	for (std::size_t row = 0; row < aGraph.rows.size(); ++row) {
		double height = 0;
		bool hasBox = false;
		for (const std::size_t entry : aGraph.rows.at(row)) {
			if (!aGraph.entries.at(entry).IsConnector()) {
				height = std::max(height, aGraph.entries.at(entry).height);
				hasBox = true;
			}
		}
		height = hasBox ? height : lowest;
		heights.rowTops.push_back(top);
		heights.rowHeights.push_back(height);
		top += height;
		heights.sectionTops.push_back(top);
		if (row + 1 < aGraph.rows.size()) {
			const double tracks =
				static_cast<double>(std::max<std::size_t>(aLines.trackCounts.at(row), 1) - 1);
			top += (2 * theSectionMargin) + (theTrackStep * tracks);
		}
	}
	heights.total = top;
	return heights;
}

// The bottom of an entry, where its lines leave downwards.
double
PrivBottom(const Graph& aGraph, const Heights& aHeights, std::size_t aEntry) {
	const Entry& entry = aGraph.entries.at(aEntry);
	const double height = entry.IsConnector() ? aHeights.rowHeights.at(entry.row) : entry.height;
	return aHeights.rowTops.at(entry.row) + height;
}

void
PrivAddLines(
	const Graph& aGraph,
	const Lines& aLines,
	const Heights& aHeights,
	FamilyTreeLayout& aLayout) {
	for (std::size_t line = 0; line < aGraph.familyLines.size(); ++line) {
		const FamilyLine& familyLine = aGraph.familyLines.at(line);
		const double trackY = aHeights.TrackY(familyLine.section, aLines.tracks.at(line));
		const auto& [left, right] = aLines.spans.at(line);
		if (right - left > theSame) {
			aLayout.lines.push_back({familyLine.family, QLineF(left, trackY, right, trackY)});
		}
	}
	for (const Stub& stub : aLines.stubs) {
		const FamilyLine& familyLine = aGraph.familyLines.at(stub.line);
		const double trackY = aHeights.TrackY(familyLine.section, aLines.tracks.at(stub.line));
		const double end = stub.isFromAbove
							   ? PrivBottom(aGraph, aHeights, stub.entry)
							   : aHeights.rowTops.at(aGraph.entries.at(stub.entry).row);
		aLayout.lines.push_back({familyLine.family, QLineF(stub.x, end, stub.x, trackY)});
		// Two members are joined by a bend, not by a line that others join.
		if (familyLine.upper.size() + familyLine.lower.size() > 2) {
			aLayout.dots.push_back({familyLine.family, QPointF(stub.x, trackY)});
		}
	}
	for (const Entry& entry : aGraph.entries) {
		if (!entry.IsConnector()) {
			continue;
		}
		// Every line of a family connector lies on the same place.
		const auto stub =
			std::find_if(aLines.stubs.begin(), aLines.stubs.end(), [&](const Stub& aStub) {
				return &aGraph.entries.at(aStub.entry) == &entry;
			});
		const double top = aHeights.rowTops.at(entry.row);
		aLayout.lines.push_back(
			{entry.family, QLineF(stub->x, top, stub->x, top + aHeights.rowHeights.at(entry.row))});
	}
}

// Moves everything so that it starts at the origin.
void
PrivMoveToOrigin(
	const Graph& aGraph,
	const std::vector<double>& aCenters,
	double aHeight,
	FamilyTreeLayout& aLayout) {
	double left = std::numeric_limits<double>::max();
	double right = std::numeric_limits<double>::lowest();
	for (std::size_t entry = 0; entry < aGraph.entries.size(); ++entry) {
		left = std::min(left, aCenters.at(entry) - (aGraph.entries.at(entry).width / 2));
		right = std::max(right, aCenters.at(entry) + (aGraph.entries.at(entry).width / 2));
	}
	const QPointF offset(-left, 0);
	for (FamilyTreeLayout::Box& box : aLayout.boxes) {
		box.rectangle.translate(offset);
	}
	for (FamilyTreeLayout::Line& line : aLayout.lines) {
		line.line.translate(offset);
	}
	for (FamilyTreeLayout::Dot& dot : aLayout.dots) {
		dot.center += offset;
	}
	aLayout.size = QSizeF(right - left, aHeight);
}

} // namespace

FamilyTreeLayout
Draw(const FamilyTreeInput& aTree, const Graph& aGraph, const std::vector<double>& aCenters) {
	const Lines lines = PrivRoute(aGraph, aCenters);
	const Heights heights = PrivHeights(aGraph, lines);
	FamilyTreeLayout layout;
	for (std::size_t entry = 0; entry < aGraph.entries.size(); ++entry) {
		const Entry& one = aGraph.entries.at(entry);
		if (one.IsConnector()) {
			continue;
		}
		const QPointF topLeft(aCenters.at(entry) - (one.width / 2), heights.rowTops.at(one.row));
		const FamilyTreeBox& box = aTree.persons.at(one.person);
		layout.boxes.push_back({box.person, QRectF(topLeft, box.size)});
	}
	PrivAddLines(aGraph, lines, heights, layout);
	PrivMoveToOrigin(aGraph, aCenters, heights.total, layout);
	return layout;
}

} // namespace family_tree_layout
