#pragma once

// The tab Search (docs/user_interface.md#main-window-1): a field for each Detail, and the cards of
// the Persons found by the last search.

#include "card_content.hpp"
#include "person.hpp"
#include "selection.hpp"

#include <QCoreApplication>
#include <QString>
#include <QWidget>
#include <optional>
#include <vector>

class Card;
class Mediator;
class MustMatch;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class TagField;

class SearchPart : public QWidget {
	Q_DECLARE_TR_FUNCTIONS(SearchPart)

public:
	explicit SearchPart(Mediator& aMediator);

	// Empties the fields, and lists nobody, as before the first search.
	void Clear();
	// Highlights the card of the selected Person.
	void ShowSelected(const Selection& aSelection);

private:
	QWidget* PrivNewForm();
	QWidget* PrivNewList();
	QLineEdit* PrivAddText(QGridLayout& aLayout, const QString& aLabel);
	TagField* PrivAddTags(QGridLayout& aLayout, const QString& aLabel);
	[[nodiscard]] std::vector<QLineEdit*> PrivTexts() const;
	[[nodiscard]] std::vector<TagField*> PrivTags() const;
	void PrivUpdateEntryCount();
	void PrivSearch();
	[[nodiscard]] Person PrivPrototype() const;
	void PrivShowFound(const std::vector<CardContent>& aFound);
	// Instead of the cards before.
	void PrivShowCards(const std::vector<CardContent>& aContents);

	Mediator& myMediator;
	QLineEdit* myTitle = nullptr;
	TagField* myFirstNames = nullptr;
	QLineEdit* myTitleOfNobility = nullptr;
	TagField* myLastNames = nullptr;
	QLineEdit* myGender = nullptr;
	QLineEdit* myDateOfBirth = nullptr;
	QLineEdit* myPlaceOfBirth = nullptr;
	QLineEdit* myDateOfDeath = nullptr;
	QLineEdit* myPlaceOfDeath = nullptr;
	TagField* myProfessions = nullptr;
	TagField* myPlacesOfResidence = nullptr;
	QLineEdit* myRemarks = nullptr;
	MustMatch* myMustMatch = nullptr;
	QPushButton* mySearchButton = nullptr;
	QScrollArea* myFormArea = nullptr;
	// How many Persons were found.
	QLabel* myCount = nullptr;
	QScrollArea* myListArea = nullptr;
	std::vector<Card*> myCards;
	std::optional<PersonId> mySelected;
};
