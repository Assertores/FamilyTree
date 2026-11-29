// The Browsing Application (docs/architecture.md#browsing-application).

#include "dialog_questions.hpp"
#include "german_translations.hpp"
#include "mediator.hpp"

#include <QApplication>
#include <QCoreApplication>
#include <QString>

int
main(int argc, char** argv) { // NOLINT(misc-const-correctness): main must take char**
	// Where the settings are kept.
	QCoreApplication::setOrganizationName(QStringLiteral("FamilyTree"));
	QCoreApplication::setApplicationName(QStringLiteral("BrowsingApplication"));
	const QApplication application(argc, argv);
	// Before the first window, which takes its texts when it is built. A missing translation
	// leaves the texts in English.
	const GermanTranslations translations;
	DialogQuestions questions;
	const Mediator mediator(questions);
	return QApplication::exec();
}
