#include "history.hpp"

#include "person.hpp"

#include <optional>

void
History::Select(PersonId aPerson) {
	if (Selected() == aPerson) {
		return;
	}
	myPersons.resize(myReached);
	myPersons.push_back(aPerson);
	++myReached;
}

void
History::Back() {
	if (CanGoBack()) {
		--myReached;
	}
}

void
History::Forward() {
	if (CanGoForward()) {
		++myReached;
	}
}

std::optional<PersonId>
History::Selected() const {
	if (myReached == 0) {
		return std::nullopt;
	}
	return myPersons.at(myReached - 1);
}

bool
History::CanGoBack() const {
	return myReached > 1;
}

bool
History::CanGoForward() const {
	return myReached < myPersons.size();
}
