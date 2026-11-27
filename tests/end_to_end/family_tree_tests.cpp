// End-to-end tests of docs/features/ftr_0004.md, Exploring the Family Tree, on the Library side:
// the Persons the Browsing Application shows, and their rows, i.e. their Generations relative to
// the selected Person.

#include "family_tree_tests.hpp"

#include "end_to_end.hpp"

#include <check.hpp>
#include <family_tree/api.h>
#include <support/test_support.hpp>

#include <vector>

namespace {

using end_to_end::Contains;
using end_to_end::FamilyTreePersons;
using end_to_end::Open;
using end_to_end::Row;
using test::ContextGuard;
using test::TraceBuffer;

// The Persons of tests/data/family_tree/ by the letters of the scenarios. A and B are the Parents
// of C and D, E and F the Parents of A, and C and G the Parents of H; I is in no Relation. Each
// scenario uses the part of it its Given names.
constexpr FT_PersonId theA = 1;
constexpr FT_PersonId theB = 2;
constexpr FT_PersonId theC = 3;
constexpr FT_PersonId theD = 4;
constexpr FT_PersonId theE = 5;
constexpr FT_PersonId theF = 6;
constexpr FT_PersonId theG = 7;
constexpr FT_PersonId theH = 8;
constexpr FT_PersonId theI = 9;

// docs/features/ftr_0004.md#the-closest-family
bool
TheClosestFamilyIsShownInThreeRows() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("family_tree", context, trace), FT_OK);
	CHECK(
		FamilyTreePersons(context.Get(), theA, 0),
		std::vector<FT_PersonId>{theA, theB, theC, theD, theE, theF});
	CHECK(Row(context.Get(), theE, theA), -1);
	CHECK(Row(context.Get(), theF, theA), -1);
	CHECK(Row(context.Get(), theB, theA), 0);
	CHECK(Row(context.Get(), theC, theA), 1);
	CHECK(Row(context.Get(), theD, theA), 1);
	return true;
}

// docs/features/ftr_0004.md#one-step-further
bool
OneStepFurtherShowsTheFamilyOfAChild() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("family_tree", context, trace), FT_OK);
	const auto persons = FamilyTreePersons(context.Get(), theA, 1);
	for (const FT_PersonId shown : {theA, theB, theC, theG, theH}) {
		CHECK(Contains(persons, shown), true);
	}
	CHECK(Row(context.Get(), theG, theA), Row(context.Get(), theC, theA));
	return true;
}

// docs/features/ftr_0004.md#families-stay-whole
bool
BothParentsAreShownAboveTheirChild() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("family_tree", context, trace), FT_OK);
	const auto persons = FamilyTreePersons(context.Get(), theC, 0);
	CHECK(Contains(persons, theA), true);
	CHECK(Contains(persons, theB), true);
	CHECK(Row(context.Get(), theA, theC), -1);
	CHECK(Row(context.Get(), theB, theC), -1);
	return true;
}

// docs/features/ftr_0004.md#a-person-without-a-family
bool
APersonWithoutAFamilyIsShownAlone() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("family_tree", context, trace), FT_OK);
	CHECK(FamilyTreePersons(context.Get(), theI, 0), std::vector<FT_PersonId>{theI});
	return true;
}

} // namespace

bool
FamilyTreeSuite() {
	auto result = SUITE("Exploring the Family Tree");
	result &= RUN(TheClosestFamilyIsShownInThreeRows);
	result &= RUN(OneStepFurtherShowsTheFamilyOfAChild);
	result &= RUN(BothParentsAreShownAboveTheirChild);
	result &= RUN(APersonWithoutAFamilyIsShownAlone);
	return result;
}
