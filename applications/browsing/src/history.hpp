#pragma once

// The Persons selected one after the other, like the pages of a web browser
// (docs/decisions/adr_0043.md).

#include "person.hpp"

#include <cstddef>
#include <optional>
#include <vector>

class History {
public:
	// Drops the Persons that Back left behind. Selecting the selected Person changes nothing.
	void Select(PersonId aPerson);
	void Back();
	void Forward();

	// Nobody while the History is empty.
	[[nodiscard]] std::optional<PersonId> Selected() const;
	[[nodiscard]] bool CanGoBack() const;
	[[nodiscard]] bool CanGoForward() const;

private:
	std::vector<PersonId> myPersons;
	// How many of them were not left behind by Back; the last of these is the selected one.
	std::size_t myReached = 0;
};
