// Unit tests of the notice about the Runtime Dependencies of the Data Entry Tool.

#include "runtime_dependencies_tests.hpp"

#include "form_test_support.hpp"

#include <check.hpp>
#include <dialog_questions.hpp>

#include <QAction>
#include <QApplication>
#include <QLibraryInfo>
#include <QMenu>
#include <QMessageBox>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVersionNumber>
#include <QWidget>
#include <string>
#include <vector>

namespace {

using Strings = std::vector<std::string>;

QAction*
ActionShowing(const QWidget& aWindow, const QString& aMenu, const QString& aText) {
	for (const QMenu* menu : aWindow.findChildren<QMenu*>()) {
		if (menu->title() != aMenu) {
			continue;
		}
		for (QAction* action : menu->actions()) {
			if (action->text() == aText) {
				return action;
			}
		}
	}
	return nullptr;
}

// docs/requirements/req_0059.md, docs/user_interface.md#messages
bool
TheMenuHelpShowsAbout() {
	Form form;
	QAction* about =
		ActionShowing(form.mediator.Window(), QStringLiteral("Help"), QStringLiteral("About …"));
	CHECK(about != nullptr, true);
	about->trigger();
	CHECK(form.questions.log, (Strings{"ShowAbout"}));
	return true;
}

// docs/requirements/req_0059.md, docs/dependencies/dep_0001.md, docs/dependencies/dep_0010.md
bool
AboutNamesEveryRuntimeDependencyAndItsLicense() {
	QString text;
	// Reads the message box and closes it, as it waits for the user.
	QTimer closer;
	QObject::connect(&closer, &QTimer::timeout, [&text] {
		auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
		if (box != nullptr) {
			text = box->text();
			box->accept();
		}
	});
	closer.start(1);
	DialogQuestions questions;
	questions.ShowAbout();
	CHECK(text.contains(QStringLiteral("Qt ") + QLibraryInfo::version().toString()), true);
	CHECK(text.contains(QStringLiteral("GNU Lesser General Public License, version 3")), true);
	CHECK(text.contains(QStringLiteral("Microsoft Visual C++ Runtime")), true);
	CHECK(text.contains(QStringLiteral("Microsoft Software License Terms")), true);
	// docs/user_interface.md#messages: a list with one line each, without FFmpeg.
	CHECK(text.contains(QStringLiteral("This program uses:")), true);
	CHECK(text.count(QStringLiteral("<li>")), 2);
	CHECK(text.contains(QStringLiteral("FFmpeg")), false);
	CHECK(text.contains(QStringLiteral("See the \"licenses\" folder for more details.")), true);
	return true;
}

} // namespace

bool
RuntimeDependenciesSuite() {
	auto result = SUITE("RuntimeDependencies");
	result &= RUN(TheMenuHelpShowsAbout);
	result &= RUN(AboutNamesEveryRuntimeDependencyAndItsLicense);
	return result;
}
