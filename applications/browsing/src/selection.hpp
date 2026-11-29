#pragma once

// What the main window shows of the selected Person (docs/decisions/adr_0043.md), filled by the
// Mediator.

#include "card_content.hpp"
#include "person.hpp"

#include <optional>
#include <vector>

struct SelectedPerson {
	Person person;
	CardContent card;
	std::vector<Relation> relations;
	// The cards of the other Persons of the Relations, sorted by Person Id.
	std::vector<CardContent> relatives;
};

struct Selection {
	// Nothing while nobody is selected.
	std::optional<SelectedPerson> selected;
	bool canGoBack = false;
	bool canGoForward = false;
};
