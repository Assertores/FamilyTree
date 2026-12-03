# End-to-end tests from the scenarios of the features, on the Data Folders of tests/data/ on disk
# (docs/decisions/adr_0035.md).

add_executable(
	EndToEndTests
	"main.cpp"
	"end_to_end.hpp"
	"details_tests.cpp"
	"details_tests.hpp"
	"family_tree_tests.cpp"
	"family_tree_tests.hpp"
	"opening_tests.cpp"
	"opening_tests.hpp"
	"own_application_tests.cpp"
	"own_application_tests.hpp"
	"pictures_tests.cpp"
	"pictures_tests.hpp"
	"search_tests.cpp"
	"search_tests.hpp"
	"stories_tests.cpp"
	"stories_tests.hpp")

# Only the RAII helpers and text conversions of the support header are used; its in-memory Data
# Folder is not, as these tests read from the disk.
target_link_libraries(EndToEndTests PRIVATE FamilyTree::TestSupport)
target_compile_definitions(EndToEndTests PRIVATE FT_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/../data")
ft_enable_warnings(EndToEndTests)
ft_clang_tidy_for_tests(EndToEndTests)

add_test(NAME EndToEndTests COMMAND EndToEndTests)
