#pragma once

// The only part of the Browsing Application that knows the C API of the Library
// (docs/decisions/adr_0043.md): owns the Context, and returns copies of what it holds.

#include "person.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct FT_Context;

// How opening a Data Folder ended, whether with warnings or without.
enum class OpenResult : std::uint8_t { Opened, NotReadable, ConflictingRelations, Failed };

// A Question that warned or failed while a Data Folder was opened.
struct QuestionReport {
	// What the Question asked about, in the Data Folder; the Data Folder itself if it was that.
	std::string path;
	// As the Library wrote it.
	std::string trace;
};

struct Opening;

class ContextAdapter {
public:
	// Without a Data Folder: holds no Person, and finds none.
	ContextAdapter() = default;

	// Reads the Data Folder, given in UTF-8, with the Default Platform.
	static Opening Open(const std::string& aDataFolder);

	[[nodiscard]] std::size_t PersonCount() const;
	// Nothing only without a Data Folder, as every other Person Id comes from this object.
	[[nodiscard]] std::optional<Person> FindPerson(PersonId aPerson) const;
	// As the Library returns them.
	[[nodiscard]] std::vector<Relation> RelationsOf(PersonId aPerson) const;
	// The Persons of whom at least aMinimumMatches of the given Details of aPrototype match, by
	// Person Id; its own Person Id is ignored.
	[[nodiscard]] std::vector<PersonId> Search(
		const Person& aPrototype,
		std::size_t aMinimumMatches) const;
	// The Families within aDistance of aPerson, as the Library returns them.
	[[nodiscard]] std::vector<Family> FamilyTree(PersonId aPerson, std::size_t aDistance) const;
	// Negative if aPerson is in a higher Generation than aReference; 0 without a Data Folder.
	[[nodiscard]] int RelativeGeneration(PersonId aPerson, PersonId aReference) const;
	// The paths of the Pictures of aPerson whose files exist, in UTF-8 and with "/", in the order
	// of the Person File (docs/decisions/adr_0048.md).
	[[nodiscard]] std::vector<std::string> PicturePaths(PersonId aPerson) const;
	// Nothing if aPerson has no Recording, or its file does not exist.
	[[nodiscard]] std::optional<std::string> RecordingPath(PersonId aPerson) const;

private:
	struct Free {
		void operator()(FT_Context* aContext) const;
	};

	std::unique_ptr<FT_Context, Free> myContext;
};

struct Opening {
	OpenResult result = OpenResult::Failed;
	// In the order the Library asked; the Question that failed is the last one.
	std::vector<QuestionReport> reports;
	// Without a Data Folder, unless it was opened.
	ContextAdapter context;
};
