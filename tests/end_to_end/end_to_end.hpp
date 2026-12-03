#pragma once

// Helpers of the end-to-end tests: the Data Folders of tests/data/ on disk, see
// docs/decisions/adr_0035.md.

#include <family_tree/api.h>
#include <support/test_support.hpp>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace end_to_end {

// The folder tests/data/ of the source tree, set by the build.
inline std::filesystem::path
DataFolders() {
	return std::filesystem::u8path(FT_TEST_DATA);
}

// The path of a Data Folder of tests/data/, e.g. "three_persons", as the Library takes it.
inline std::string
DataFolder(const std::string& aName) {
	return (DataFolders() / std::filesystem::u8path(aName)).u8string();
}

// Opens a Data Folder of tests/data/ with the Default Platform, the way an Application does.
inline FT_Result
Open(const std::string& aName, test::ContextGuard& aOutContext, test::TraceBuffer& aOutTrace) {
	return FT_Create(DataFolder(aName).c_str(), &aOutContext, &aOutTrace);
}

// The Persons whose first names contain the given text, as a search field of the Browsing
// Application finds them; empty if the search fails.
inline std::vector<FT_PersonId>
SearchFirstName(const FT_Context* aContext, const char* aFirstName) {
	size_t capacity = 0;
	if (FT_GetPersonCount(aContext, &capacity, nullptr) != FT_OK) {
		return {};
	}
	const char* const firstNames[] = {aFirstName};
	FT_Person prototype{};
	prototype.firstNames = {firstNames, 1};
	std::vector<FT_PersonId> found(capacity);
	size_t count = 0;
	if (FT_Search(aContext, &prototype, 1, found.data(), found.size(), &count, nullptr) != FT_OK) {
		return {};
	}
	found.resize(count);
	return found;
}

// The Persons of the Family Tree around a Person: the Person and every member of its Families
// (docs/decisions/adr_0024.md), sorted; empty if the query fails.
inline std::vector<FT_PersonId>
FamilyTreePersons(const FT_Context* aContext, FT_PersonId aPerson, size_t aDistance) {
	size_t capacity = 0;
	if (FT_GetPersonCount(aContext, &capacity, nullptr) != FT_OK) {
		return {};
	}
	std::vector<const FT_Family*> families(capacity);
	size_t count = 0;
	if (FT_GetFamilyTree(
			aContext,
			aPerson,
			aDistance,
			families.data(),
			families.size(),
			&count,
			nullptr)
		!= FT_OK) {
		return {};
	}
	std::set<FT_PersonId> persons{aPerson};
	for (size_t i = 0; i < count; ++i) {
		persons.insert(families[i]->parents, families[i]->parents + families[i]->parentCount);
		persons.insert(families[i]->children, families[i]->children + families[i]->childCount);
	}
	return {persons.begin(), persons.end()};
}

// Whether a Person is among the Persons found or shown.
inline bool
Contains(const std::vector<FT_PersonId>& aPersons, FT_PersonId aPerson) {
	return std::find(aPersons.begin(), aPersons.end(), aPerson) != aPersons.end();
}

// The row of a Person in the Family Tree around a reference Person: its Generation relative to the
// reference, negative above it; a large value if the query fails, so that it matches no row.
inline int
Row(const FT_Context* aContext, FT_PersonId aPerson, FT_PersonId aReference) {
	int generation = 0;
	if (FT_GetRelativeGeneration(aContext, aPerson, aReference, &generation, nullptr) != FT_OK) {
		return 1000;
	}
	return generation;
}

} // namespace end_to_end
