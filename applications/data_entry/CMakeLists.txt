# The Data Entry Tool.

# The Person File reader and writer, without the form, so that the tests can use it.
add_library(DataEntryDocument STATIC "src/person_file_document.cpp" "src/person_file_document.hpp")
target_include_directories(DataEntryDocument PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(DataEntryDocument PRIVATE Qt6::Core)
ft_enable_warnings(DataEntryDocument)

# The form: the Mediator, the commands and the windows (docs/decisions/adr_0038.md), without main,
# so that the tests can use it.
add_library(
	DataEntryForm STATIC
	"src/command.hpp"
	"src/command_factories.hpp"
	"src/commands.cpp"
	"src/commands.hpp"
	"src/german_translations.cpp"
	"src/german_translations.hpp"
	"src/main_window.cpp"
	"src/main_window.hpp"
	"src/dialog_questions.cpp"
	"src/dialog_questions.hpp"
	"src/mediator.cpp"
	"src/mediator.hpp"
	"src/person_id_search.cpp"
	"src/person_id_search.hpp"
	"src/qt_conversions.cpp"
	"src/qt_conversions.hpp"
	"src/user_questions.hpp"
	"src/widgets/detail_field.cpp"
	"src/widgets/detail_field.hpp"
	"src/widgets/entry_table.cpp"
	"src/widgets/entry_table.hpp"
	"src/widgets/field.hpp"
	"src/widgets/flow_layout.cpp"
	"src/widgets/flow_layout.hpp"
	"src/widgets/focus_scroller.cpp"
	"src/widgets/focus_scroller.hpp"
	"src/widgets/line_panel.cpp"
	"src/widgets/line_panel.hpp"
	"src/widgets/person_id_field.cpp"
	"src/widgets/person_id_field.hpp"
	"src/widgets/pictures_field.cpp"
	"src/widgets/pictures_field.hpp"
	"src/widgets/qt_indexes.hpp"
	"src/widgets/recording_field.cpp"
	"src/widgets/recording_field.hpp"
	"src/widgets/remarks_field.cpp"
	"src/widgets/remarks_field.hpp"
	"src/widgets/remove_button.hpp"
	"src/widgets/residences_field.cpp"
	"src/widgets/residences_field.hpp"
	"src/widgets/row_table.cpp"
	"src/widgets/row_table.hpp"
	"src/widgets/tag.cpp"
	"src/widgets/tag.hpp"
	"src/widgets/tag_field.cpp"
	"src/widgets/tag_field.hpp"
	"src/widgets/text_detail_field.cpp"
	"src/widgets/text_detail_field.hpp")
target_include_directories(DataEntryForm PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(DataEntryForm PUBLIC DataEntryDocument Qt6::Widgets)
ft_enable_warnings(DataEntryForm)

# The translations are embedded, so that they cannot go missing (docs/decisions/adr_0039.md). The
# target update_translations adds new texts of the code to the translation sources.
qt_add_translations(
	DataEntryForm
	TS_FILES "${PROJECT_SOURCE_DIR}/applications/translations/data_entry_de.ts"
	RESOURCE_PREFIX "/translations"
	SOURCE_TARGETS DataEntryForm
	LUPDATE_OPTIONS -locations none -no-obsolete
	LRELEASE_OPTIONS -nounfinished
	# Last, as the function takes everything after it for a target.
	OUTPUT_TARGETS DataEntryTranslations)
# The code Qt generates to embed them follows Qt's rules, not these.
set_target_properties(${DataEntryTranslations} PROPERTIES CXX_CLANG_TIDY "")

# Without a console window on Windows.
add_executable(DataEntryTool WIN32 "src/main.cpp")
target_link_libraries(DataEntryTool PRIVATE DataEntryForm)
ft_enable_warnings(DataEntryTool)
install(TARGETS DataEntryTool RUNTIME DESTINATION ".")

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
		"tests/dialogs_tests.cpp"
		"tests/dialogs_tests.hpp"
		"tests/fake_user_questions.hpp"
		"tests/form_main.cpp"
		"tests/form_test_support.hpp"
		"tests/keeping_entered_data_tests.cpp"
		"tests/keeping_entered_data_tests.hpp"
		"tests/main_window_tests.cpp"
		"tests/main_window_tests.hpp"
		"tests/runtime_dependencies_tests.cpp"
		"tests/runtime_dependencies_tests.hpp")

	# Qt Test only simulates input (docs/decisions/adr_0036.md).
	target_link_libraries(
		DataEntryFormTests PRIVATE DataEntryForm Qt6::Test FamilyTree::TestSupport)
	ft_enable_warnings(DataEntryFormTests)
	ft_clang_tidy_for_tests(DataEntryFormTests)

	add_test(NAME DataEntryFormTests COMMAND DataEntryFormTests)

	# End-to-end tests from the scenarios of the features. They are here instead of in
	# tests/end_to_end/, as those are built without Qt too.
	add_executable(
		DataEntryEndToEndTests
		"tests/end_to_end/changed_meanwhile_tests.cpp"
		"tests/end_to_end/changed_meanwhile_tests.hpp"
		"tests/end_to_end/correcting_tests.cpp"
		"tests/end_to_end/correcting_tests.hpp"
		"tests/end_to_end/data_entry_tool.cpp"
		"tests/end_to_end/data_entry_tool.hpp"
		"tests/end_to_end/editing_lists_tests.cpp"
		"tests/end_to_end/editing_lists_tests.hpp"
		"tests/end_to_end/entering_tests.cpp"
		"tests/end_to_end/entering_tests.hpp"
		"tests/end_to_end/main.cpp"
		"tests/end_to_end/person_file_support.hpp")
	target_link_libraries(
		DataEntryEndToEndTests PRIVATE DataEntryForm Qt6::Test FamilyTree::TestSupport)
	ft_enable_warnings(DataEntryEndToEndTests)
	ft_clang_tidy_for_tests(DataEntryEndToEndTests)

	add_test(NAME DataEntryEndToEndTests COMMAND DataEntryEndToEndTests)
endif()
