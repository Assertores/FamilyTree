// Unit tests of what a card shows of its Person (docs/user_interface.md#browsing-application), and
// of the order of the cards.

#include "card_content_tests.hpp"

#include <card_content.hpp>
#include <check.hpp>
#include <detail.hpp>
#include <person.hpp>

#include <string>
#include <vector>

namespace {

using Strings = std::vector<std::string>;
using Ids = std::vector<PersonId>;
using Text = Detail<std::string>;
using List = Detail<Strings>;

CardContent
Named(PersonId aPerson, const std::string& aFirstName, const std::string& aLastName) {
	Person person;
	person.id = aPerson;
	if (!aFirstName.empty()) {
		person.firstNames = List::Given({aFirstName});
	}
	if (!aLastName.empty()) {
		person.lastNames = List::Given({aLastName});
	}
	return MakeCardContent(person, false);
}

Ids
Sorted(std::vector<CardContent> aCards) {
	SortCards(aCards);
	Ids persons;
	for (const CardContent& card : aCards) {
		persons.push_back(card.person);
	}
	return persons;
}

// docs/user_interface.md#browsing-application
bool
ShowsTheNameTheBirthAndTheDeath() {
	Person person;
	person.id = 7;
	person.title = Text::Given("Dr.");
	person.firstNames = List::Given({"Anna", "Maria"});
	person.titleOfNobility = Text::Given("von");
	person.lastNames = List::Given({"Huber", "Roth"});
	person.gender = Text::Given("weiblich");
	person.dateOfBirth = Text::Given("um 1850");
	person.placeOfBirth = Text::Given("Würzburg");
	person.dateOfDeath = Text::Given("1891");
	person.placeOfDeath = Text::Given("Hamburg");
	const CardContent content = MakeCardContent(person, false);
	CHECK(content.person, 7);
	CHECK(content.name, "Dr. Anna von Huber");
	CHECK(content.birth, "* um 1850, Würzburg");
	CHECK(content.death, "† 1891, Hamburg");
	return true;
}

// docs/features/ftr_0003.md#a-card-with-missing-parts
bool
LeavesOutWhatHasNoText() {
	Person person;
	person.title = Text::KnownNotToExist();
	person.firstNames = List::Given({"", "Maria"});
	person.lastNames = List::Given({"Huber"});
	person.placeOfBirth = Text::Given("Würzburg");
	person.dateOfDeath = Text::KnownNotToExist();
	CardContent content = MakeCardContent(person, false);
	CHECK(content.name, "Huber");
	CHECK(content.birth, "* Würzburg");
	CHECK(content.death, "");
	person.dateOfDeath = Text::Given("1891");
	content = MakeCardContent(person, false);
	CHECK(content.death, "† 1891");
	return true;
}

// docs/features/ftr_0003.md#a-card-without-a-name
bool
ANameWithoutAnyTextIsUnknown() {
	const CardContent content = Named(15, "", "");
	CHECK(content.name, "");
	CHECK(CardTexts::Name(content).toStdString(), "name unknown (15)");
	CHECK(CardTexts::Name(Named(1, "Anna", "Huber")).toStdString(), "Anna Huber");
	return true;
}

// docs/features/ftr_0005.md#seeing-who-has-a-story, docs/decisions/adr_0048.md
bool
KnowsWhetherItsPersonHasARecording() {
	Person person;
	person.firstNames = List::Given({"Anna"});
	CHECK(MakeCardContent(person, true).hasRecording, true);
	CHECK(MakeCardContent(person, false).hasRecording, false);
	return true;
}

// docs/user_interface.md#browsing-application: the first line of a Person with a Recording ends in
// a note; the name alone, which the navigation shows, does not.
bool
TheFirstLineOfAPersonWithARecordingEndsInANote() {
	CardContent content = Named(1, "Anna", "Huber");
	CHECK(CardTexts::FirstLine(content).toStdString(), "Anna Huber");
	content.hasRecording = true;
	CHECK(CardTexts::FirstLine(content).toStdString(), "Anna Huber ♪");
	CHECK(CardTexts::Name(content).toStdString(), "Anna Huber");
	CardContent unknown = Named(15, "", "");
	unknown.hasRecording = true;
	CHECK(CardTexts::FirstLine(unknown).toStdString(), "name unknown (15) ♪");
	return true;
}

// docs/features/ftr_0002.md#the-order-of-the-persons-found
bool
SortsAsGermanDoes() {
	CHECK(
		Sorted({Named(1, "", "Pohl"), Named(2, "", "Öztürk"), Named(3, "", "Müller")}),
		(Ids{3, 2, 1}));
	CHECK(
		Sorted({Named(1, "Zoe", "Huber"), Named(2, "Änne", "Huber"), Named(3, "Bert", "Huber")}),
		(Ids{2, 3, 1}));
	return true;
}

// docs/user_interface.md#main-window-1
bool
MissingNamesComeLast() {
	CHECK(
		Sorted(
			{Named(1, "Anna", ""),
			 Named(2, "", "Roth"),
			 Named(3, "Karl", "Roth"),
			 Named(4, "", ""),
			 Named(5, "Anna", "Huber")}),
		(Ids{5, 3, 2, 1, 4}));
	return true;
}

// docs/user_interface.md#main-window-1
bool
EqualNamesAreSortedByPersonId() {
	CHECK(
		Sorted(
			{Named(10, "Anna", "Huber"),
			 Named(9, "Anna", "Huber"),
			 Named(2, "", ""),
			 Named(1, "", "")}),
		(Ids{9, 10, 1, 2}));
	return true;
}

} // namespace

bool
CardContentSuite() {
	auto result = SUITE("CardContent");
	result &= RUN(ShowsTheNameTheBirthAndTheDeath);
	result &= RUN(LeavesOutWhatHasNoText);
	result &= RUN(ANameWithoutAnyTextIsUnknown);
	result &= RUN(KnowsWhetherItsPersonHasARecording);
	result &= RUN(TheFirstLineOfAPersonWithARecordingEndsInANote);
	result &= RUN(SortsAsGermanDoes);
	result &= RUN(MissingNamesComeLast);
	result &= RUN(EqualNamesAreSortedByPersonId);
	return result;
}
