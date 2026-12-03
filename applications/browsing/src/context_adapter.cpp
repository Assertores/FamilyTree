#include "context_adapter.hpp"

#include "detail.hpp"
#include "person.hpp"

#include <family_tree/api.h>

#include <cassert>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

// Keeps every line of any one Question, as the Library recommends it for a whole creation.
constexpr std::size_t theTraceCapacity = std::size_t{1} << 20U;

struct CancelCreate {
	void operator()(FT_Builder* aBuilder) const { (void)FT_CancelCreate(aBuilder, nullptr); }
};

// Cancels the creation unless it is over.
using BuilderPointer = std::unique_ptr<FT_Builder, CancelCreate>;

// No query can fail, as it reads no file, allocates nothing, and is only asked about Persons of its
// own Context.
void
PrivAssertWorked([[maybe_unused]] FT_Result aResult) {
	// clang-tidy 23 reports every assert as one that could be a static_assert.
	// NOLINTNEXTLINE(cert-dcl03-c,misc-static-assert)
	assert(aResult == FT_OK);
}

OpenResult
PrivOpenResult(FT_Result aResult) {
	switch (aResult) {
	case FT_OK:
	case FT_OK_WITH_WARNINGS:
		return OpenResult::Opened;
	case FT_ERROR_PLATFORM:
		return OpenResult::NotReadable;
	case FT_ERROR_CONFLICTING_GENERATIONS:
		return OpenResult::ConflictingRelations;
	case FT_ERROR_INVALID_ARGUMENT:
	case FT_ERROR_UNKNOWN_PERSON:
	case FT_ERROR_BUFFER_TOO_SMALL:
	case FT_ERROR_OUT_OF_MEMORY:
	case FT_ERROR_UNEXPECTED_ANSWER:
	case FT_ERROR_NOT_SUPPORTED:
	case FT_ERROR_TOO_MANY_GENERATIONS:
		return OpenResult::Failed;
	}
	return OpenResult::Failed; // a value outside the enum
}

// The path of a Question within the Data Folder, or the Data Folder itself.
std::string
PrivPathWithin(const std::string& aDataFolder, const std::string& aPath) {
	if (aPath.size() <= aDataFolder.size()
		|| aPath.compare(0, aDataFolder.size(), aDataFolder) != 0) {
		return aPath;
	}
	std::string rest = aPath.substr(aDataFolder.size());
	if (rest.front() == '/') {
		rest.erase(0, 1);
	}
	return rest;
}

bool
PrivIsMissing(const FT_Context* aContext, const char* aText) {
	bool isMissing = true;
	PrivAssertWorked(FT_IsDefaultString(aContext, aText, &isMissing, nullptr));
	return isMissing;
}

Detail<std::string>
PrivCopy(const FT_Context* aContext, const char* aText) {
	if (PrivIsMissing(aContext, aText)) {
		return {};
	}
	std::string text(aText);
	if (text.empty()) {
		return Detail<std::string>::KnownNotToExist();
	}
	return Detail<std::string>::Given(std::move(text));
}

Detail<std::vector<std::string>>
PrivCopy(const FT_Context* aContext, const FT_TextList& aList) {
	if (aList.count > 0) {
		return Detail<std::vector<std::string>>::Given({aList.items, aList.items + aList.count});
	}
	if (PrivIsMissing(aContext, aList.items[0])) {
		return {};
	}
	return Detail<std::vector<std::string>>::KnownNotToExist();
}

Detail<std::vector<Residence>>
PrivCopy(const FT_Context* aContext, const FT_ResidenceList& aList) {
	if (aList.count == 0) {
		if (PrivIsMissing(aContext, aList.items[0].name)) {
			return {};
		}
		return Detail<std::vector<Residence>>::KnownNotToExist();
	}
	std::vector<Residence> residences;
	residences.reserve(aList.count);
	for (std::size_t i = 0; i < aList.count; ++i) {
		const FT_Residence& item = aList.items[i];
		residences.push_back({item.name, item.startDate, item.endDate});
	}
	return Detail<std::vector<Residence>>::Given(std::move(residences));
}

RelationType
PrivCopy(FT_RelationType aType) {
	switch (aType) {
	case FT_RELATION_UNRESTRICTED:
		return RelationType::Unrestricted;
	case FT_RELATION_STRICTLY_LOWER:
		return RelationType::StrictlyLower;
	case FT_RELATION_STRICTLY_HIGHER:
		return RelationType::StrictlyHigher;
	}
	return RelationType::Unrestricted; // a value outside the enum
}

// A prototype for the search as the Library takes it. Refers to the texts of the Person it is made
// from; what is not given there is NULL here.
class Prototype {
public:
	explicit Prototype(const Person& aPerson) {
		myPerson.title = PrivText(aPerson.title);
		myPerson.firstNames = PrivList(aPerson.firstNames, myFirstNames);
		myPerson.titleOfNobility = PrivText(aPerson.titleOfNobility);
		myPerson.lastNames = PrivList(aPerson.lastNames, myLastNames);
		myPerson.gender = PrivText(aPerson.gender);
		myPerson.dateOfBirth = PrivText(aPerson.dateOfBirth);
		myPerson.placeOfBirth = PrivText(aPerson.placeOfBirth);
		myPerson.dateOfDeath = PrivText(aPerson.dateOfDeath);
		myPerson.placeOfDeath = PrivText(aPerson.placeOfDeath);
		myPerson.professions = PrivList(aPerson.professions, myProfessions);
		myPerson.remarks = PrivList(aPerson.remarks, myRemarks);
		if (aPerson.placesOfResidence.State() == DetailState::Given) {
			for (const Residence& residence : aPerson.placesOfResidence.Get()) {
				myResidences.push_back({
					residence.name.c_str(),
					residence.startDate.c_str(),
					residence.endDate.c_str(),
				});
			}
			myPerson.placesOfResidence = {myResidences.data(), myResidences.size()};
		}
	}

	[[nodiscard]] const FT_Person* Get() const { return &myPerson; }

private:
	static const char* PrivText(const Detail<std::string>& aDetail) {
		return aDetail.State() == DetailState::Given ? aDetail.Get().c_str() : nullptr;
	}

	static FT_TextList PrivList(
		const Detail<std::vector<std::string>>& aDetail,
		std::vector<const char*>& aOutItems) {
		if (aDetail.State() != DetailState::Given) {
			return {};
		}
		for (const std::string& text : aDetail.Get()) {
			aOutItems.push_back(text.c_str());
		}
		return {aOutItems.data(), aOutItems.size()};
	}

	std::vector<const char*> myFirstNames;
	std::vector<const char*> myLastNames;
	std::vector<const char*> myProfessions;
	std::vector<const char*> myRemarks;
	std::vector<FT_Residence> myResidences;
	FT_Person myPerson{};
};

} // namespace

Opening
ContextAdapter::Open(const std::string& aDataFolder) {
	Opening opening;
	FT_Builder* startedBuilder = nullptr;
	FT_Question question{};
	FT_Result result = FT_StartCreate(aDataFolder.c_str(), &startedBuilder, &question, nullptr);
	if (result != FT_OK) {
		opening.result = PrivOpenResult(result);
		return opening;
	}
	BuilderPointer builder(startedBuilder);
	std::vector<char> buffer(theTraceCapacity);
	// Ends, as the Library asks a fixed number of Questions about every folder and Media file.
	while (question.type != FT_QUESTION_NONE) {
		// The Question belongs to the Library, which replaces it.
		std::string path = PrivPathWithin(aDataFolder, question.path);
		FT_Trace trace{};
		trace.buffer = buffer.data();
		trace.capacity = buffer.size();
		FT_Answer answer{};
		answer.useDefault = true;
		FT_Context* context = nullptr;
		result = FT_Continue(builder.get(), &answer, &question, &context, &trace);
		if (result != FT_OK) {
			opening.reports.push_back({std::move(path), std::string(trace.buffer, trace.used)});
		}
		if (result != FT_OK && result != FT_OK_WITH_WARNINGS) {
			opening.result = PrivOpenResult(result);
			return opening;
		}
		opening.context.myContext.reset(context);
	}
	// The Library freed it, so nothing is left to be cancelled.
	(void)builder.release(); // NOLINT(bugprone-unused-return-value)
	opening.result = OpenResult::Opened;
	return opening;
}

std::size_t
ContextAdapter::PersonCount() const {
	if (myContext == nullptr) {
		return 0;
	}
	std::size_t count = 0;
	PrivAssertWorked(FT_GetPersonCount(myContext.get(), &count, nullptr));
	return count;
}

std::optional<Person>
ContextAdapter::FindPerson(PersonId aPerson) const {
	if (myContext == nullptr) {
		return std::nullopt;
	}
	const FT_Context* context = myContext.get();
	const FT_Person* found = nullptr;
	PrivAssertWorked(FT_GetPerson(context, aPerson, &found, nullptr));
	if (found == nullptr) {
		return std::nullopt;
	}
	Person person;
	person.id = found->id;
	person.title = PrivCopy(context, found->title);
	person.firstNames = PrivCopy(context, found->firstNames);
	person.titleOfNobility = PrivCopy(context, found->titleOfNobility);
	person.lastNames = PrivCopy(context, found->lastNames);
	person.gender = PrivCopy(context, found->gender);
	person.dateOfBirth = PrivCopy(context, found->dateOfBirth);
	person.placeOfBirth = PrivCopy(context, found->placeOfBirth);
	person.dateOfDeath = PrivCopy(context, found->dateOfDeath);
	person.placeOfDeath = PrivCopy(context, found->placeOfDeath);
	person.professions = PrivCopy(context, found->professions);
	person.placesOfResidence = PrivCopy(context, found->placesOfResidence);
	person.remarks = PrivCopy(context, found->remarks);
	return person;
}

std::vector<Relation>
ContextAdapter::RelationsOf(PersonId aPerson) const {
	if (myContext == nullptr) {
		return {};
	}
	const FT_Relation* items = nullptr;
	std::size_t count = 0;
	PrivAssertWorked(FT_GetRelations(myContext.get(), aPerson, &items, &count, nullptr));
	std::vector<Relation> relations;
	relations.reserve(count);
	for (std::size_t i = 0; i < count; ++i) {
		const FT_Relation& item = items[i];
		relations.push_back({
			item.first,
			item.second,
			PrivCopy(item.type),
			item.relationship,
			item.startDate,
			item.endDate,
		});
	}
	return relations;
}

std::vector<PersonId>
ContextAdapter::Search(const Person& aPrototype, std::size_t aMinimumMatches) const {
	if (myContext == nullptr) {
		return {};
	}
	const Prototype prototype(aPrototype);
	std::vector<PersonId> found(PersonCount());
	std::size_t count = 0;
	PrivAssertWorked(FT_Search(
		myContext.get(),
		prototype.Get(),
		aMinimumMatches,
		found.data(),
		found.size(),
		&count,
		nullptr));
	found.resize(count);
	return found;
}

std::vector<Family>
ContextAdapter::FamilyTree(PersonId aPerson, std::size_t aDistance) const {
	if (myContext == nullptr) {
		return {};
	}
	// The Library asks for room for as many Families as there are Persons.
	std::vector<const FT_Family*> items(PersonCount());
	std::size_t count = 0;
	PrivAssertWorked(FT_GetFamilyTree(
		myContext.get(),
		aPerson,
		aDistance,
		items.data(),
		items.size(),
		&count,
		nullptr));
	items.resize(count);
	std::vector<Family> families;
	families.reserve(count);
	for (const FT_Family* item : items) {
		families.push_back({
			{item->parents, item->parents + item->parentCount},
			{item->children, item->children + item->childCount},
		});
	}
	return families;
}

int
ContextAdapter::RelativeGeneration(PersonId aPerson, PersonId aReference) const {
	if (myContext == nullptr) {
		return 0;
	}
	int generation = 0;
	PrivAssertWorked(
		FT_GetRelativeGeneration(myContext.get(), aPerson, aReference, &generation, nullptr));
	return generation;
}

std::vector<std::string>
ContextAdapter::PicturePaths(PersonId aPerson) const {
	if (myContext == nullptr) {
		return {};
	}
	const char* const* items = nullptr;
	std::size_t count = 0;
	PrivAssertWorked(FT_GetPicturePaths(myContext.get(), aPerson, &items, &count, nullptr));
	return {items, items + count};
}

std::optional<std::string>
ContextAdapter::RecordingPath(PersonId aPerson) const {
	if (myContext == nullptr) {
		return std::nullopt;
	}
	const char* path = nullptr;
	PrivAssertWorked(FT_GetRecordingPath(myContext.get(), aPerson, &path, nullptr));
	if (path == nullptr) {
		return std::nullopt;
	}
	return std::string(path);
}

void
ContextAdapter::Free::operator()(FT_Context* aContext) const {
	(void)FT_Free(aContext, nullptr);
}
