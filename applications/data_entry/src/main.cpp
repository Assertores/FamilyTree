// The Data Entry Tool (docs/architecture.md#data-entry-tool).

#include "dialog_questions.hpp"
#include "german_translations.hpp"
#include "mediator.hpp"

#include <QApplication>
#include <QCoreApplication>

int
main(int argc, char** argv) { // NOLINT(misc-const-correctness): main must take char**
	const QApplication application(argc, argv);
	// Before the first window, which takes its texts when it is built. A missing translation
	// leaves the texts in English.
	const GermanTranslations translations;
	DialogQuestions questions;
	// Not quit, which first asks every window to close: the main window would refuse it.
	const Mediator mediator(questions, [] { QCoreApplication::exit(); });
	return QApplication::exec();
}
