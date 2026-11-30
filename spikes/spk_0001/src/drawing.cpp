#include "drawing.hpp"

#include "spacing.hpp"

#include <QFontMetricsF>
#include <QGraphicsEllipseItem>
#include <QGraphicsPathItem>
#include <QGraphicsSimpleTextItem>
#include <QPainterPath>

#include <algorithm>
#include <cmath>
#include <functional>
#include <numeric>

namespace {

constexpr double theCardHeight = 40;
constexpr double theTrack = 14;
constexpr double theMargin = 16; // between the boxes and the first family line
constexpr double thePortStep = 9;

bool
PrivInside(const std::pair<double, double>& aSpan, double aX) {
	return aSpan.first < aX - 1e-6 && aX + 1e-6 < aSpan.second;
}

double
PrivMiddle(const Net& aNet, const std::vector<double>& aX, int aWithout) {
	double sum = 0;
	int count = 0;
	for (const std::vector<int>* members : {&aNet.upper, &aNet.lower}) {
		for (int node : *members) {
			if (node != aWithout) {
				sum += aX[node];
				++count;
			}
		}
	}
	return count > 0 ? sum / count : aX[aWithout];
}

// Whether a net has the node of a line of another one as a member on the same side.
bool
PrivJoins(const Graph& aGraph, int aNet, const Line& aLine) {
	const Node& node = aGraph.nodes[aLine.node];
	const std::vector<int>& nets = aLine.fromAbove ? node.netsBelow : node.netsAbove;
	return std::find(nets.begin(), nets.end(), aNet) != nets.end();
}

// Moves lines of different Families that would lie on each other apart, within their boxes.
void
PrivSeparate(const Graph& aGraph, Route& aRoute) {
	constexpr double theStep = 5;
	constexpr int thePasses = 40;
	bool again = true;
	for (int pass = 0; pass < thePasses && again; ++pass) {
		again = false;
		for (Line& a : aRoute.lines) {
			for (Line& b : aRoute.lines) {
				if (a.net == b.net || aGraph.nets[a.net].section != aGraph.nets[b.net].section
					|| a.x > b.x || b.x - a.x >= theStep - 1e-6
					|| (a.x == b.x && a.net > b.net)) {
					continue;
				}
				if (aRoute.shared && a.node == b.node) {
					continue;
				}
				const auto room = [&](const Line& aLine, double aX) {
					const double half = aGraph.nodes[aLine.node].width / 2 - 4;
					return std::abs(aX - aRoute.x[aLine.node]) <= half;
				};
				const auto move = [&](Line& aLine, double aX) {
					for (Line& line : aRoute.lines) {
						// A connection is one line from above to below.
						if (&line == &aLine
							|| (line.node == aLine.node && aGraph.nodes[line.node].IsConnection())
							|| (aRoute.shared && line.node == aLine.node
								&& line.fromAbove == aLine.fromAbove)) {
							line.x = aX;
						}
					}
					again = true;
				};
				++aRoute.separated;
				if (room(b, a.x + theStep)) {
					move(b, a.x + theStep);
				} else if (room(a, b.x - theStep)) {
					move(a, b.x - theStep);
				}
			}
		}
	}
}

// The rows of the family lines of a section: few crossings, then few tracks.
void
PrivTracks(const Graph& aGraph, int aSection, Route& aRoute) {
	std::vector<int> nets = aGraph.sectionNets[aSection];
	const int count = static_cast<int>(nets.size());
	std::vector<std::vector<int>> cost(count, std::vector<int>(count, 0)); // [above][below]
	const auto spanOf = [&](int i) { return aRoute.spanOf[nets[i]]; };
	const auto apart = [&](int i, int j) {
		constexpr double theSpace = 60; // else they look joined
		return spanOf(i).second + theSpace < spanOf(j).first
			|| spanOf(j).second + theSpace < spanOf(i).first;
	};
	for (const Line& line : aRoute.lines) {
		const auto found = std::find(nets.begin(), nets.end(), line.net);
		if (found == nets.end()) {
			continue;
		}
		const int own = static_cast<int>(found - nets.begin());
		for (int other = 0; other < count; ++other) {
			if (other == own || !PrivInside(spanOf(other), line.x)
				|| (aRoute.shared && PrivJoins(aGraph, nets[other], line))) {
				continue;
			}
			++(line.fromAbove ? cost[other][own] : cost[own][other]);
		}
	}
	std::vector<int> order(count);
	std::iota(order.begin(), order.end(), 0);
	std::sort(order.begin(), order.end(), [&](int i, int j) {
		return spanOf(i).second - spanOf(i).first < spanOf(j).second - spanOf(j).first;
	});
	for (bool better = true; better;) {
		better = false;
		for (int from = 0; from < count; ++from) {
			// The best place for one family line.
			int change = 0;
			int best = 0;
			int bestAt = from;
			for (int at = from - 1; at >= 0; --at) {
				change += cost[order[from]][order[at]] - cost[order[at]][order[from]];
				if (change < best) {
					best = change;
					bestAt = at;
				}
			}
			change = 0;
			for (int at = from + 1; at < count; ++at) {
				change += cost[order[at]][order[from]] - cost[order[from]][order[at]];
				if (change < best) {
					best = change;
					bestAt = at;
				}
			}
			if (bestAt != from) {
				const int moved = order[from];
				order.erase(order.begin() + from);
				order.insert(order.begin() + bestAt, moved);
				better = true;
			}
		}
	}
	constexpr int theLargestSearch = 16;
	if (count > 1 && count <= theLargestSearch) {
		// The best order, by the best order of every set of upper family lines.
		std::vector<int> bestOf(std::size_t{1} << static_cast<unsigned>(count), 1000000);
		bestOf[0] = 0;
		for (unsigned set = 0; set < bestOf.size(); ++set) {
			for (int next = 0; next < count; ++next) {
				if ((set >> static_cast<unsigned>(next) & 1U) != 0) {
					continue;
				}
				int sum = bestOf[set];
				for (int above = 0; above < count; ++above) {
					if ((set >> static_cast<unsigned>(above) & 1U) != 0) {
						sum += cost[above][next];
					}
				}
				int& entry = bestOf[set | 1U << static_cast<unsigned>(next)];
				entry = std::min(entry, sum);
			}
		}
		++aRoute.tracksSearched;
		aRoute.tracksBest += bestOf.back();
		for (int i = 0; i < count; ++i) {
			for (int j = i + 1; j < count; ++j) {
				aRoute.tracksFound += cost[order[i]][order[j]];
			}
		}
	}
	int tracks = 0;
	std::vector<int> track(count, 0);
	for (int i = 0; i < count; ++i) {
		for (int j = 0; j < i; ++j) {
			if (!apart(order[i], order[j])) {
				track[order[i]] = std::max(track[order[i]], track[order[j]] + 1);
			}
		}
		tracks = std::max(tracks, track[order[i]] + 1);
		aRoute.trackOf[nets[order[i]]] = track[order[i]];
	}
	aRoute.trackCount[aSection] = tracks;
}

} // namespace

PortStyle&
Ports() {
	static PortStyle thePorts = PortStyle::Halves;
	return thePorts;
}

Route
MakeRoute(const Graph& aGraph, const Order& aOrder, bool aShared) {
	Route route;
	route.shared = aShared;
	route.x = Space(aGraph, aOrder);
	route.trackOf.assign(aGraph.nets.size(), 0);
	route.trackCount.assign(aGraph.rows.size(), 0);
	route.spanOf.assign(aGraph.nets.size(), {1e18, -1e18});
	for (int n = 0; n < static_cast<int>(aGraph.nodes.size()); ++n) {
		const Node& node = aGraph.nodes[n];
		if (Ports() != PortStyle::Halves && !node.IsConnection() && !aShared) {
			// Places every 20 pixels from the center, on each side by where the family lines lie;
			// interlaced, the top ones 5 pixels to the right and the bottom ones 5 to the left.
			constexpr double thePlace = 20;
			const double shift = Ports() == PortStyle::Interlaced ? 5 : 0;
			for (bool fromAbove : {true, false}) {
				std::vector<int> nets = fromAbove ? node.netsBelow : node.netsAbove;
				std::stable_sort(nets.begin(), nets.end(), [&](int a, int b) {
					return PrivMiddle(aGraph.nets[a], route.x, n)
						< PrivMiddle(aGraph.nets[b], route.x, n);
				});
				const double first = -thePlace * static_cast<double>(nets.size() - 1) / 2;
				for (std::size_t i = 0; i < nets.size(); ++i) {
					const double x = route.x[n] + first + thePlace * static_cast<double>(i)
						+ (fromAbove ? -shift : shift);
					route.lines.push_back({nets[i], x, fromAbove, n});
				}
			}
			continue;
		}
		for (bool fromAbove : {true, false}) {
			std::vector<int> nets = fromAbove ? node.netsBelow : node.netsAbove;
			std::stable_sort(nets.begin(), nets.end(), [&](int a, int b) {
				return PrivMiddle(aGraph.nets[a], route.x, n) < PrivMiddle(aGraph.nets[b], route.x, n);
			});
			for (std::size_t i = 0; i < nets.size(); ++i) {
				double offset = 0;
				if (!node.IsConnection() && aShared) {
					offset = fromAbove ? -thePort : thePort;
				} else if (!node.IsConnection()) {
					offset = fromAbove
						? -thePort - thePortStep * static_cast<double>(nets.size() - 1 - i)
						: thePort + thePortStep * static_cast<double>(i);
				}
				const double x = route.x[n] + offset;
				route.lines.push_back({nets[i], x, fromAbove, n});
			}
		}
	}
	PrivSeparate(aGraph, route);
	for (const Line& line : route.lines) {
		auto& span = route.spanOf[line.net];
		span.first = std::min(span.first, line.x);
		span.second = std::max(span.second, line.x);
	}
	for (int section = 0; section < static_cast<int>(aGraph.rows.size()); ++section) {
		PrivTracks(aGraph, section, route);
	}
	for (const Line& line : route.lines) {
		const Net& own = aGraph.nets[line.net];
		for (int other : aGraph.sectionNets[own.section]) {
			const int track = route.trackOf[other];
			const bool passes = line.fromAbove ? track < route.trackOf[line.net]
											   : track > route.trackOf[line.net];
			if (other != line.net && passes && PrivInside(route.spanOf[other], line.x)
				&& !(aShared && PrivJoins(aGraph, other, line))) {
				route.crossings.push_back({line.x, {own.section, track}});
			}
		}
	}
	return route;
}

static std::vector<double>
PrivRowTops(const Route& aRoute) {
	std::vector<double> tops;
	double y = 0;
	for (int tracks : aRoute.trackCount) {
		tops.push_back(y);
		y += theCardHeight + 2 * theMargin + theTrack * std::max(0, tracks - 1);
	}
	return tops;
}

// The pairs of Partners that no order puts next to each other: what is left of the largest set of
// pairs that form chains.
static int
PrivUnavoidable(const Graph& aGraph) {
	std::vector<bool> used(aGraph.partners.size(), false);
	int unavoidable = 0;
	for (std::size_t first = 0; first < used.size(); ++first) {
		if (used[first]) {
			continue;
		}
		// The pairs connected with this one.
		std::vector<std::pair<int, int>> pairs = {aGraph.partners[first]};
		used[first] = true;
		for (std::size_t at = 0; at < pairs.size(); ++at) {
			for (std::size_t i = 0; i < used.size(); ++i) {
				const auto& [a, b] = aGraph.partners[i];
				const auto& [c, d] = pairs[at];
				if (!used[i] && (a == c || a == d || b == c || b == d)) {
					used[i] = true;
					pairs.push_back(aGraph.partners[i]);
				}
			}
		}
		int best = 0;
		std::map<int, std::vector<int>> chains; // neighbours chosen
		const std::function<void(std::size_t, int)> search = [&](std::size_t aAt, int aChosen) {
			best = std::max(best, aChosen);
			if (aAt == pairs.size() || aChosen + static_cast<int>(pairs.size() - aAt) <= best) {
				return;
			}
			const auto [a, b] = pairs[aAt];
			bool closes = false; // a ring
			for (int from = -1, at = a; !closes;) {
				int next = -1;
				for (int n : chains[at]) {
					if (n != from) {
						next = n;
					}
				}
				if (from < 0 && chains[a].size() == 2) {
					break; // a has both sides taken
				}
				if (next < 0) {
					break;
				}
				from = at;
				at = next;
				closes = at == b;
			}
			if (chains[a].size() < 2 && chains[b].size() < 2 && !closes) {
				chains[a].push_back(b);
				chains[b].push_back(a);
				search(aAt + 1, aChosen + 1);
				chains[a].pop_back();
				chains[b].pop_back();
			}
			search(aAt + 1, aChosen);
		};
		search(0, 0);
		unavoidable += static_cast<int>(pairs.size()) - best;
	}
	return unavoidable;
}

Measures
Measure(const Graph& aGraph, const Order& aOrder, const Route& aRoute) {
	Measures measures;
	double left = 1e18;
	double right = -1e18;
	for (std::size_t n = 0; n < aGraph.nodes.size(); ++n) {
		left = std::min(left, aRoute.x[n] - aGraph.nodes[n].width / 2);
		right = std::max(right, aRoute.x[n] + aGraph.nodes[n].width / 2);
	}
	measures.width = right - left;
	measures.height = PrivRowTops(aRoute).back() + theCardHeight;
	for (const Net& net : aGraph.nets) {
		double first = 1e18;
		double last = -1e18;
		for (const std::vector<int>* members : {&net.upper, &net.lower}) {
			for (int node : *members) {
				first = std::min(first, aRoute.x[node]);
				last = std::max(last, aRoute.x[node]);
			}
		}
		measures.length += (last - first) / 156;
	}
	measures.crossingsOfBestTracks = aRoute.tracksBest - aRoute.tracksFound;
	measures.sectionsSearched = aRoute.tracksSearched;
	measures.separated = aRoute.separated;
	measures.crossings = static_cast<int>(aRoute.crossings.size());
	for (std::size_t i = 0; i < aRoute.lines.size(); ++i) {
		for (std::size_t j = i + 1; j < aRoute.lines.size(); ++j) {
			const Line& a = aRoute.lines[i];
			const Line& b = aRoute.lines[j];
			if (a.net == b.net || aGraph.nets[a.net].section != aGraph.nets[b.net].section
				|| std::abs(a.x - b.x) > 3 || (aRoute.shared && a.node == b.node)) {
				continue;
			}
			// They share a height if both come from the same side, or if their ends pass each other.
			const int trackA = aRoute.trackOf[a.net];
			const int trackB = aRoute.trackOf[b.net];
			const bool shares = a.fromAbove == b.fromAbove
				|| (a.fromAbove ? trackA >= trackB : trackB >= trackA);
			measures.overlaps += static_cast<int>(shares);
		}
	}
	std::map<int, int> placeOf;
	for (const std::vector<int>& row : aOrder) {
		for (std::size_t i = 0; i < row.size(); ++i) {
			placeOf[row[i]] = static_cast<int>(i);
		}
	}
	for (const auto& [a, b] : aGraph.partners) {
		++measures.partners;
		measures.partnersApart += static_cast<int>(std::abs(placeOf[a] - placeOf[b]) != 1);
	}
	measures.partnersApart -= PrivUnavoidable(aGraph);
	return measures;
}

void
Draw(const Graph& aGraph, const Route& aRoute, bool aShowCrossings, QGraphicsScene& aScene) {
	aScene.clear();
	aScene.setBackgroundBrush(QColor(250, 250, 250));
	const std::vector<double> tops = PrivRowTops(aRoute);
	double left = 1e18;
	double right = -1e18;
	for (std::size_t n = 0; n < aGraph.nodes.size(); ++n) {
		left = std::min(left, aRoute.x[n] - aGraph.nodes[n].width / 2);
		right = std::max(right, aRoute.x[n] + aGraph.nodes[n].width / 2);
	}
	for (double top : tops) {
		aScene.addRect(
			left - 20, top - 6, right - left + 40, theCardHeight + 12, Qt::NoPen,
			QColor(233, 238, 245));
	}
	const auto color = [](int aFamily) {
		static const std::vector<QColor> theColors = {
			QColor(31, 111, 181), QColor(217, 102, 10), QColor(46, 133, 64), QColor(138, 79, 176),
			QColor(179, 38, 92),  QColor(0, 139, 139),	QColor(140, 100, 20), QColor(90, 100, 115)};
		return theColors[aFamily % theColors.size()];
	};
	const auto trackY = [&](int aSection, int aTrack) {
		return tops[aSection] + theCardHeight + theMargin + theTrack * aTrack;
	};
	for (std::size_t n = 0; n < aGraph.nets.size(); ++n) {
		const double y = trackY(aGraph.nets[n].section, aRoute.trackOf[n]);
		aScene.addLine(
			aRoute.spanOf[n].first, y, aRoute.spanOf[n].second, y,
			QPen(color(aGraph.nets[n].family), 2.4));
	}
	for (int pass = 0; pass < 2; ++pass) {
		for (const Line& line : aRoute.lines) {
			const Net& net = aGraph.nets[line.net];
			const double y = trackY(net.section, aRoute.trackOf[line.net]);
			const double end =
				line.fromAbove ? tops[net.section] + theCardHeight : tops[net.section + 1];
			if (pass == 0) {
				// A line that crosses another interrupts it.
				const double inner = y + (line.fromAbove ? -4 : 4);
				const double outer = end + (line.fromAbove ? 4 : -4);
				aScene.addLine(line.x, inner, line.x, outer, QPen(QColor(250, 250, 250), 7, Qt::SolidLine, Qt::FlatCap));
				continue;
			}
			const Node& own = aGraph.nodes[line.node];
			const bool several = (line.fromAbove ? own.netsBelow : own.netsAbove).size() > 1;
			aScene.addLine(
				line.x, y, line.x, end,
				QPen(aRoute.shared && several ? QColor(60, 60, 60) : color(net.family), 2.4));
			const bool bends = net.upper.size() + net.lower.size() == 2
				&& !(aRoute.shared && several);
			if (!bends) {
				aScene.addEllipse(line.x - 4, y - 4, 8, 8, Qt::NoPen, color(net.family));
			}
		}
	}
	for (std::size_t n = 0; n < aGraph.nodes.size(); ++n) {
		const Node& node = aGraph.nodes[n];
		const double x = aRoute.x[n];
		const double y = tops[node.row];
		if (node.IsConnection()) {
			// Its lines may have been moved apart from others.
			const auto line = std::find_if(aRoute.lines.begin(), aRoute.lines.end(), [&](const Line& aLine) {
				return aLine.node == static_cast<int>(n);
			});
			aScene.addLine(line->x, y, line->x, y + theCardHeight, QPen(color(node.family), 2.4));
			continue;
		}
		const bool selected = node.person == aGraph.tree.selected;
		QPainterPath path;
		path.addRoundedRect(x - node.width / 2, y, node.width, theCardHeight, 6, 6);
		QGraphicsPathItem* box = aScene.addPath(
			path, QPen(QColor(60, 60, 60), selected ? 3 : 1.4),
			selected ? QColor(255, 230, 130) : QColor(Qt::white));
		box->setData(0, QVariant::fromValue<qlonglong>(node.person));
		QFont font("DejaVu Sans");
		font.setPixelSize(13);
		const QString text = QFontMetricsF(font).elidedText(
			QString::fromStdString(aGraph.tree.names.at(node.person)), Qt::ElideRight,
			node.width - 10);
		QGraphicsSimpleTextItem* label = aScene.addSimpleText(text, font);
		label->setPos(
			x - label->boundingRect().width() / 2,
			y + (theCardHeight - label->boundingRect().height()) / 2);
		label->setData(0, QVariant::fromValue<qlonglong>(node.person));
	}
	if (aShowCrossings) {
		for (const auto& [x, place] : aRoute.crossings) {
			const double y = trackY(place.first, place.second);
			aScene.addEllipse(x - 7, y - 7, 14, 14, QPen(QColor(208, 2, 27), 1.6));
		}
	}
	aScene.setSceneRect(aScene.itemsBoundingRect().adjusted(-20, -20, 20, 20));
}
