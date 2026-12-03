// Unit tests of the layout of the Family Tree (docs/decisions/adr_0047.md): what the drawing of
// docs/decisions/adr_0044.md guarantees, on made-up Family Trees.

#include "family_tree_layout_tests.hpp"

#include <check.hpp>
#include <family_tree_layout.hpp>
#include <person.hpp>

#include <QLineF>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <utility>
#include <vector>

namespace {

constexpr double theTolerance = 0.01;

const QSizeF theBoxSize(120, 40);

// A Family Tree of Persons with equal boxes; aGenerations by Person Id.
FamilyTreeInput
Tree(const std::vector<Family>& aFamilies, const std::map<PersonId, int>& aGenerations) {
	FamilyTreeInput tree;
	tree.families = aFamilies;
	for (const auto& [person, generation] : aGenerations) {
		tree.persons.push_back({person, generation, theBoxSize});
	}
	return tree;
}

FamilyTreeLayout
LayOut(const FamilyTreeInput& aTree) {
	const std::optional<FamilyTreeLayout> layout = LayOutFamilyTree(aTree, [] { return false; });
	return layout.value_or(FamilyTreeLayout());
}

std::map<PersonId, QRectF>
Boxes(const FamilyTreeLayout& aLayout) {
	std::map<PersonId, QRectF> boxes;
	for (const FamilyTreeLayout::Box& box : aLayout.boxes) {
		boxes[box.person] = box.rectangle;
	}
	return boxes;
}

bool
IsVertical(const QLineF& aLine) {
	return std::abs(aLine.dx()) < theTolerance;
}

bool
IsHorizontal(const QLineF& aLine) {
	return std::abs(aLine.dy()) < theTolerance;
}

// Whether aPoint lies on aLine, which is horizontal or vertical.
bool
Touches(const QLineF& aLine, const QPointF& aPoint) {
	const QRectF span = QRectF(aLine.p1(), aLine.p2()).normalized();
	return aPoint.x() > span.left() - theTolerance && aPoint.x() < span.right() + theTolerance
		   && aPoint.y() > span.top() - theTolerance && aPoint.y() < span.bottom() + theTolerance;
}

bool
Touch(const QLineF& aOne, const QLineF& aOther) {
	return Touches(aOne, aOther.p1()) || Touches(aOne, aOther.p2()) || Touches(aOther, aOne.p1())
		   || Touches(aOther, aOne.p2());
}

// Whether a vertical line ends on the top or the bottom edge of a box.
bool
EndsOn(const QLineF& aLine, const QRectF& aBox, bool aOnTop) {
	const double edge = aOnTop ? aBox.top() : aBox.bottom();
	const std::vector<QPointF> ends{aLine.p1(), aLine.p2()};
	return std::any_of(ends.begin(), ends.end(), [&](const QPointF& aEnd) {
		const bool within = aEnd.x() > aBox.left() && aEnd.x() < aBox.right();
		return within && std::abs(aEnd.y() - edge) < theTolerance;
	});
}

// Every Person of every Generation in a row of their own, the higher Generation above.
bool
EveryPersonIsInTheRowOfTheirGeneration(
	const FamilyTreeInput& aTree,
	const FamilyTreeLayout& aLayout) {
	const std::map<PersonId, QRectF> boxes = Boxes(aLayout);
	CHECK(boxes.size(), aTree.persons.size());
	for (const FamilyTreeBox& one : aTree.persons) {
		CHECK(boxes.count(one.person), 1U);
		CHECK(boxes.at(one.person).size() == one.size, true);
		for (const FamilyTreeBox& other : aTree.persons) {
			const QRectF& oneBox = boxes.at(one.person);
			const QRectF& otherBox = boxes.at(other.person);
			if (one.generation == other.generation) {
				CHECK(std::abs(oneBox.top() - otherBox.top()) < theTolerance, true);
			}
			if (one.generation < other.generation) {
				CHECK(oneBox.bottom() < otherBox.top(), true);
			}
		}
	}
	return true;
}

// Whether every line is reached from the first through lines that touch.
bool
AreJoined(const std::vector<QLineF>& aLines) {
	std::vector<bool> reached(aLines.size(), false);
	reached.front() = true;
	for (bool again = true; again;) {
		again = false;
		for (std::size_t i = 0; i < aLines.size(); ++i) {
			for (std::size_t j = 0; j < aLines.size(); ++j) {
				if (reached[i] && !reached[j] && Touch(aLines[i], aLines[j])) {
					reached[j] = true;
					again = true;
				}
			}
		}
	}
	return std::count(reached.begin(), reached.end(), false) == 0;
}

// The lines of each Family join it: from the bottom of every Parent to the top of every Child.
bool
EveryFamilyIsWhole(const FamilyTreeInput& aTree, const FamilyTreeLayout& aLayout) {
	const std::map<PersonId, QRectF> boxes = Boxes(aLayout);
	for (std::size_t family = 0; family < aTree.families.size(); ++family) {
		std::vector<QLineF> lines;
		for (const FamilyTreeLayout::Line& line : aLayout.lines) {
			if (line.family == family) {
				lines.push_back(line.line);
			}
		}
		CHECK(lines.empty(), false);
		CHECK(AreJoined(lines), true);
		const Family& members = aTree.families[family];
		const auto isJoinedTo = [&lines](const QRectF& aBox, bool aOnTop) {
			return std::any_of(lines.begin(), lines.end(), [&](const QLineF& aLine) {
				return IsVertical(aLine) && EndsOn(aLine, aBox, aOnTop);
			});
		};
		for (const PersonId parent : members.parents) {
			CHECK(isJoinedTo(boxes.at(parent), false), true);
		}
		for (const PersonId child : members.children) {
			CHECK(isJoinedTo(boxes.at(child), true), true);
		}
	}
	return true;
}

// The lines of a Family run down through every row between its Parents and its lowest Child.
bool
EveryFamilyPassesEverySection(const FamilyTreeInput& aTree, const FamilyTreeLayout& aLayout) {
	const std::map<PersonId, QRectF> boxes = Boxes(aLayout);
	for (std::size_t family = 0; family < aTree.families.size(); ++family) {
		const Family& members = aTree.families[family];
		const double top = boxes.at(members.parents.front()).bottom();
		double bottom = top;
		for (const PersonId child : members.children) {
			bottom = std::max(bottom, boxes.at(child).top());
		}
		// The heights the vertical lines of the Family cover, joined, leave no gap between them.
		std::vector<std::pair<double, double>> covered;
		for (const FamilyTreeLayout::Line& line : aLayout.lines) {
			if (line.family == family && IsVertical(line.line)) {
				covered.emplace_back(
					std::min(line.line.y1(), line.line.y2()),
					std::max(line.line.y1(), line.line.y2()));
			}
		}
		std::sort(covered.begin(), covered.end());
		double reached = top;
		for (const auto& [from, until] : covered) {
			if (from <= reached + theTolerance) {
				reached = std::max(reached, until);
			}
		}
		CHECK(reached >= bottom - theTolerance, true);
	}
	return true;
}

bool
EveryLineIsStraightAndMissesTheBoxes(const FamilyTreeLayout& aLayout) {
	for (const FamilyTreeLayout::Line& line : aLayout.lines) {
		CHECK(IsVertical(line.line) || IsHorizontal(line.line), true);
		const QRectF span = QRectF(line.line.p1(), line.line.p2()).normalized();
		for (const FamilyTreeLayout::Box& box : aLayout.boxes) {
			// Within the box, not only on its edge.
			const QRectF inside =
				box.rectangle.adjusted(theTolerance, theTolerance, -theTolerance, -theTolerance);
			const bool apart = span.right() < inside.left() || inside.right() < span.left()
							   || span.bottom() < inside.top() || inside.bottom() < span.top();
			CHECK(apart, true);
		}
	}
	return true;
}

bool
NoVerticalLinesOfDifferentFamiliesLieOnEachOther(const FamilyTreeLayout& aLayout) {
	for (const FamilyTreeLayout::Line& one : aLayout.lines) {
		for (const FamilyTreeLayout::Line& other : aLayout.lines) {
			if (one.family == other.family || !IsVertical(one.line) || !IsVertical(other.line)
				|| std::abs(one.line.x1() - other.line.x1()) > 1) {
				continue;
			}
			const QRectF oneSpan = QRectF(one.line.p1(), one.line.p2()).normalized();
			const QRectF otherSpan = QRectF(other.line.p1(), other.line.p2()).normalized();
			const double shared = std::min(oneSpan.bottom(), otherSpan.bottom())
								  - std::max(oneSpan.top(), otherSpan.top());
			CHECK(shared < theTolerance, true);
		}
	}
	return true;
}

bool
EverythingLiesWithinTheSize(const FamilyTreeLayout& aLayout) {
	const QRectF all(QPointF(0, 0), aLayout.size);
	const QRectF within = all.adjusted(-theTolerance, -theTolerance, theTolerance, theTolerance);
	for (const FamilyTreeLayout::Box& box : aLayout.boxes) {
		CHECK(within.contains(box.rectangle), true);
	}
	for (const FamilyTreeLayout::Line& line : aLayout.lines) {
		CHECK(within.contains(line.line.p1()) && within.contains(line.line.p2()), true);
	}
	CHECK(
		std::all_of(
			aLayout.dots.begin(),
			aLayout.dots.end(),
			[&within](const FamilyTreeLayout::Dot& aDot) { return within.contains(aDot.center); }),
		true);
	return true;
}

bool
KeepsEveryGuarantee(const FamilyTreeInput& aTree) {
	const FamilyTreeLayout layout = LayOut(aTree);
	CHECK(EveryPersonIsInTheRowOfTheirGeneration(aTree, layout), true);
	CHECK(EveryFamilyIsWhole(aTree, layout), true);
	CHECK(EveryFamilyPassesEverySection(aTree, layout), true);
	CHECK(EveryLineIsStraightAndMissesTheBoxes(layout), true);
	CHECK(NoVerticalLinesOfDifferentFamiliesLieOnEachOther(layout), true);
	CHECK(EverythingLiesWithinTheSize(layout), true);
	return true;
}

// docs/features/ftr_0004.md#a-person-without-a-family
bool
APersonWithoutFamilyIsOneBox() {
	const FamilyTreeLayout layout = LayOut(Tree({}, {{1, 0}}));
	CHECK(layout.boxes.size(), 1U);
	CHECK(layout.boxes.front().person, 1);
	CHECK(layout.boxes.front().rectangle == QRectF(QPointF(0, 0), theBoxSize), true);
	CHECK(layout.lines.empty(), true);
	CHECK(layout.dots.empty(), true);
	CHECK(layout.size == theBoxSize, true);
	return true;
}

// docs/features/ftr_0004.md#the-closest-family: A = 1, B = 2, C = 3, D = 4, E = 5, F = 6.
bool
TheClosestFamilyIsDrawnInThreeRows() {
	const FamilyTreeInput tree =
		Tree({{{1, 2}, {3, 4}}, {{5, 6}, {1}}}, {{1, 0}, {2, 0}, {3, 1}, {4, 1}, {5, -1}, {6, -1}});
	CHECK(KeepsEveryGuarantee(tree), true);
	const std::map<PersonId, QRectF> boxes = Boxes(LayOut(tree));
	CHECK(boxes.at(5).bottom() < boxes.at(1).top(), true);
	CHECK(boxes.at(1).bottom() < boxes.at(3).top(), true);
	return true;
}

// docs/decisions/adr_0044.md: a dot where a vertical line joins a family line of more than two.
bool
MarksWhereALineJoinsAFamilyLine() {
	const FamilyTreeLayout layout =
		LayOut(Tree({{{1, 2}, {3, 4}}}, {{1, 0}, {2, 0}, {3, 1}, {4, 1}}));
	CHECK(layout.dots.size(), 4U);
	for (const FamilyTreeLayout::Dot& dot : layout.dots) {
		CHECK(dot.family, 0U);
		const bool onLine =
			std::any_of(layout.lines.begin(), layout.lines.end(), [&](const auto& aLine) {
				return IsHorizontal(aLine.line) && Touches(aLine.line, dot.center);
			});
		CHECK(onLine, true);
	}
	return true;
}

// docs/features/ftr_0004.md#a-child-further-down: P = 1, Q = 2, J = 3, R = 4, S = 5, K = 6,
// L = 7. The line from P and Q to J passes the row of S without running through a card.
bool
ALineToAChildFurtherDownPassesTheRowsBetween() {
	const FamilyTreeInput tree = Tree(
		{{{1, 2}, {3}}, {{4}, {5}}, {{5}, {6}}, {{3, 6}, {7}}},
		{{1, -2}, {2, -2}, {3, 0}, {4, -2}, {5, -1}, {6, 0}, {7, 1}});
	CHECK(KeepsEveryGuarantee(tree), true);
	return true;
}

// docs/decisions/adr_0044.md: a Person in several Families, with a line for each.
bool
APersonInSeveralFamiliesHasALineForEach() {
	const FamilyTreeInput tree = Tree(
		{{{1, 2}, {4}}, {{1, 3}, {5}}, {{2}, {6}}},
		{{1, 0}, {2, 0}, {3, 0}, {4, 1}, {5, 1}, {6, 1}});
	CHECK(KeepsEveryGuarantee(tree), true);
	return true;
}

// docs/decisions/adr_0044.md: a Family with more than two Parents.
bool
AFamilyWithFourParentsStaysWhole() {
	const FamilyTreeInput tree = Tree(
		{{{1, 2}, {5, 6}}, {{1, 2, 3, 4}, {6}}, {{3, 4}, {6, 7}}},
		{{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 1}, {6, 1}, {7, 1}});
	CHECK(KeepsEveryGuarantee(tree), true);
	return true;
}

// Boxes of other sizes, as the cards are measured.
bool
BoxesOfDifferentSizesKeepTheirSize() {
	FamilyTreeInput tree =
		Tree({{{1, 2}, {3, 4}}, {{5, 6}, {1}}}, {{1, 0}, {2, 0}, {3, 1}, {4, 1}, {5, -1}, {6, -1}});
	constexpr double widthStep = 23;
	constexpr double heightStep = 9;
	for (std::size_t i = 0; i < tree.persons.size(); ++i) {
		const auto step = static_cast<double>(i);
		tree.persons[i].size = QSizeF(80 + (widthStep * step), 30 + (heightStep * step));
	}
	CHECK(KeepsEveryGuarantee(tree), true);
	return true;
}

// docs/decisions/adr_0044.md: a made-up family in which lines of different Families would lie on
// each other if they were not moved apart.
bool
LinesOfDifferentFamiliesAreMovedApart() {
	FamilyTreeInput tree;
	tree.families = {{{4}, {5, 6}}, {{1, 7}, {8, 9}}, {{7, 2, 4}, {10, 11}}};
	tree.persons = {
		{1, 0, QSizeF(161, 37)},
		{2, 0, QSizeF(165, 58)},
		{3, 0, QSizeF(98, 47)},
		{4, 0, QSizeF(127, 30)},
		{5, 1, QSizeF(71, 31)},
		{6, 1, QSizeF(159, 36)},
		{7, 0, QSizeF(104, 59)},
		{8, 1, QSizeF(156, 47)},
		{9, 1, QSizeF(164, 34)},
		{10, 1, QSizeF(74, 37)},
		{11, 2, QSizeF(153, 55)},
	};
	CHECK(KeepsEveryGuarantee(tree), true);
	return true;
}

// A made-up family: Generations from the top, Families whose Parents share a Generation and whose
// Children are in lower ones, some Persons in several Families.
FamilyTreeInput
RandomTree(unsigned aSeed) {
	std::mt19937 random(aSeed);
	const auto below = [&](int aEnd) {
		return static_cast<int>(random() % static_cast<unsigned>(aEnd));
	};
	FamilyTreeInput tree;
	std::map<int, std::vector<PersonId>> rows;
	PersonId next = 1;
	const auto add = [&](int aGeneration) {
		const QSizeF size(70 + below(100), 30 + below(30));
		tree.persons.push_back({next, aGeneration, size});
		rows[aGeneration].push_back(next);
		return next++;
	};
	const int generations = 2 + below(4);
	for (int person = 0; person < 2 + below(4); ++person) {
		add(0);
	}
	for (int family = 0; family < 2 + below(10); ++family) {
		const int generation = below(generations - 1);
		if (rows[generation].empty()) {
			continue;
		}
		Family members;
		std::set<PersonId> parents;
		const int parentCount = 1 + (below(3) / 2) + (below(10) == 0 ? 2 : 0);
		for (int parent = 0; parent < parentCount; ++parent) {
			// A known Person, or one married in.
			const std::vector<PersonId>& row = rows[generation];
			const bool known = below(3) != 0;
			const PersonId person =
				known ? row[static_cast<std::size_t>(below(static_cast<int>(row.size())))]
					  : add(generation);
			if (parents.insert(person).second) {
				members.parents.push_back(person);
			}
		}
		for (int child = 0; child < 1 + below(3); ++child) {
			// Mostly in the next Generation, sometimes further down.
			const int down = below(5) == 0 ? 2 : 1;
			members.children.push_back(add(std::min(generation + down, generations)));
		}
		tree.families.push_back(members);
	}
	return tree;
}

// docs/decisions/adr_0044.md, on many made-up families.
bool
EveryMadeUpFamilyKeepsEveryGuarantee() {
	constexpr unsigned trees = 50;
	for (unsigned seed = 1; seed <= trees; ++seed) {
		CHECK(KeepsEveryGuarantee(RandomTree(seed)), true);
	}
	return true;
}

// docs/decisions/adr_0047.md
bool
ACancelledLayoutStops() {
	const std::optional<FamilyTreeLayout> layout =
		LayOutFamilyTree(RandomTree(1), [] { return true; });
	CHECK(layout.has_value(), false);
	return true;
}

} // namespace

bool
FamilyTreeLayoutSuite() {
	bool result = true;
	result &= RUN(APersonWithoutFamilyIsOneBox);
	result &= RUN(TheClosestFamilyIsDrawnInThreeRows);
	result &= RUN(MarksWhereALineJoinsAFamilyLine);
	result &= RUN(ALineToAChildFurtherDownPassesTheRowsBetween);
	result &= RUN(APersonInSeveralFamiliesHasALineForEach);
	result &= RUN(AFamilyWithFourParentsStaysWhole);
	result &= RUN(BoxesOfDifferentSizesKeepTheirSize);
	result &= RUN(LinesOfDifferentFamiliesAreMovedApart);
	result &= RUN(EveryMadeUpFamilyKeepsEveryGuarantee);
	result &= RUN(ACancelledLayoutStops);
	return result;
}
