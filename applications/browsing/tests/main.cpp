// Runs the tests of the parts of the Browsing Application that need no window, and checks for
// memory leaks at the end.

#include "context_adapter_tests.hpp"
#include "history_tests.hpp"

#include <check.hpp>

int
main(int argc, char** argv) { // NOLINT(misc-const-correctness): main must take char**
	auto result = SETUP(argc, argv);
	result &= ContextAdapterSuite();
	result &= HistorySuite();
	return result;
}
