// End-to-end tests of docs/features/ftr_0002.md, Searching for a Person, on the Library side.

#include "search_tests.hpp"

#include "end_to_end.hpp"

#include <check.hpp>
#include <family_tree/api.h>
#include <support/test_support.hpp>

#include <cstddef>
#include <vector>

namespace {

using end_to_end::Contains;
using end_to_end::Open;
using test::ContextGuard;
using test::TraceBuffer;

// The Persons matching at least one given Detail of the prototype; empty if the search fails.
std::vector<FT_PersonId>
Search(const FT_Context* aContext, const FT_Person& aPrototype) {
	size_t capacity = 0;
	if (FT_GetPersonCount(aContext, &capacity, nullptr) != FT_OK) {
		return {};
	}
	std::vector<FT_PersonId> found(capacity);
	size_t count = 0;
	if (FT_Search(aContext, &aPrototype, 1, found.data(), found.size(), &count, nullptr) != FT_OK) {
		return {};
	}
	found.resize(count);
	return found;
}

// docs/features/ftr_0002.md#searching-for-a-second-first-name
// Philippa Rosa Polly Perry of the example data is Person 1.
bool
FindsAPersonByTheirSecondFirstName() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("example", context, trace), FT_OK_WITH_WARNINGS);
	const char* const firstNames[] = {"Rosa"};
	FT_Person prototype{};
	prototype.firstNames = {firstNames, 1};
	CHECK(Contains(Search(context.Get(), prototype), 1), true);
	return true;
}

// docs/features/ftr_0002.md#searching-for-part-of-a-name
bool
FindsAPersonByPartOfTheirLastName() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("example", context, trace), FT_OK_WITH_WARNINGS);
	const char* const lastNames[] = {"Per"};
	FT_Person prototype{};
	prototype.lastNames = {lastNames, 1};
	CHECK(Contains(Search(context.Get(), prototype), 1), true);
	return true;
}

// docs/features/ftr_0002.md#empty-search-fields-are-ignored
// Every text field of the search is empty, as in a form the user left empty, and every list
// holds one empty text, except the first names.
bool
EmptySearchFieldsAreIgnored() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("three_persons", context, trace), FT_OK);
	const char* const firstNames[] = {"Anna"};
	const char* const empty[] = {""};
	const FT_Residence emptyResidence[] = {{"", "", ""}};
	FT_Person prototype{};
	prototype.title = "";
	prototype.firstNames = {firstNames, 1};
	prototype.titleOfNobility = "";
	prototype.lastNames = {empty, 1};
	prototype.gender = "";
	prototype.dateOfBirth = "";
	prototype.placeOfBirth = "";
	prototype.dateOfDeath = "";
	prototype.placeOfDeath = "";
	prototype.professions = {empty, 1};
	prototype.placesOfResidence = {emptyResidence, 1};
	prototype.remarks = {empty, 1};
	CHECK(Contains(Search(context.Get(), prototype), 1), true);
	return true;
}

// docs/features/ftr_0002.md#a-missing-detail-does-not-match
// Sara Paul of the example data, Person 15, has only "Version" and "Id" in her Person File.
bool
AMissingDetailDoesNotMatch() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("example", context, trace), FT_OK_WITH_WARNINGS);
	FT_Person prototype{};
	prototype.placeOfBirth = "a";
	CHECK(Contains(Search(context.Get(), prototype), 15), false);
	return true;
}

} // namespace

bool
SearchSuite() {
	auto result = SUITE("Searching for a Person");
	result &= RUN(FindsAPersonByTheirSecondFirstName);
	result &= RUN(FindsAPersonByPartOfTheirLastName);
	result &= RUN(EmptySearchFieldsAreIgnored);
	result &= RUN(AMissingDetailDoesNotMatch);
	return result;
}
