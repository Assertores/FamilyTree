// Unit tests of the History (docs/decisions/adr_0043.md), the back and forward of
// docs/user_interface.md#main-window-1.

#include "history_tests.hpp"

#include <check.hpp>
#include <history.hpp>

#include <optional>

namespace {

// docs/features/ftr_0003.md#nobody-selected
bool
AnEmptyHistoryHasNobodySelected() {
	History history;
	CHECK(history.Selected().has_value(), false);
	CHECK(history.CanGoBack(), false);
	CHECK(history.CanGoForward(), false);
	history.Back();
	history.Forward();
	CHECK(history.Selected().has_value(), false);
	return true;
}

// docs/features/ftr_0012.md#going-back
bool
BackAndForwardGoThroughThePersonsSelected() {
	History history;
	history.Select(1);
	history.Select(2);
	history.Select(3);
	history.Back();
	CHECK(history.Selected().value(), 2);
	CHECK(history.CanGoBack(), true);
	CHECK(history.CanGoForward(), true);
	history.Forward();
	CHECK(history.Selected().value(), 3);
	CHECK(history.CanGoForward(), false);
	history.Forward();
	CHECK(history.Selected().value(), 3);
	return true;
}

// docs/decisions/adr_0043.md
bool
BackDoesNotGoPastTheFirst() {
	History history;
	history.Select(1);
	history.Select(2);
	history.Back();
	CHECK(history.CanGoBack(), false);
	history.Back();
	CHECK(history.Selected().value(), 1);
	return true;
}

// docs/decisions/adr_0043.md
bool
SelectingDropsThePersonsLeftBehind() {
	History history;
	history.Select(1);
	history.Select(2);
	history.Select(3);
	history.Back();
	history.Back();
	history.Select(4);
	CHECK(history.CanGoForward(), false);
	history.Back();
	CHECK(history.Selected().value(), 1);
	history.Forward();
	CHECK(history.Selected().value(), 4);
	return true;
}

// docs/decisions/adr_0043.md
bool
SelectingTheSelectedPersonChangesNothing() {
	History history;
	history.Select(1);
	history.Select(2);
	history.Select(3);
	history.Back();
	history.Select(2);
	CHECK(history.CanGoForward(), true);
	history.Back();
	CHECK(history.Selected().value(), 1);
	return true;
}

} // namespace

bool
HistorySuite() {
	auto result = SUITE("History");
	result &= RUN(AnEmptyHistoryHasNobodySelected);
	result &= RUN(BackAndForwardGoThroughThePersonsSelected);
	result &= RUN(BackDoesNotGoPastTheFirst);
	result &= RUN(SelectingDropsThePersonsLeftBehind);
	result &= RUN(SelectingTheSelectedPersonChangesNothing);
	return result;
}
