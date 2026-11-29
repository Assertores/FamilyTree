#pragma once

// What a card shows of its Person (docs/user_interface.md#browsing-application).

#include "person.hpp"

#include <QCoreApplication>
#include <QString>
#include <string>
#include <vector>

struct CardContent {
	PersonId person = 0;
	// The first line; empty if nothing in it is known.
	std::string name;
	// The second and the third line; empty if nothing in them is known.
	std::string birth;
	std::string death;
	// What the cards are sorted by.
	std::string firstName;
	std::string lastName;
};

CardContent MakeCardContent(const Person& aPerson);

// By last name, then first name, as German sorts them; missing ones last, and then by Person Id.
void SortCards(std::vector<CardContent>& aCards);

class CardTexts {
	Q_DECLARE_TR_FUNCTIONS(CardTexts)

public:
	// Takes the place of a name without any text.
	static QString UnknownName();
	// The name on one line, whether it is known or not.
	static QString Name(const CardContent& aContent);
};
