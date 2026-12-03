#pragma once

// What the main window shows of the selected Person (docs/decisions/adr_0043.md), filled by the
// Mediator.

#include "card_content.hpp"
#include "person.hpp"

#include <optional>
#include <string>
#include <vector>

struct SelectedPerson {
	Person person;
	CardContent card;
	std::vector<Relation> relations;
	// The cards of the other Persons of the Relations, sorted by Person Id.
	std::vector<CardContent> relatives;
	// The paths of the Pictures whose files exist; whether there is a Recording is on the card
	// (docs/decisions/adr_0048.md).
	std::vector<std::string> pictures;
};

struct Selection {
	// Nothing while nobody is selected.
	std::optional<SelectedPerson> selected;
	bool canGoBack = false;
	bool canGoForward = false;
};
