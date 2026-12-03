// Runs the tests of the form of the Data Entry Tool on the invisible platform of Qt, and checks for
// memory leaks at the end (docs/decisions/adr_0038.md).

#include "dialogs_tests.hpp"
#include "keeping_entered_data_tests.hpp"
#include "main_window_tests.hpp"
#include "runtime_dependencies_tests.hpp"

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
	result &= KeepingEnteredDataSuite();
	result &= MainWindowSuite();
	result &= RuntimeDependenciesSuite();
	result &= DialogsSuite();
	return result;
}
