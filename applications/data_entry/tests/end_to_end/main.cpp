// Runs the end-to-end tests of the Data Entry Tool on the invisible platform of Qt, one suite per
// feature, and checks for memory leaks at the end (docs/decisions/adr_0035.md).

#include "changed_meanwhile_tests.hpp"
#include "correcting_tests.hpp"
#include "editing_lists_tests.hpp"
#include "entering_tests.hpp"

#include <check.hpp>

#include <QApplication>
#include <QByteArray>
#include <QtEnvironmentVariables>

int
main(int argc, char** argv) { // NOLINT(misc-const-correctness): main must take char**
	// The windows are built, but never shown on a screen.
	qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
	// Qt gets only the name of the program, as the first argument selects the tests.
	int qtArgumentCount = 1;
	const QApplication application(qtArgumentCount, argv);
	// After the application, so that the leak check runs while the application still exists.
	auto result = SETUP(argc, argv);
	result &= EnteringSuite();
	result &= CorrectingSuite();
	result &= EditingListsSuite();
	result &= ChangedMeanwhileSuite();
	return result;
}
