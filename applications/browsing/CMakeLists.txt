# The Browsing Application.

# The parts without a window, so that the tests can use them: the Context adapter, the only part
# that knows the Library (docs/decisions/adr_0043.md), and the History.
add_library(
	BrowsingCore STATIC
	"src/context_adapter.cpp"
	"src/context_adapter.hpp"
	"src/detail.hpp"
	"src/history.cpp"
	"src/history.hpp"
	"src/person.hpp")
target_include_directories(BrowsingCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(BrowsingCore PRIVATE FamilyTree::FamilyTree)
ft_enable_warnings(BrowsingCore)

# The window: the Mediator, the commands and the widgets, without main, so that the tests can use it.
add_library(
	BrowsingWindow STATIC
	"src/card_content.cpp"
	"src/card_content.hpp"
	"src/command.hpp"
	"src/commands.cpp"
	"src/commands.hpp"
	"src/dialog_questions.cpp"
	"src/dialog_questions.hpp"
	"src/family_tree_layout.cpp"
	"src/family_tree_layout.hpp"
	"src/family_tree_layout/graph.cpp"
	"src/family_tree_layout/graph.hpp"
	"src/family_tree_layout/lines.cpp"
	"src/family_tree_layout/lines.hpp"
	"src/family_tree_layout/ordering.cpp"
	"src/family_tree_layout/ordering.hpp"
	"src/family_tree_layout/spacing.cpp"
	"src/family_tree_layout/spacing.hpp"
	"src/german_translations.cpp"
	"src/german_translations.hpp"
	"src/main_window.cpp"
	"src/main_window.hpp"
	"src/mediator.cpp"
	"src/mediator.hpp"
	"src/qt_conversions.cpp"
	"src/qt_conversions.hpp"
	"src/relations_layout.cpp"
	"src/relations_layout.hpp"
	"src/selection.hpp"
	"src/user_questions.hpp"
	"src/warnings_window.cpp"
	"src/warnings_window.hpp"
	"src/widgets/card.cpp"
	"src/widgets/card.hpp"
	"src/widgets/colors.hpp"
	"src/widgets/details_part.cpp"
	"src/widgets/details_part.hpp"
	"src/widgets/elided_label.cpp"
	"src/widgets/elided_label.hpp"
	"src/widgets/family_tree_card.cpp"
	"src/widgets/family_tree_card.hpp"
	"src/widgets/family_tree_part.cpp"
	"src/widgets/family_tree_part.hpp"
	"src/widgets/family_tree_view.cpp"
	"src/widgets/family_tree_view.hpp"
	"src/widgets/flow_layout.cpp"
	"src/widgets/flow_layout.hpp"
	"src/widgets/focus_scroller.cpp"
	"src/widgets/focus_scroller.hpp"
	"src/widgets/line_panel.cpp"
	"src/widgets/line_panel.hpp"
	"src/widgets/media_part.cpp"
	"src/widgets/media_part.hpp"
	"src/widgets/must_match.cpp"
	"src/widgets/must_match.hpp"
	"src/widgets/navigation_part.cpp"
	"src/widgets/navigation_part.hpp"
	"src/widgets/notice_part.cpp"
	"src/widgets/notice_part.hpp"
	"src/widgets/overlay_button.cpp"
	"src/widgets/overlay_button.hpp"
	"src/widgets/picture_view.cpp"
	"src/widgets/picture_view.hpp"
	"src/widgets/player_part.cpp"
	"src/widgets/player_part.hpp"
	"src/widgets/qt_indexes.hpp"
	"src/widgets/relations_canvas.cpp"
	"src/widgets/relations_canvas.hpp"
	"src/widgets/relations_part.cpp"
	"src/widgets/relations_part.hpp"
	"src/widgets/remove_button.hpp"
	"src/widgets/search_part.cpp"
	"src/widgets/search_part.hpp"
	"src/widgets/tag.cpp"
	"src/widgets/tag.hpp"
	"src/widgets/tag_field.cpp"
	"src/widgets/tag_field.hpp")
target_include_directories(BrowsingWindow PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(
	BrowsingWindow PUBLIC BrowsingCore Qt6::Concurrent Qt6::Multimedia Qt6::Widgets)
ft_enable_warnings(BrowsingWindow)

# The translations are embedded, so that they cannot go missing (docs/decisions/adr_0039.md). The
# target update_translations adds new texts of the code to the translation sources.
qt_add_translations(
	BrowsingWindow
	TS_FILES "${PROJECT_SOURCE_DIR}/applications/translations/browsing_de.ts"
	RESOURCE_PREFIX "/translations"
	SOURCE_TARGETS BrowsingWindow
	LUPDATE_OPTIONS -locations none -no-obsolete
	LRELEASE_OPTIONS -nounfinished
	# Last, as the function takes everything after it for a target.
	OUTPUT_TARGETS BrowsingTranslations)
# The code Qt generates to embed them follows Qt's rules, not these.
set_target_properties(${BrowsingTranslations} PROPERTIES CXX_CLANG_TIDY "")

# Without a console window on Windows.
add_executable(BrowsingApplication WIN32 "src/main.cpp")
target_link_libraries(BrowsingApplication PRIVATE BrowsingWindow)
ft_enable_warnings(BrowsingApplication)
install(TARGETS BrowsingApplication RUNTIME DESTINATION ".")

if(BUILD_TESTING)
	add_executable(
		BrowsingTests
		"tests/context_adapter_tests.cpp"
		"tests/context_adapter_tests.hpp"
		"tests/disk_folder.hpp"
		"tests/history_tests.cpp"
		"tests/history_tests.hpp"
		"tests/main.cpp")
	target_link_libraries(BrowsingTests PRIVATE BrowsingCore FamilyTree::TestSupport)
	target_compile_definitions(
		BrowsingTests PRIVATE FT_TEST_DATA="${PROJECT_SOURCE_DIR}/tests/data")
	ft_enable_warnings(BrowsingTests)
	ft_clang_tidy_for_tests(BrowsingTests)

	add_test(NAME BrowsingTests COMMAND BrowsingTests)

	# The tests of the window, apart from the others, as they need a QApplication.
	add_executable(
		BrowsingWindowTests
		"tests/card_content_tests.cpp"
		"tests/card_content_tests.hpp"
		"tests/dialogs_tests.cpp"
		"tests/dialogs_tests.hpp"
		"tests/disk_folder.hpp"
		"tests/fake_user_questions.hpp"
		"tests/family_tree_layout_tests.cpp"
		"tests/family_tree_layout_tests.hpp"
		"tests/family_tree_tests.cpp"
		"tests/family_tree_tests.hpp"
		"tests/main_window_tests.cpp"
		"tests/main_window_tests.hpp"
		"tests/media_tests.cpp"
		"tests/media_tests.hpp"
		"tests/opening_tests.cpp"
		"tests/opening_tests.hpp"
		"tests/player_tests.cpp"
		"tests/player_tests.hpp"
		"tests/relations_layout_tests.cpp"
		"tests/relations_layout_tests.hpp"
		"tests/search_tests.cpp"
		"tests/search_tests.hpp"
		"tests/selected_person_tests.cpp"
		"tests/selected_person_tests.hpp"
		"tests/system_leaks.cpp"
		"tests/url_receiver.hpp"
		"tests/window_main.cpp"
		"tests/window_test_support.hpp")
	# Receives what the window would open with the operating system. It is the only class of the
	# tests with a slot; the code moc generates for it follows Qt's rules, not these.
	qt_wrap_cpp(theUrlReceiverMoc "tests/url_receiver.hpp")
	add_library(BrowsingUrlReceiver STATIC "tests/url_receiver.hpp" ${theUrlReceiverMoc})
	target_link_libraries(BrowsingUrlReceiver PUBLIC Qt6::Gui)
	set_target_properties(BrowsingUrlReceiver PROPERTIES CXX_CLANG_TIDY "")

	# Qt Test only simulates input (docs/decisions/adr_0036.md).
	target_link_libraries(
		BrowsingWindowTests
		PRIVATE BrowsingWindow BrowsingUrlReceiver Qt6::Test FamilyTree::TestSupport)
	target_compile_definitions(
		BrowsingWindowTests PRIVATE FT_TEST_DATA="${PROJECT_SOURCE_DIR}/tests/data")
	ft_enable_warnings(BrowsingWindowTests)
	ft_clang_tidy_for_tests(BrowsingWindowTests)

	add_test(NAME BrowsingWindowTests COMMAND BrowsingWindowTests)

	# End-to-end tests from the scenarios of the features, in the window. They are here instead of in
	# tests/end_to_end/, as those are built without Qt too.
	add_executable(
		BrowsingEndToEndTests
		"tests/disk_folder.hpp"
		"tests/end_to_end/browsing_application.cpp"
		"tests/end_to_end/browsing_application.hpp"
		"tests/end_to_end/details_tests.cpp"
		"tests/end_to_end/details_tests.hpp"
		"tests/end_to_end/family_tree_tests.cpp"
		"tests/end_to_end/family_tree_tests.hpp"
		"tests/end_to_end/main.cpp"
		"tests/end_to_end/opening_tests.cpp"
		"tests/end_to_end/opening_tests.hpp"
		"tests/end_to_end/pictures_tests.cpp"
		"tests/end_to_end/pictures_tests.hpp"
		"tests/end_to_end/relations_tests.cpp"
		"tests/end_to_end/relations_tests.hpp"
		"tests/end_to_end/searching_tests.cpp"
		"tests/end_to_end/searching_tests.hpp"
		"tests/end_to_end/stories_tests.cpp"
		"tests/end_to_end/stories_tests.hpp"
		"tests/system_leaks.cpp")
	target_include_directories(
		BrowsingEndToEndTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
	target_compile_definitions(
		BrowsingEndToEndTests PRIVATE FT_TEST_DATA="${PROJECT_SOURCE_DIR}/tests/data")
	target_link_libraries(
		BrowsingEndToEndTests
		PRIVATE BrowsingWindow BrowsingUrlReceiver Qt6::Test FamilyTree::TestSupport)
	ft_enable_warnings(BrowsingEndToEndTests)
	ft_clang_tidy_for_tests(BrowsingEndToEndTests)

	add_test(NAME BrowsingEndToEndTests COMMAND BrowsingEndToEndTests)
endif()
