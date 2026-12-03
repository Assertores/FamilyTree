// Unit tests of the texts and the keyboard access of the main window of the Data Entry Tool. They
// build the window with the German translations installed, and read what it shows.

#include "main_window_tests.hpp"

#include "form_test_support.hpp"

#include <check.hpp>
#include <commands.hpp>
#include <german_translations.hpp>
#include <qtestkeyboard.h>
#include <qtestmouse.h>
#include <qtestsupport_widgets.h>
#include <user_questions.hpp>

#include <QAbstractButton>
#include <QAbstractItemModel>
#include <QAbstractItemView>
#include <QAction>
#include <QChar>
#include <QComboBox>
#include <QCoreApplication>
#include <QFlags>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QMenu>
#include <QMenuBar>
#include <QObject>
#include <QPlainTextEdit>
#include <QPoint>
#include <QPushButton>
#include <QRegion>
#include <QScrollArea>
#include <QScrollBar>
#include <QString>
#include <QWidget>
#include <Qt>
#include <QtTypes>
#include <algorithm>
#include <set>
#include <string>
#include <vector>

namespace {

using Strings = std::vector<std::string>;

// The German texts of the main window, docs/workspace/implementers_notes.md#data-entry-form.
const std::set<QString>&
GermanTexts() {
	static const std::set<QString> texts{
		QStringLiteral("Datei"),
		QStringLiteral("Neu"),
		QStringLiteral("Öffnen …"),
		QStringLiteral("Speichern"),
		QStringLiteral("Speichern unter …"),
		QStringLiteral("Hilfe"),
		QStringLiteral("Über …"),
		QStringLiteral("Person"),
		QStringLiteral("Personen-ID:"),
		QStringLiteral("Name"),
		QStringLiteral("Titel:"),
		QStringLiteral("Vornamen:"),
		QStringLiteral("Adelstitel:"),
		QStringLiteral("Nachnamen:"),
		QStringLiteral("Geburt und Tod"),
		QStringLiteral("Geschlecht:"),
		QStringLiteral("Geburtsdatum:"),
		QStringLiteral("Geburtsort:"),
		QStringLiteral("Sterbedatum:"),
		QStringLiteral("Sterbeort:"),
		QStringLiteral("Leben"),
		QStringLiteral("Berufe:"),
		QStringLiteral("Wohnorte:"),
		QStringLiteral("Ort"),
		QStringLiteral("von"),
		QStringLiteral("bis"),
		QStringLiteral("Bemerkungen:"),
		QStringLiteral("Medien"),
		QStringLiteral("Aufnahme:"),
		QStringLiteral("Bilder:"),
		QStringLiteral("unbekannt"),
		QStringLiteral("gibt es nicht"),
		QStringLiteral("weiblich"),
		QStringLiteral("männlich"),
		QStringLiteral("divers"),
	};
	return texts;
}

// Symbols that are no words of any language, docs/user_interface.md#data-entry-tool.
bool
IsSymbol(const QString& aText) {
	static const std::set<QString> symbols{
		QStringLiteral("+"),
		QStringLiteral("×"),
		QStringLiteral("…"),
		QStringLiteral("+ …"),
	};
	return symbols.count(aText.trimmed()) > 0;
}

// A text as shown, without the & that marks the letter of its shortcut.
QString
Shown(QString aText) {
	return aText.replace(QStringLiteral("&&"), QStringLiteral("\x01"))
		.remove(QChar('&'))
		.replace(QStringLiteral("\x01"), QStringLiteral("&"));
}

// The letter of the shortcut of a text, or nothing.
QChar
ShortcutLetter(const QString& aText) {
	for (qsizetype index = 0; index + 1 < aText.size(); ++index) {
		if (aText.at(index) != QChar('&')) {
			continue;
		}
		if (aText.at(index + 1) == QChar('&')) {
			++index;
			continue;
		}
		return aText.at(index + 1).toLower();
	}
	return {};
}

bool
IsWithinComboBox(const QWidget& aWidget) {
	for (const QWidget* parent = aWidget.parentWidget(); parent != nullptr;
		 parent = parent->parentWidget()) {
		if (qobject_cast<const QComboBox*>(parent) != nullptr) {
			return true;
		}
	}
	return false;
}

// A part Qt creates for itself, which the user does not operate by keyboard: the header of a table,
// the button in the corner of its headers, and the button of a menu bar for menus that do not fit.
bool
IsInternalToQt(const QWidget& aWidget) {
	return qobject_cast<const QHeaderView*>(&aWidget) != nullptr
		   || aWidget.inherits("QTableCornerButton")
		   || (qobject_cast<const QAbstractButton*>(&aWidget) != nullptr
			   && qobject_cast<const QMenuBar*>(aWidget.parentWidget()) != nullptr);
}

// Every text the window shows, as shown.
std::set<QString>
VisibleTexts(const QWidget& aWindow) {
	std::set<QString> texts;
	const auto add = [&texts](const QString& aText) {
		if (!aText.isEmpty()) {
			texts.insert(Shown(aText));
		}
	};
	for (const QLabel* label : aWindow.findChildren<QLabel*>()) {
		add(label->text());
	}
	for (const QAbstractButton* button : aWindow.findChildren<QAbstractButton*>()) {
		add(button->text());
	}
	for (const QLineEdit* field : aWindow.findChildren<QLineEdit*>()) {
		add(field->placeholderText());
	}
	for (const QPlainTextEdit* field : aWindow.findChildren<QPlainTextEdit*>()) {
		add(field->placeholderText());
	}
	for (const QComboBox* box : aWindow.findChildren<QComboBox*>()) {
		for (int index = 0; index < box->count(); ++index) {
			add(box->itemText(index));
		}
	}
	for (const QAbstractItemView* view : aWindow.findChildren<QAbstractItemView*>()) {
		const QAbstractItemModel* model = view->model();
		if (model == nullptr || IsWithinComboBox(*view)) {
			continue;
		}
		for (int column = 0; column < model->columnCount(); ++column) {
			add(model->headerData(column, Qt::Horizontal).toString());
		}
	}
	for (const QMenu* menu : aWindow.findChildren<QMenu*>()) {
		add(menu->title());
		for (const QAction* action : menu->actions()) {
			add(action->text());
		}
	}
	return texts;
}

Strings
ToStrings(const std::set<QString>& aTexts) {
	Strings result;
	for (const QString& text : aTexts) {
		result.push_back(text.toStdString());
	}
	return result;
}

// The labels of the window by their text as shown.
const QLabel*
LabelShowing(const QWidget& aWindow, const QString& aText) {
	for (const QLabel* label : aWindow.findChildren<QLabel*>()) {
		if (Shown(label->text()) == aText) {
			return label;
		}
	}
	return nullptr;
}

// docs/requirements/req_0046.md, docs/requirements/req_0004.md,
// docs/features/ftr_0007.md#german-user-interface
bool
ShowsEveryTextOfTheMainWindowInGerman() {
	const GermanTranslations translations;
	CHECK(translations.Installed(), true);
	Form form;
	const std::set<QString> shown = VisibleTexts(form.mediator.Window());
	std::set<QString> missing;
	for (const QString& text : GermanTexts()) {
		if (shown.count(text) == 0) {
			missing.insert(text);
		}
	}
	CHECK(ToStrings(missing), Strings{});
	std::set<QString> notGerman;
	for (const QString& text : shown) {
		if (GermanTexts().count(text) == 0 && !IsSymbol(text)) {
			notGerman.insert(text);
		}
	}
	CHECK(ToStrings(notGerman), Strings{});
	return true;
}

// docs/requirements/req_0057.md, docs/user_interface.md#principles
bool
EveryLabelOfAFieldLeadsToItWithALetterOfItsOwn() {
	const GermanTranslations translations;
	Form form;
	const QWidget& window = form.mediator.Window();
	Strings withoutShortcut;
	std::set<QChar> letters;
	Strings sharedLetter;
	for (const QString& text : GermanTexts()) {
		if (!text.endsWith(QChar(':'))) {
			continue;
		}
		const QLabel* label = LabelShowing(window, text);
		if (label == nullptr || label->buddy() == nullptr
			|| ShortcutLetter(label->text()).isNull()) {
			withoutShortcut.push_back(text.toStdString());
			continue;
		}
		if (!letters.insert(ShortcutLetter(label->text())).second) {
			sharedLetter.push_back(text.toStdString());
		}
	}
	CHECK(withoutShortcut, Strings{});
	CHECK(sharedLetter, Strings{});
	return true;
}

// docs/requirements/req_0057.md, docs/user_interface.md#principles
bool
TabReachesEveryFieldAndButton() {
	Form form;
	const QWidget& window = form.mediator.Window();
	std::vector<const QWidget*> fields;
	for (const QWidget* widget : window.findChildren<QWidget*>()) {
		const bool isField = qobject_cast<const QLineEdit*>(widget) != nullptr
							 || qobject_cast<const QComboBox*>(widget) != nullptr
							 || qobject_cast<const QPlainTextEdit*>(widget) != nullptr
							 || qobject_cast<const QAbstractItemView*>(widget) != nullptr
							 || qobject_cast<const QAbstractButton*>(widget) != nullptr;
		if (isField && !IsWithinComboBox(*widget) && !IsInternalToQt(*widget)) {
			fields.push_back(widget);
		}
	}
	// The form has fields, so that an empty window does not pass.
	CHECK(fields.empty(), false);
	Strings unreachable;
	for (const QWidget* field : fields) {
		if (!QFlags(field->focusPolicy()).testFlag(Qt::TabFocus)) {
			unreachable.push_back(
				field->metaObject()->className() + std::string(" ")
				+ field->objectName().toStdString());
		}
	}
	CHECK(unreachable, Strings{});
	return true;
}

// Tab reaches the × of every tag in the order shown, and then the field after the tags, also once
// tags were added. docs/requirements/req_0057.md, docs/user_interface.md#principles
bool
TabReachesTheTagsInTheOrderShown() {
	Form form;
	QWidget& window = form.mediator.Window();
	window.activateWindow();
	CHECK(QTest::qWaitForWindowActive(&window), true);
	const QLabel* label = LabelShowing(window, QStringLiteral("First Names:"));
	CHECK(label != nullptr, true);
	QWidget* input = label->buddy();
	const QLabel* before = LabelShowing(window, QStringLiteral("Title:"));
	const QLabel* after = LabelShowing(window, QStringLiteral("Title of Nobility:"));
	CHECK(before != nullptr && after != nullptr, true);
	input->setFocus();
	for (const char* name : {"Anna", "Maria", "Rosa"}) {
		QTest::keyClicks(input, QString::fromLatin1(name));
		QTest::keyClick(input, Qt::Key_Return);
	}
	before->buddy()->setFocus();
	// The check box of the title, then the first names until the title of nobility.
	QTest::keyClick(window.focusWidget(), Qt::Key_Tab);
	QTest::keyClick(window.focusWidget(), Qt::Key_Tab);
	std::vector<int> buttonPositions;
	for (int count = 0; count < 3; ++count) {
		const QWidget* focused = window.focusWidget();
		CHECK(qobject_cast<const QAbstractButton*>(focused) != nullptr, true);
		CHECK(input->parentWidget()->isAncestorOf(focused), true);
		buttonPositions.push_back(focused->mapTo(&window, QPoint()).x());
		QTest::keyClick(window.focusWidget(), Qt::Key_Tab);
	}
	CHECK(std::is_sorted(buttonPositions.begin(), buttonPositions.end()), true);
	CHECK(window.focusWidget() == input, true);
	QTest::keyClick(window.focusWidget(), Qt::Key_Tab);
	CHECK(window.focusWidget() == after->buddy(), true);
	return true;
}

// A form that is too low for its fields.
class LowForm : public Form {
public:
	LowForm() {
		constexpr int width = 720;
		constexpr int height = 300;
		Window().resize(width, height);
		Window().activateWindow();
		QCoreApplication::processEvents();
	}

	[[nodiscard]] QWidget& Window() { return mediator.Window(); }
	[[nodiscard]] QScrollArea& Area() { return *Window().findChild<QScrollArea*>(); }
	[[nodiscard]] QScrollBar& ScrollBar() { return *Area().verticalScrollBar(); }
	// The field with the label.
	[[nodiscard]] QWidget* Input(const char* aLabel) {
		const QLabel* label = LabelShowing(Window(), QString::fromUtf8(aLabel));
		return label == nullptr ? nullptr : label->buddy();
	}
};

// docs/requirements/req_0057.md, docs/user_interface.md#principles
bool
AFieldReachedWithItsLetterIsScrolledIntoView() {
	const GermanTranslations translations;
	LowForm form;
	CHECK(QTest::qWaitForWindowActive(&form.Window()), true);
	const QLabel* label = LabelShowing(form.Window(), QStringLiteral("Bemerkungen:"));
	CHECK(label != nullptr, true);
	const QWidget* field = label->buddy();
	CHECK(field->visibleRegion().isEmpty(), true);
	QTest::keyClick(&form.Window(), ShortcutLetter(label->text()).toLatin1(), Qt::AltModifier);
	CHECK(field->hasFocus(), true);
	CHECK(field->visibleRegion().isEmpty(), false);
	return true;
}

// docs/user_interface.md#principles: a click does not scroll, as it would miss what moves away.
bool
AFieldThatIsPressedDoesNotMove() {
	LowForm form;
	CHECK(QTest::qWaitForWindowActive(&form.Window()), true);
	QWidget* field = form.Input("Title:");
	QScrollBar& bar = form.ScrollBar();
	// Only the lower half of the field is visible.
	bar.setValue(field->mapTo(form.Area().widget(), QPoint()).y() + (field->height() / 2));
	const int before = bar.value();
	CHECK(before > 0, true);
	QTest::mouseClick(
		field,
		Qt::LeftButton,
		Qt::NoModifier,
		QPoint(field->width() / 2, field->height() - 2));
	CHECK(field->hasFocus(), true);
	CHECK(bar.value(), before);
	return true;
}

// docs/user_interface.md#principles: the cell of a new row, which is added below the others.
bool
TheCellOfANewRowIsScrolledIntoView() {
	LowForm form;
	CHECK(QTest::qWaitForWindowActive(&form.Window()), true);
	const QWidget* table = form.Input("Places of Residence:");
	auto* add = table->parentWidget()->findChild<QPushButton*>();
	CHECK(add != nullptr, true);
	for (int row = 0; row < 20; ++row) {
		QTest::mouseClick(add, Qt::LeftButton);
		QCoreApplication::processEvents();
		const QWidget* editor = form.Window().focusWidget();
		CHECK(qobject_cast<const QLineEdit*>(editor) != nullptr, true);
		CHECK(table->isAncestorOf(editor), true);
		CHECK(editor->visibleRegion().isEmpty(), false);
	}
	return true;
}

// docs/user_interface.md#main-window: also if the window is not active, as after a dialog.
bool
AnotherPersonStartsAtTheTop() {
	LowForm form;
	CHECK(QTest::qWaitForWindowActive(&form.Window()), true);
	QWidget* remarks = form.Input("Remarks:");
	const QWidget* personId = form.Input("Person ID:");
	remarks->setFocus();
	QWidget other;
	other.show();
	other.activateWindow();
	CHECK(QTest::qWaitForWindowActive(&other), true);
	form.ScrollBar().setValue(form.ScrollBar().maximum());
	CHECK(personId->visibleRegion().isEmpty(), true);
	form.Run<NewCommand>();
	CHECK(form.Window().focusWidget() == personId, true);
	CHECK(personId->visibleRegion().isEmpty(), false);
	// Nothing was entered by leaving the field.
	CHECK(form.IsDirty(), false);
	return true;
}

// docs/user_interface.md#main-window: what was being entered when the data collector discards it is
// not entered for the other Person.
bool
WhatWasDiscardedIsNotEnteredForAnotherPerson() {
	for (const char* label :
		 {"Title:", "First Names:", "Gender:", "Places of Residence:", "Remarks:"}) {
		LowForm form;
		CHECK(QTest::qWaitForWindowActive(&form.Window()), true);
		QWidget* field = form.Input(label);
		field->setFocus();
		auto* add = field->parentWidget()->findChild<QPushButton*>();
		if (add != nullptr) {
			add->click();
		}
		QTest::keyClicks(form.Window().focusWidget(), QStringLiteral("text"));
		form.questions.unsavedAnswers.push_back(UnsavedAnswer::Discard);
		form.Run<NewCommand>();
		QCoreApplication::processEvents();
		CHECK(form.questions.log, (Strings{"AskUnsavedChanges new person"}));
		CHECK(form.IsDirty(), false);
		CHECK(form.Window().focusWidget() == form.Input("Person ID:"), true);
	}
	return true;
}

} // namespace

bool
MainWindowSuite() {
	auto result = SUITE("MainWindow");
	result &= RUN(ShowsEveryTextOfTheMainWindowInGerman);
	result &= RUN(EveryLabelOfAFieldLeadsToItWithALetterOfItsOwn);
	result &= RUN(TabReachesEveryFieldAndButton);
	result &= RUN(TabReachesTheTagsInTheOrderShown);
	result &= RUN(AFieldReachedWithItsLetterIsScrolledIntoView);
	result &= RUN(AFieldThatIsPressedDoesNotMove);
	result &= RUN(TheCellOfANewRowIsScrolledIntoView);
	result &= RUN(AnotherPersonStartsAtTheTop);
	result &= RUN(WhatWasDiscardedIsNotEnteredForAnotherPerson);
	return result;
}
