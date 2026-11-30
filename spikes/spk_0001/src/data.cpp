#include "data.hpp"

#include <family_tree/api.h>

#include <algorithm>
#include <limits>
#include <set>
#include <stdexcept>

static void
PrivCheck(FT_Result aResult, const char* aWhat) {
	if (aResult != FT_OK && aResult != FT_OK_WITH_WARNINGS) {
		throw std::runtime_error(std::string(aWhat) + " failed: " + std::to_string(aResult));
	}
}

static Family
PrivCopy(const FT_Family& aFamily) {
	return {
		{aFamily.parents, aFamily.parents + aFamily.parentCount},
		{aFamily.children, aFamily.children + aFamily.childCount}};
}

Data::Data(const std::string& aFolder) {
	PrivCheck(FT_Create(aFolder.c_str(), &myContext, nullptr), "FT_Create");
}

Data::~Data() {
	(void)FT_Free(myContext, nullptr);
}

std::vector<long long>
Data::Persons() const {
	std::size_t count = 0;
	PrivCheck(FT_GetPersonCount(myContext, &count, nullptr), "FT_GetPersonCount");
	std::vector<long long> persons(count);
	FT_Person prototype = {};
	PrivCheck(
		FT_Search(myContext, &prototype, 0, persons.data(), count, &count, nullptr), "FT_Search");
	persons.resize(count);
	std::sort(persons.begin(), persons.end());
	return persons;
}

void
Data::PrivAdd(Tree& aTree, long long aPerson) const {
	if (aTree.names.count(aPerson) != 0) {
		return;
	}
	const FT_Person* person = nullptr;
	PrivCheck(FT_GetPerson(myContext, aPerson, &person, nullptr), "FT_GetPerson");
	std::string name;
	if (person->firstNames.count > 0) {
		name = person->firstNames.items[0];
	}
	if (person->lastNames.count > 0) {
		name += std::string(name.empty() ? "" : " ") + person->lastNames.items[0];
	}
	aTree.names[aPerson] = name.empty() ? std::to_string(aPerson) : name;
	int generation = 0;
	PrivCheck(
		FT_GetRelativeGeneration(myContext, aPerson, aTree.selected, &generation, nullptr),
		"FT_GetRelativeGeneration");
	aTree.rows[aPerson] = generation;
}

void
Data::PrivFinish(Tree& aTree) const {
	PrivAdd(aTree, aTree.selected);
	for (const Family& family : aTree.families) {
		for (long long person : family.parents) {
			PrivAdd(aTree, person);
		}
		for (long long person : family.children) {
			PrivAdd(aTree, person);
		}
	}
	// A part of the data may use no Person of a generation in between.
	std::set<int> used;
	for (const auto& [person, row] : aTree.rows) {
		used.insert(row);
	}
	for (auto& [person, row] : aTree.rows) {
		row = static_cast<int>(std::distance(used.begin(), used.find(row)));
	}
	aTree.rowCount = static_cast<int>(used.size());
}

Tree
Data::FamilyTree(long long aPerson, int aDistance) const {
	std::size_t count = 0;
	PrivCheck(FT_GetPersonCount(myContext, &count, nullptr), "FT_GetPersonCount");
	std::vector<const FT_Family*> families(count);
	const std::size_t distance =
		aDistance < 0 ? count : static_cast<std::size_t>(aDistance);
	PrivCheck(
		FT_GetFamilyTree(
			myContext, aPerson, distance, families.data(), families.size(), &count, nullptr),
		"FT_GetFamilyTree");
	families.resize(count);
	Tree tree;
	tree.selected = aPerson;
	for (const FT_Family* family : families) {
		tree.families.push_back(PrivCopy(*family));
	}
	PrivFinish(tree);
	return tree;
}

Tree
Data::WholeData() const {
	Tree tree;
	const std::vector<long long> persons = Persons();
	tree.selected = persons.front();
	std::set<const FT_Family*> seen;
	for (long long person : persons) {
		PrivAdd(tree, person);
		const FT_Family* const* families = nullptr;
		std::size_t count = 0;
		PrivCheck(FT_GetFamilies(myContext, person, &families, &count, nullptr), "FT_GetFamilies");
		for (std::size_t i = 0; i < count; ++i) {
			if (seen.insert(families[i]).second) {
				tree.families.push_back(PrivCopy(*families[i]));
			}
		}
	}
	PrivFinish(tree);
	return tree;
}
