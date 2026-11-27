// End-to-end tests of docs/features/ftr_0009.md, Building an own Application on the Library: each
// test plays the integrator's Application.

#include "own_application_tests.hpp"

#include "end_to_end.hpp"

#include <check.hpp>
#include <family_tree/api.h>
#include <support/test_support.hpp>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <string>
#include <vector>

namespace {

using end_to_end::DataFolder;
using end_to_end::DataFolders;
using end_to_end::FamilyTreePersons;
using end_to_end::Open;
using end_to_end::SearchFirstName;
using test::ContextGuard;
using test::TraceBuffer;

// docs/features/ftr_0009.md#an-own-audio-player
// Asking for the path is all the Application does; that nothing plays meanwhile cannot be observed
// by a test, as the Library returns the path and opens nothing.
bool
AnOwnAudioPlayerGetsThePathOfTheRecording() {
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

// docs/features/ftr_0009.md#defaults-for-the-rest
// The Application reads every file itself and leaves every other Question to the Default Platform.
bool
AnApplicationReadsTheFilesAndLeavesTheRestToTheDefaults() {
	const std::string dataFolder = DataFolder("three_persons");
	FT_Builder* builder = nullptr;
	FT_Question question{};
	FT_Context* context = nullptr;
	size_t filesRead = 0;
	FT_Result result = FT_StartCreate(dataFolder.c_str(), &builder, &question, nullptr);
	// Three Person Files and the Relations File take far fewer Questions; the bound only keeps a
	// broken creation from looping forever.
	for (size_t step = 0; step < 100 && result == FT_OK && question.type != FT_QUESTION_NONE;
		 ++step) {
		FT_Answer answer{};
		std::string content;
		if (question.type == FT_QUESTION_READ_FILE) {
			std::ifstream file(std::filesystem::u8path(question.path), std::ios::binary);
			content.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
			answer.found = file.is_open();
			answer.content = content.c_str();
			++filesRead;
		} else {
			answer.useDefault = true;
		}
		result = FT_Continue(builder, &answer, &question, &context, nullptr);
	}
	// A creation that is not over, e.g. after an error, is left to the Application to cancel
	// (docs/decisions/adr_0016.md#errors-during-the-creation).
	if (builder != nullptr && question.type != FT_QUESTION_NONE) {
		(void)FT_CancelCreate(builder, nullptr);
	}
	// The Context is freed before anything is checked, so that a failed check leaks nothing.
	size_t count = 0;
	const FT_Result counted = context != nullptr ? FT_GetPersonCount(context, &count, nullptr)
												 : FT_ERROR_INVALID_ARGUMENT;
	const FT_Result freed = context != nullptr ? FT_Free(context, nullptr) : FT_OK;
	CHECK(result, FT_OK);
	CHECK(filesRead, 4U);
	CHECK(counted, FT_OK);
	CHECK(count, 3U);
	CHECK(freed, FT_OK);
	return true;
}

// docs/features/ftr_0009.md#two-contexts-side-by-side
bool
TwoContextsSideBySideDoNotInfluenceEachOther() {
	ContextGuard family;
	ContextGuard tree;
	TraceBuffer trace;
	CHECK(Open("three_persons", family, trace), FT_OK);
	CHECK(Open("family_tree", tree, trace), FT_OK);
	const auto before = SearchFirstName(family.Get(), "a");
	CHECK(SearchFirstName(tree.Get(), "Anton"), std::vector<FT_PersonId>{1});
	CHECK(SearchFirstName(family.Get(), "a"), before);
	CHECK(before.empty(), false);
	return true;
}

// docs/features/ftr_0009.md#no-trace
bool
WithoutATraceAMalformedPersonFileIsSkipped() {
	ContextGuard context;
	CHECK(
		FT_Create(DataFolder("malformed_person_file").c_str(), &context, nullptr),
		FT_OK_WITH_WARNINGS);
	CHECK(SearchFirstName(context.Get(), "Anna"), std::vector<FT_PersonId>{1});
	CHECK(SearchFirstName(context.Get(), "Clara"), std::vector<FT_PersonId>{3});
	return true;
}

// docs/features/ftr_0009.md#releasing-a-context
// The memory checker is the leak check of the test runner at the end of the run, which fails the
// run if anything the Library allocated is left.
bool
FreeingAContextReleasesEverythingRequested() {
	FT_Context* context = nullptr;
	TraceBuffer trace;
	const FT_Result created = FT_Create(DataFolder("family_tree").c_str(), &context, &trace);
	CHECK(created, FT_OK);
	const FT_Person* person = nullptr;
	const FT_Relation* relations = nullptr;
	size_t relationCount = 0;
	const FT_Result gotPerson = FT_GetPerson(context, 1, &person, nullptr);
	const FT_Result gotRelations = FT_GetRelations(context, 1, &relations, &relationCount, nullptr);
	const auto treePersons = FamilyTreePersons(context, 1, 2);
	const FT_Result freed = FT_Free(context, nullptr);
	CHECK(gotPerson, FT_OK);
	CHECK(gotRelations, FT_OK);
	CHECK(treePersons.empty(), false);
	CHECK(freed, FT_OK);
	return true;
}

} // namespace

bool
OwnApplicationSuite() {
	auto result = SUITE("Building an own Application on the Library");
	result &= RUN(AnOwnAudioPlayerGetsThePathOfTheRecording);
	result &= RUN(AnApplicationReadsTheFilesAndLeavesTheRestToTheDefaults);
	result &= RUN(TwoContextsSideBySideDoNotInfluenceEachOther);
	result &= RUN(WithoutATraceAMalformedPersonFileIsSkipped);
	result &= RUN(FreeingAContextReleasesEverythingRequested);
	return result;
}
