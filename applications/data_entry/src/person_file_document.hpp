#pragma once

// The Person File reader and writer of the Data Entry Tool (docs/architecture.md). It holds the
// JSON object of the Person File and changes it entry by entry, as the form asks for it
// (docs/decisions/adr_0037.md). The implementation uses QJsonDocument, but the interface uses
// standard types only, so that it can be tested without the form.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct ResidenceEntry {
	std::string name;
	std::string startDate;
	std::string endDate;
};

using Text = std::optional<std::string>;
using TextList = std::optional<std::vector<std::string>>;

// The Details as the form shows them (docs/requirements/req_0052.md): std::nullopt is a Detail
// that was not entered, and is left out of the Person File; an empty text or list is a Detail
// known not to exist, and is written as such.
struct PersonFileDetails {
	std::optional<long long> id;
	Text title;
	TextList firstNames;
	Text titleOfNobility;
	TextList lastNames;
	Text gender;
	Text dateOfBirth;
	Text placeOfBirth;
	Text dateOfDeath;
	Text placeOfDeath;
	TextList professions;
	std::optional<std::vector<ResidenceEntry>> placesOfResidence;
	// The lines joined with line breaks.
	Text remarks;
	// References to the Media; empty means none.
	std::string recording;
	std::vector<std::string> pictures;
};

bool operator==(const ResidenceEntry& aLeft, const ResidenceEntry& aRight);
bool operator==(const PersonFileDetails& aLeft, const PersonFileDetails& aRight);

// The fields a method of PersonFileDocument names. The Remarks are a text that may hold line
// breaks; the Places of Residence are a list of objects, the other lists hold texts.
enum class TextField : std::uint8_t {
	Title,
	TitleOfNobility,
	Gender,
	DateOfBirth,
	PlaceOfBirth,
	DateOfDeath,
	PlaceOfDeath,
	Remarks,
	Recording,
};
enum class ListField : std::uint8_t {
	FirstNames,
	LastNames,
	Professions,
	PlacesOfResidence,
	Pictures,
};
enum class ResidencePart : std::uint8_t { Name, StartDate, EndDate };

// The fields whose value the form cannot show.
struct HiddenFields {
	std::vector<TextField> texts;
	std::vector<ListField> lists;

	[[nodiscard]] bool IsEmpty() const { return texts.empty() && lists.empty(); }
};

// The state of a whole Detail that holds no value: not entered removes its key, known not to
// exist writes it as an empty text or list.
enum class DetailState : std::uint8_t { NotEntered, KnownNotToExist };

// Why opening a Person File failed, so that the form shows the message that fits.
enum class OpenResult : std::uint8_t {
	Opened,
	// The file cannot be read, e.g. it is missing or may not be read.
	Unreadable,
	// No JSON object, no "Version" with a text, or no integer "Id".
	NoPersonFile,
	// A "Version" other than the current Format Version, ignoring case.
	OtherFormatVersion,
};

class PersonFileDocument {
public:
	// The Format Version the Data Entry Tool writes, and the only one it opens.
	static const char* CurrentFormatVersion();

	// An empty document, for a new Person: only the current Format Version.
	PersonFileDocument();
	PersonFileDocument(const PersonFileDocument&) = delete;
	PersonFileDocument& operator=(const PersonFileDocument&) = delete;
	PersonFileDocument(PersonFileDocument&& aOther) noexcept;
	PersonFileDocument& operator=(PersonFileDocument&& aOther) noexcept;
	~PersonFileDocument();

	// Opens a Person File into aOutDocument, and keeps it as it is. aOutDocument stays as it was
	// unless the result is Opened.
	[[nodiscard]] static OpenResult Open(
		const std::filesystem::path& aPath,
		PersonFileDocument& aOutDocument);

	// Writes the Person File, creating missing folders, so that a failed save leaves the old file
	// as it was. Clears the dirty flag on success. Returns false if writing failed.
	[[nodiscard]] bool Save(const std::filesystem::path& aPath);

	// Whether the file holds something else than what was last read or written. A missing file
	// holds nothing that saving would replace, so it is not changed; one that cannot be read is.
	[[nodiscard]] bool IsChangedOnDisk(const std::filesystem::path& aPath) const;

	// What the form shows. A value it cannot show, e.g. of the wrong type, reads as not entered,
	// and stays in the Person File until a method replaces it.
	[[nodiscard]] PersonFileDetails Details() const;

	// The fields with a value that the Details leave out because the form cannot show it.
	[[nodiscard]] HiddenFields Hidden() const;

	// Whether a method changed the Person File since it was opened or last saved.
	[[nodiscard]] bool IsDirty() const;

	// Each method changes only what it names. A method that writes the value a key already has
	// changes nothing.
	void SetId(std::optional<long long> aId);
	// An empty text removes the key.
	void SetText(TextField aField, const std::string& aText);
	void SetState(TextField aField, DetailState aState);
	void SetState(ListField aField, DetailState aState);

	// Appends an empty entry, a text or a Place of Residence, and creates a missing list.
	void AppendEntry(ListField aField);
	// Only for a list of texts.
	void SetEntry(ListField aField, std::size_t aIndex, const std::string& aText);
	// Removing the last entry removes the key.
	void RemoveEntry(ListField aField, std::size_t aIndex);
	// Moves an entry with its whole value.
	void MoveEntry(ListField aField, std::size_t aFrom, std::size_t aTo);

	// An empty text removes the part.
	void SetResidencePart(std::size_t aIndex, ResidencePart aPart, const std::string& aText);

private:
	struct Content;
	std::unique_ptr<Content> myContent;
};
