// End-to-end tests of docs/features/ftr_0005.md, Listening to the Stories in the Family Tree, on
// the Library side: the Recording the story player of the Browsing Application gets. Playing,
// pausing and continuing it are checked with Qt Test (docs/decisions/adr_0035.md).

#include "stories_tests.hpp"

#include "end_to_end.hpp"

#include <check.hpp>
#include <family_tree/api.h>
#include <support/test_support.hpp>

#include <filesystem>

namespace {

using end_to_end::DataFolders;
using end_to_end::Open;
using test::ContextGuard;
using test::TraceBuffer;

// docs/features/ftr_0005.md#listening-to-a-story
bool
TheRecordingInThePersonFolderIsOffered() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("media", context, trace), FT_OK);
	const char* path = nullptr;
	CHECK(FT_GetRecordingPath(context.Get(), 1, &path, nullptr), FT_OK);
	CHECK(path != nullptr, true);
	CHECK(
		std::filesystem::equivalent(
			std::filesystem::u8path(path),
			DataFolders() / "media/1_Anna_Berger/Geschichte.wav"),
		true);
	return true;
}

// docs/features/ftr_0005.md#a-person-without-a-story
bool
NoRecordingIsOfferedForAPersonWithoutOne() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("media", context, trace), FT_OK);
	const char* path = "not asked";
	CHECK(FT_GetRecordingPath(context.Get(), 2, &path, nullptr), FT_OK);
	CHECK(path == nullptr, true);
	return true;
}

} // namespace

bool
StoriesSuite() {
	auto result = SUITE("Listening to the Stories in the Family Tree");
	result &= RUN(TheRecordingInThePersonFolderIsOffered);
	result &= RUN(NoRecordingIsOfferedForAPersonWithoutOne);
	return result;
}
