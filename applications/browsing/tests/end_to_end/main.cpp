// Runs the end-to-end tests of the Browsing Application on the invisible platform of Qt, one suite
// per feature, and checks for memory leaks at the end (docs/decisions/adr_0035.md).

#include "details_tests.hpp"
#include "family_tree_tests.hpp"
#include "opening_tests.hpp"
#include "pictures_tests.hpp"
#include "relations_tests.hpp"
#include "searching_tests.hpp"
#include "stories_tests.hpp"

#include <check.hpp>

#include <QApplication>
#include <QByteArray>
#include <QCoreApplication>
#include <QSettings>
#include <QString>
#include <QTemporaryDir>
#include <QtEnvironmentVariables>

int
main(int argc, char** argv) { // NOLINT(misc-const-correctness): main must take char**
	// The windows are built, but never shown on a screen.
	qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
	// Qt gets only the name of the program, as the first argument selects the tests.
	int qtArgumentCount = 1;
	const QApplication application(qtArgumentCount, argv);
	// The folder opened last is remembered, but not where the user of this computer has it.
	const QTemporaryDir settings;
	QSettings::setDefaultFormat(QSettings::IniFormat);
	QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
	QCoreApplication::setOrganizationName(QStringLiteral("FamilyTree"));
	// After the application, so that the leak check runs while the application still exists.
	auto result = SETUP(argc, argv);
	result &= OpeningSuite();
	result &= SearchingSuite();
	result &= DetailsSuite();
	result &= RelationsSuite();
	result &= FamilyTreeSuite();
	result &= StoriesSuite();
	result &= PicturesSuite();
	return result;
}
