// End-to-end tests of docs/features/ftr_0001.md, Opening a Data Folder, on the Library side.

#include "opening_tests.hpp"

#include "end_to_end.hpp"

#include <check.hpp>
#include <family_tree/api.h>
#include <support/test_support.hpp>

#include <vector>

namespace {

using end_to_end::Open;
using end_to_end::SearchFirstName;
using test::ContextGuard;
using test::TraceBuffer;

// docs/features/ftr_0001.md#opening-a-data-folder
bool
EveryPersonOfAnOpenedDataFolderIsFound() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("three_persons", context, trace), FT_OK);
	CHECK(SearchFirstName(context.Get(), "Anna"), std::vector<FT_PersonId>{1});
	CHECK(SearchFirstName(context.Get(), "Bernd"), std::vector<FT_PersonId>{2});
	CHECK(SearchFirstName(context.Get(), "Clara"), std::vector<FT_PersonId>{3});
	return true;
}

// docs/features/ftr_0001.md#a-person-file-with-an-unsupported-format-version
bool
APersonFileWithAnUnsupportedFormatVersionIsNotFound() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("unsupported_format_version", context, trace), FT_OK_WITH_WARNINGS);
	CHECK(SearchFirstName(context.Get(), "Anna"), std::vector<FT_PersonId>{1});
	CHECK(SearchFirstName(context.Get(), "Bernd"), std::vector<FT_PersonId>{2});
	CHECK(SearchFirstName(context.Get(), "Clara").empty(), true);
	return true;
}

} // namespace

bool
OpeningSuite() {
	auto result = SUITE("Opening a Data Folder");
	result &= RUN(EveryPersonOfAnOpenedDataFolderIsFound);
	result &= RUN(APersonFileWithAnUnsupportedFormatVersionIsNotFound);
	return result;
}
