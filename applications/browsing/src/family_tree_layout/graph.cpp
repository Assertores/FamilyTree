#include "graph.hpp"

#include "family_tree_layout.hpp"
#include "person.hpp"

#include <algorithm>
#include <cstddef>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace family_tree_layout {

namespace {

// The row of a Generation. The difference is never negative, as aHighest is the smallest one, and
// it fits, as there are at most as many rows as Persons.
std::size_t
PrivRow(int aGeneration, int aHighest) {
	return static_cast<std::size_t>(static_cast<long long>(aGeneration) - aHighest);
}

// The rows of a Family: that of its Parents, and the lowest one of its Children.
std::pair<std::size_t, std::size_t>
PrivRowsOf(
	const Family& aFamily,
	const std::map<PersonId, std::size_t>& aEntryOf,
	const Graph& aGraph) {
	const std::size_t top = aGraph.entries.at(aEntryOf.at(aFamily.parents.front())).row;
	std::size_t bottom = top + 1;
	for (const PersonId child : aFamily.children) {
		bottom = std::max(bottom, aGraph.entries.at(aEntryOf.at(child)).row);
	}
	return {top, bottom};
}

// The family lines of one Family, one per section from its Parents to its lowest Child, with a
// family connector in every row between.
void
PrivAddFamily(
	std::size_t aFamily,
	const Family& aMembers,
	const std::map<PersonId, std::size_t>& aEntryOf,
	Graph& aGraph) {
	const auto [top, bottom] = PrivRowsOf(aMembers, aEntryOf, aGraph);
	std::vector<std::size_t> upper;
	upper.reserve(aMembers.parents.size());
	for (const PersonId parent : aMembers.parents) {
		upper.push_back(aEntryOf.at(parent));
	}
	for (std::size_t section = top; section < bottom; ++section) {
		FamilyLine line;
		line.family = aFamily;
		line.section = section;
		line.upper = upper;
		for (const PersonId child : aMembers.children) {
			const std::size_t entry = aEntryOf.at(child);
			if (aGraph.entries.at(entry).row == section + 1) {
				line.lower.push_back(entry);
			}
		}
		upper.clear();
		if (section + 1 < bottom) {
			Entry connector;
			connector.family = aFamily;
			connector.row = section + 1;
			connector.width = theConnectorWidth;
			const std::size_t entry = aGraph.entries.size();
			aGraph.rows.at(connector.row).push_back(entry);
			aGraph.entries.push_back(connector);
			line.lower.push_back(entry);
			upper.push_back(entry);
		}
		const std::size_t index = aGraph.familyLines.size();
		for (const std::size_t entry : line.upper) {
			aGraph.entries.at(entry).linesBelow.push_back(index);
		}
		for (const std::size_t entry : line.lower) {
			aGraph.entries.at(entry).linesAbove.push_back(index);
		}
		aGraph.sectionLines.at(section).push_back(index);
		aGraph.familyLines.push_back(std::move(line));
	}
}

} // namespace

Graph
BuildGraph(const FamilyTreeInput& aTree) {
	Graph graph;
	if (aTree.persons.empty()) {
		return graph;
	}
	const auto byGeneration = [](const FamilyTreeBox& aOne, const FamilyTreeBox& aOther) {
		return aOne.generation < aOther.generation;
	};
	const int highest =
		std::min_element(aTree.persons.begin(), aTree.persons.end(), byGeneration)->generation;
	const int lowest =
		std::max_element(aTree.persons.begin(), aTree.persons.end(), byGeneration)->generation;
	const std::size_t rowCount = PrivRow(lowest, highest) + 1;
	graph.rows.resize(rowCount);
	graph.sectionLines.resize(rowCount);
	std::map<PersonId, std::size_t> entryOf;
	for (std::size_t person = 0; person < aTree.persons.size(); ++person) {
		const FamilyTreeBox& box = aTree.persons.at(person);
		Entry entry;
		entry.person = person;
		entry.row = PrivRow(box.generation, highest);
		entry.width = box.size.width();
		entry.height = box.size.height();
		entryOf[box.person] = graph.entries.size();
		graph.rows.at(entry.row).push_back(graph.entries.size());
		graph.entries.push_back(entry);
	}
	std::set<std::pair<std::size_t, std::size_t>> partners;
	for (std::size_t family = 0; family < aTree.families.size(); ++family) {
		const Family& members = aTree.families.at(family);
		if (members.parents.empty()) {
			continue;
		}
		PrivAddFamily(family, members, entryOf, graph);
		for (std::size_t one = 0; one < members.parents.size(); ++one) {
			for (std::size_t other = one + 1; other < members.parents.size(); ++other) {
				partners.insert(
					std::minmax(
						entryOf.at(members.parents.at(one)),
						entryOf.at(members.parents.at(other))));
			}
		}
	}
	graph.partners.assign(partners.begin(), partners.end());
	return graph;
}

} // namespace family_tree_layout
