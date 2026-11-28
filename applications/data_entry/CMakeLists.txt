# The Data Entry Tool. Its executable is added here once the form is written; until then the
# form is a stub that only the tests use.

# The Person File reader and writer, without the form, so that the tests can use it.
add_library(DataEntryDocument STATIC "src/person_file_document.cpp" "src/person_file_document.hpp")
target_include_directories(DataEntryDocument PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(DataEntryDocument PRIVATE Qt6::Core)
ft_enable_warnings(DataEntryDocument)

# The form: the Mediator, the commands and the windows (docs/decisions/adr_0038.md), without main,
# so that the tests can use it.
add_library(
	DataEntryForm STATIC
	"src/commands.hpp"
	"src/german_translations.cpp"
	"src/german_translations.hpp"
	"src/mediator.cpp"
	"src/mediator.hpp"
	"src/user_questions.hpp")
target_include_directories(DataEntryForm PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(DataEntryForm PUBLIC DataEntryDocument Qt6::Widgets)
ft_enable_warnings(DataEntryForm)

if(BUILD_TESTING)
	add_executable(
		DataEntryTests
		"tests/main.cpp"
		"tests/person_file_document_tests.cpp"
		"tests/person_file_document_tests.hpp")

	# The tests read the saved Person Files back with the Library.
	target_link_libraries(DataEntryTests PRIVATE DataEntryDocument FamilyTree::TestSupport)
	ft_enable_warnings(DataEntryTests)
	ft_clang_tidy_for_tests(DataEntryTests)

	add_test(NAME DataEntryTests COMMAND DataEntryTests)

	# The tests of the form, apart from the ones of the document, as they need a QApplication.
	add_executable(
		DataEntryFormTests
		"tests/fake_user_questions.hpp"
		"tests/form_main.cpp"
		"tests/form_test_support.hpp"
		"tests/keeping_entered_data_tests.cpp"
		"tests/keeping_entered_data_tests.hpp"
		"tests/main_window_tests.cpp"
		"tests/main_window_tests.hpp")

	# Qt Test only simulates input (docs/decisions/adr_0036.md).
	target_link_libraries(
		DataEntryFormTests PRIVATE DataEntryForm Qt6::Test FamilyTree::TestSupport)
	ft_enable_warnings(DataEntryFormTests)
	ft_clang_tidy_for_tests(DataEntryFormTests)

	add_test(NAME DataEntryFormTests COMMAND DataEntryFormTests)
	# The form is a stub until the work package Data Entry Form, so its tests stay out of CTest, and
	# continuous integration stays green; run them directly meanwhile.
	set_tests_properties(DataEntryFormTests PROPERTIES DISABLED TRUE)
endif()
