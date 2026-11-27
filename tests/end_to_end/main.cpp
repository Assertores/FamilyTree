// Runs every end-to-end test suite, one per feature, and checks for memory leaks at the end
// (docs/decisions/adr_0035.md).

#include "details_tests.hpp"
#include "family_tree_tests.hpp"
#include "opening_tests.hpp"
#include "own_application_tests.hpp"
#include "pictures_tests.hpp"
#include "search_tests.hpp"
#include "stories_tests.hpp"

#include <check.hpp>

int
main(int argc, char** argv) { // NOLINT(misc-const-correctness): main must take char**
	auto result = SETUP(argc, argv);
	result &= OpeningSuite();
	result &= SearchSuite();
	result &= DetailsSuite();
	result &= FamilyTreeSuite();
	result &= StoriesSuite();
	result &= PicturesSuite();
	result &= OwnApplicationSuite();
	return result;
}
