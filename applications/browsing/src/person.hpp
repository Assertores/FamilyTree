#pragma once

// What the Context adapter returns: the types of the C API as C++ types of the same structure
// (docs/decisions/adr_0043.md), copies that stay valid whatever happens to the Context.

#include "detail.hpp"

#include <cstdint>
#include <string>
#include <vector>

using PersonId = long long;

struct Residence {
	std::string name;
	std::string startDate;
	std::string endDate;
};

struct Person {
	PersonId id = 0;
	Detail<std::string> title;
	Detail<std::vector<std::string>> firstNames;
	Detail<std::string> titleOfNobility;
	Detail<std::vector<std::string>> lastNames;
	Detail<std::string> gender;
	Detail<std::string> dateOfBirth;
	Detail<std::string> placeOfBirth;
	Detail<std::string> dateOfDeath;
	Detail<std::string> placeOfDeath;
	Detail<std::vector<std::string>> professions;
	Detail<std::vector<Residence>> placesOfResidence;
	// One text per line.
	Detail<std::vector<std::string>> remarks;
};

enum class RelationType : std::uint8_t { Unrestricted, StrictlyLower, StrictlyHigher };

struct Relation {
	PersonId first = 0;
	PersonId second = 0;
	RelationType type = RelationType::Unrestricted;
	std::string relationship;
	std::string startDate;
	std::string endDate;
};

// Parents together with all the Children they have in common.
struct Family {
	std::vector<PersonId> parents;
	std::vector<PersonId> children;
};
