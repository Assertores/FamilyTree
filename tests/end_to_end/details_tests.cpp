// End-to-end tests of docs/features/ftr_0003.md, Seeing the Details of a Person, on the Library
// side: the Details the Browsing Application shows for the selected Person.

#include "details_tests.hpp"

#include "end_to_end.hpp"

#include <check.hpp>
#include <family_tree/api.h>
#include <support/test_support.hpp>

#include <string>
#include <vector>

namespace {

using end_to_end::Open;
using test::ContextGuard;
using test::Text;
using test::Texts;
using test::TraceBuffer;

using Lines = std::vector<std::string>;

// docs/features/ftr_0003.md#seeing-every-detail
bool
EveryDetailOfThePersonFileIsAvailable() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("details", context, trace), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 1, &person, nullptr), FT_OK);
	CHECK(Text(person->title), "Dr.");
	CHECK(Texts(person->firstNames), Lines{"Johanna", "Maria"});
	CHECK(Text(person->titleOfNobility), "von");
	CHECK(Texts(person->lastNames), Lines{"Weber"});
	CHECK(Text(person->gender), "weiblich");
	CHECK(Text(person->dateOfBirth), "12.03.1851");
	CHECK(Text(person->placeOfBirth), "Nürnberg");
	CHECK(Text(person->dateOfDeath), "07.09.1923");
	CHECK(Text(person->placeOfDeath), "Fürth");
	CHECK(Texts(person->professions), Lines{"Lehrerin", "Organistin"});
	CHECK(person->placesOfResidence.count, 2U);
	const FT_Residence& first = person->placesOfResidence.items[0];
	CHECK(Text(first.name), "Nürnberg");
	CHECK(Text(first.startDate), "12.03.1851");
	CHECK(Text(first.endDate), "1875");
	const FT_Residence& second = person->placesOfResidence.items[1];
	CHECK(Text(second.name), "Fürth");
	CHECK(Text(second.startDate), "1875");
	CHECK(Text(second.endDate), "07.09.1923");
	CHECK(Texts(person->remarks), Lines{"Spielte jeden Sonntag die Orgel."});
	return true;
}

// docs/features/ftr_0003.md#dates-are-shown-as-written
bool
ADateIsKeptAsWritten() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("details", context, trace), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 2, &person, nullptr), FT_OK);
	CHECK(Text(person->dateOfBirth), "um 1850");
	return true;
}

// docs/features/ftr_0003.md#unknown-details
bool
AMissingDetailIsKnownToBeMissing() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("details", context, trace), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 3, &person, nullptr), FT_OK);
	bool missing = false;
	CHECK(FT_IsDefaultString(context.Get(), person->dateOfDeath, &missing, nullptr), FT_OK);
	CHECK(missing, true);
	return true;
}

} // namespace

bool
DetailsSuite() {
	auto result = SUITE("Seeing the Details of a Person");
	result &= RUN(EveryDetailOfThePersonFileIsAvailable);
	result &= RUN(ADateIsKeptAsWritten);
	result &= RUN(AMissingDetailIsKnownToBeMissing);
	return result;
}
