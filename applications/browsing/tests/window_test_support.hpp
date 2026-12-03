#pragma once

// The Browsing Application as the tests of its window drive it (docs/decisions/adr_0043.md): the
// Mediator with scripted answers to the user questions, and what its window shows. The window is in
// English, unless a test installs the German translations.

#include "disk_folder.hpp"
#include "fake_user_questions.hpp"

#include <mediator.hpp>
#include <person.hpp>
#include <qtestkeyboard.h>
#include <qtestmouse.h>
#include <widgets/card.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QCoreApplication>
#include <QEvent>
#include <QLabel>
#include <QLineEdit>
#include <QString>
#include <QTabWidget>
#include <QWidget>
#include <Qt>
#include <algorithm>
#include <string>
#include <vector>

// The Mediator with the window made public, which only the tests may read.
class MediatorForTests : public Mediator {
public:
	using Mediator::Mediator;
	using Mediator::Window;
};

// Handles what is waiting, also the deletion of what is no longer shown.
inline void
HandleEvents() {
	QCoreApplication::processEvents();
	QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
	QCoreApplication::processEvents();
}

class Browser {
public:
	FakeUserQuestions questions;
	MediatorForTests mediator{questions};

	[[nodiscard]] QWidget& Window() { return mediator.Window(); }

	// Chooses the Data Folder through the menu.
	void Open(const DiskFolder& aFolder) {
		questions.dataFolders.emplace_back(aFolder.Path());
		Trigger("Open Data Folder …");
	}

	void Trigger(const char* aAction) {
		for (QAction* action : Window().findChildren<QAction*>()) {
			if (action->text() == QString::fromUtf8(aAction)) {
				action->trigger();
				break;
			}
		}
		HandleEvents();
	}

	void Press(const char* aButton) {
		QAbstractButton* button = Button(aButton);
		if (button != nullptr) {
			QTest::mouseClick(button, Qt::LeftButton);
		}
		HandleEvents();
	}

	// The visible button with the text, or the accessible name; a null pointer if there is none.
	[[nodiscard]] QAbstractButton* Button(const char* aText) {
		const QString text = QString::fromUtf8(aText);
		for (QAbstractButton* button : Window().findChildren<QAbstractButton*>()) {
			const bool isNamed = button->text() == text || button->accessibleName() == text;
			if (isNamed && button->isVisible()) {
				return button;
			}
		}
		return nullptr;
	}

	// The search field with the label; a null pointer if there is none.
	[[nodiscard]] QWidget* Field(const char* aLabel) {
		for (const QLabel* label : Window().findChildren<QLabel*>()) {
			if (label->buddy() != nullptr && label->text() == QString::fromUtf8(aLabel)) {
				return label->buddy();
			}
		}
		return nullptr;
	}

	// Types into the search field with the label, and presses Enter if aEnter.
	void Type(const char* aLabel, const char* aText, bool aEnter = false) {
		auto* field = qobject_cast<QLineEdit*>(Field(aLabel));
		if (field == nullptr) {
			return;
		}
		field->setText(field->text() + QString::fromUtf8(aText));
		if (aEnter) {
			QTest::keyClick(field, Qt::Key_Return);
		}
		HandleEvents();
	}

	// The visible labels, in the order they were made.
	[[nodiscard]] std::vector<std::string> Labels() {
		std::vector<std::string> texts;
		for (const QLabel* label : Window().findChildren<QLabel*>()) {
			if (label->isVisible() && !label->text().isEmpty()) {
				texts.push_back(label->text().toStdString());
			}
		}
		return texts;
	}

	[[nodiscard]] bool Shows(const std::string& aLabel) {
		const std::vector<std::string> labels = Labels();
		return std::find(labels.begin(), labels.end(), aLabel) != labels.end();
	}

	// The visible cards, in the order they were made, each with its lines.
	[[nodiscard]] std::vector<Card*> Cards() {
		std::vector<Card*> cards;
		for (QAbstractButton* button : Window().findChildren<QAbstractButton*>()) {
			auto* card = dynamic_cast<Card*>(button);
			if (card != nullptr && card->isVisible()) {
				cards.push_back(card);
			}
		}
		return cards;
	}

	[[nodiscard]] std::vector<PersonId> CardPersons() {
		std::vector<PersonId> persons;
		for (const Card* card : Cards()) {
			persons.push_back(card->ShownPerson());
		}
		return persons;
	}

	// The first visible card of the Person; a null pointer if there is none.
	[[nodiscard]] Card* CardOf(PersonId aPerson) {
		for (Card* card : Cards()) {
			if (card->ShownPerson() == aPerson) {
				return card;
			}
		}
		return nullptr;
	}

	void Click(PersonId aPerson) {
		Card* card = CardOf(aPerson);
		if (card != nullptr) {
			QTest::mouseClick(card, Qt::LeftButton);
		}
		HandleEvents();
	}

	[[nodiscard]] QTabWidget& Tabs() { return *Window().findChild<QTabWidget*>(); }
	[[nodiscard]] std::string OpenTab() {
		return Tabs().tabText(Tabs().currentIndex()).toStdString();
	}
	void ShowTab(const char* aName) {
		for (int index = 0; index < Tabs().count(); ++index) {
			if (Tabs().tabText(index) == QString::fromUtf8(aName)) {
				Tabs().setCurrentIndex(index);
			}
		}
		HandleEvents();
	}
};
