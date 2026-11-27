// Queries: views into the Context and caller buffers (docs/decisions/adr_0025.md), the search
// (docs/decisions/adr_0031.md) and the Family Tree (docs/decisions/adr_0024.md,
// docs/decisions/adr_0032.md), and the Media paths (docs/decisions/adr_0034.md).

#include "internal.h"

#include <assert.h>
#include <family_tree/api.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

FT_Result
FT_GetPersonCount(const FT_Context* aContext, size_t* aOutCount, FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetPersonCount", "");
	if (aContext == NULL || aOutCount == NULL) {
		TraceError(aOutTrace, "the Context or the count is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	*aOutCount = aContext->personCount;
	return TraceEndCall(aOutTrace, FT_OK);
}

// The Person with the Person Id, or NULL after reporting that it is unknown.
static const ContextPerson*
PrivFindForView(const FT_Context* aContext, FT_PersonId aPerson, FT_Trace* aOutTrace) {
	assert(aContext != NULL);
	const ContextPerson* person = FindPerson(aContext, aPerson);
	if (person == NULL) {
		TraceError(aOutTrace, "unknown Person Id %lld", aPerson);
	}
	return person;
}

FT_Result
FT_GetPerson(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	const FT_Person** aOutPerson,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetPerson", "%lld", aPerson);
	if (aContext == NULL || aOutPerson == NULL) {
		TraceError(aOutTrace, "the Context or the Person is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	const ContextPerson* person = PrivFindForView(aContext, aPerson, aOutTrace);
	if (person == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	*aOutPerson = &person->person;
	return TraceEndCall(aOutTrace, FT_OK);
}

FT_Result
FT_GetRelations(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	const FT_Relation** aOutRelations,
	size_t* aOutCount,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetRelations", "%lld", aPerson);
	if (aContext == NULL || aOutRelations == NULL || aOutCount == NULL) {
		TraceError(aOutTrace, "the Context, the Relations or the count is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	const ContextPerson* person = PrivFindForView(aContext, aPerson, aOutTrace);
	if (person == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	*aOutRelations = person->relations;
	*aOutCount = person->relationCount;
	return TraceEndCall(aOutTrace, FT_OK);
}

FT_Result
FT_IsDefaultString(
	const FT_Context* aContext,
	const char* aText,
	bool* aOutMissing,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_IsDefaultString", "");
	if (aContext == NULL || aText == NULL || aOutMissing == NULL) {
		TraceError(aOutTrace, "the Context, the text or the result is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	*aOutMissing = IsDefaultString(aText);
	return TraceEndCall(aOutTrace, FT_OK);
}

FT_Result
FT_GetParents(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	const FT_PersonId** aOutParents,
	size_t* aOutCount,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetParents", "%lld", aPerson);
	if (aContext == NULL || aOutParents == NULL || aOutCount == NULL) {
		TraceError(aOutTrace, "the Context, the Parents or the count is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	const ContextPerson* person = PrivFindForView(aContext, aPerson, aOutTrace);
	if (person == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	*aOutParents = person->parentIds;
	*aOutCount = person->parentCount;
	return TraceEndCall(aOutTrace, FT_OK);
}

FT_Result
FT_GetChildren(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	const FT_PersonId** aOutChildren,
	size_t* aOutCount,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetChildren", "%lld", aPerson);
	if (aContext == NULL || aOutChildren == NULL || aOutCount == NULL) {
		TraceError(aOutTrace, "the Context, the Children or the count is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	const ContextPerson* person = PrivFindForView(aContext, aPerson, aOutTrace);
	if (person == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	*aOutChildren = person->childIds;
	*aOutCount = person->childCount;
	return TraceEndCall(aOutTrace, FT_OK);
}

FT_Result
FT_GetSiblings(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	const FT_PersonId** aOutSiblings,
	size_t* aOutCount,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetSiblings", "%lld", aPerson);
	if (aContext == NULL || aOutSiblings == NULL || aOutCount == NULL) {
		TraceError(aOutTrace, "the Context, the Siblings or the count is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	const ContextPerson* person = PrivFindForView(aContext, aPerson, aOutTrace);
	if (person == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	*aOutSiblings = person->siblings;
	*aOutCount = person->siblingCount;
	return TraceEndCall(aOutTrace, FT_OK);
}

FT_Result
FT_GetPartners(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	const FT_PersonId** aOutPartners,
	size_t* aOutCount,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetPartners", "%lld", aPerson);
	if (aContext == NULL || aOutPartners == NULL || aOutCount == NULL) {
		TraceError(aOutTrace, "the Context, the Partners or the count is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	const ContextPerson* person = PrivFindForView(aContext, aPerson, aOutTrace);
	if (person == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	*aOutPartners = person->partners;
	*aOutCount = person->partnerCount;
	return TraceEndCall(aOutTrace, FT_OK);
}

FT_Result
FT_GetFamilies(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	const FT_Family* const** aOutFamilies,
	size_t* aOutCount,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetFamilies", "%lld", aPerson);
	if (aContext == NULL || aOutFamilies == NULL || aOutCount == NULL) {
		TraceError(aOutTrace, "the Context, the Families or the count is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	const ContextPerson* person = PrivFindForView(aContext, aPerson, aOutTrace);
	if (person == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	*aOutFamilies = person->families;
	*aOutCount = person->familyCount;
	return TraceEndCall(aOutTrace, FT_OK);
}

FT_Result
FT_GetRelativeGeneration(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	FT_PersonId aReference,
	int* aOutGeneration,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetRelativeGeneration", "%lld, %lld", aPerson, aReference);
	if (aContext == NULL || aOutGeneration == NULL) {
		TraceError(aOutTrace, "the Context or the Generation is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	const ContextPerson* person = PrivFindForView(aContext, aPerson, aOutTrace);
	const ContextPerson* reference = PrivFindForView(aContext, aReference, aOutTrace);
	if (person == NULL || reference == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	// Generations are never negative, so their difference fits an int.
	*aOutGeneration = person->generation - reference->generation;
	return TraceEndCall(aOutTrace, FT_OK);
}

// Whether a sorted list of Person Ids holds a Person Id.
static bool
PrivContainsId(const FT_PersonId* aIds, size_t aCount, FT_PersonId aId) {
	size_t low = 0;
	size_t high = aCount;
	while (low < high) {
		const size_t middle = low + ((high - low) / 2);
		if (aIds[middle] < aId) {
			low = middle + 1;
		} else {
			high = middle;
		}
	}
	return low < aCount && aIds[low] == aId;
}

// Whether aId is a Parent, or else a Child, of every given Person from the second on.
static bool
PrivIsCommon(
	const FT_Context* aContext,
	const FT_PersonId* aPersons,
	size_t aPersonCount,
	bool aParents,
	FT_PersonId aId) {
	for (size_t i = 1; i < aPersonCount; ++i) {
		const ContextPerson* person = FindPerson(aContext, aPersons[i]);
		assert(person != NULL && "the caller checked every Person Id");
		const FT_PersonId* ids = aParents ? person->parentIds : person->childIds;
		const size_t count = aParents ? person->parentCount : person->childCount;
		if (!PrivContainsId(ids, count, aId)) {
			return false;
		}
	}
	return true;
}

// Whether a caller buffer holds as many entries as there are Persons, the upper bound of every
// caller buffer (docs/decisions/adr_0026.md); reports it if not.
static bool
PrivCheckCapacity(const FT_Context* aContext, size_t aCapacity, FT_Trace* aOutTrace) {
	if (aCapacity < aContext->personCount) {
		TraceError(aOutTrace, "the buffer holds %zu of %zu", aCapacity, aContext->personCount);
		return false;
	}
	return true;
}

// Checks the parameters of a query for common Parents or Children.
static FT_Result
PrivCheckCommon(
	const FT_Context* aContext,
	const FT_PersonId* aPersons,
	size_t aPersonCount,
	const FT_PersonId* aOut,
	size_t aCapacity,
	const size_t* aOutCount,
	FT_Trace* aOutTrace) {
	if (aContext == NULL || aOutCount == NULL || (aPersons == NULL && aPersonCount > 0)
		|| (aOut == NULL && aCapacity > 0)) {
		TraceError(aOutTrace, "the Context, the Persons, the buffer or the count is NULL");
		return FT_ERROR_INVALID_ARGUMENT;
	}
	if (!PrivCheckCapacity(aContext, aCapacity, aOutTrace)) {
		return FT_ERROR_BUFFER_TOO_SMALL;
	}
	for (size_t i = 0; i < aPersonCount; ++i) {
		if (PrivFindForView(aContext, aPersons[i], aOutTrace) == NULL) {
			return FT_ERROR_UNKNOWN_PERSON;
		}
	}
	return FT_OK;
}

// Fills the buffer with the Parents, or else the Children, that all given Persons have in common.
static FT_Result
PrivGetCommon(
	const FT_Context* aContext,
	const FT_PersonId* aPersons,
	size_t aPersonCount,
	bool aParents,
	FT_PersonId* aOut,
	size_t aCapacity,
	size_t* aOutCount,
	FT_Trace* aOutTrace) {
	const FT_Result checked =
		PrivCheckCommon(aContext, aPersons, aPersonCount, aOut, aCapacity, aOutCount, aOutTrace);
	if (checked != FT_OK) {
		return TraceEndCall(aOutTrace, checked);
	}
	size_t found = 0;
	if (aPersonCount > 0) {
		const ContextPerson* first = FindPerson(aContext, aPersons[0]);
		assert(first != NULL && "every Person Id was checked");
		const FT_PersonId* ids = aParents ? first->parentIds : first->childIds;
		const size_t count = aParents ? first->parentCount : first->childCount;
		for (size_t i = 0; i < count; ++i) {
			if (!PrivIsCommon(aContext, aPersons, aPersonCount, aParents, ids[i])) {
				continue;
			}
			aOut[found] = ids[i];
			++found;
		}
	}
	*aOutCount = found;
	return TraceEndCall(aOutTrace, FT_OK);
}

FT_Result
FT_GetCommonParents(
	const FT_Context* aContext,
	const FT_PersonId* aPersons,
	size_t aPersonCount,
	FT_PersonId* aOutParents,
	size_t aCapacity,
	size_t* aOutCount,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetCommonParents", "%zu Persons", aPersonCount);
	return PrivGetCommon(
		aContext,
		aPersons,
		aPersonCount,
		true,
		aOutParents,
		aCapacity,
		aOutCount,
		aOutTrace);
}

FT_Result
FT_GetCommonChildren(
	const FT_Context* aContext,
	const FT_PersonId* aPersons,
	size_t aPersonCount,
	FT_PersonId* aOutChildren,
	size_t aCapacity,
	size_t* aOutCount,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetCommonChildren", "%zu Persons", aPersonCount);
	return PrivGetCommon(
		aContext,
		aPersons,
		aPersonCount,
		false,
		aOutChildren,
		aCapacity,
		aOutCount,
		aOutTrace);
}

// ----- Search (docs/decisions/adr_0031.md)

// The fields of a Place of Residence.
typedef enum {
	RESIDENCE_NAME,
	RESIDENCE_START_DATE,
	RESIDENCE_END_DATE,
} ResidenceField;

// Whether a text of the prototype is given: neither NULL nor empty.
static bool
PrivIsGiven(const char* aText) {
	return aText != NULL && aText[0] != '\0';
}

// Whether a given text matches a text of a Person. The only comparison of the search: ignoring case
// or a fuzzy comparison replaces this function alone.
static bool
PrivMatches(const char* aGiven, const char* aText) {
	assert(PrivIsGiven(aGiven) && aText != NULL);
	return strstr(aText, aGiven) != NULL;
}

// 1 if the text of a single Detail is given and matches the Person's, else 0.
static size_t
PrivCountText(const char* aGiven, const char* aText) {
	if (!PrivIsGiven(aGiven)) {
		return 0;
	}
	return PrivMatches(aGiven, aText) ? 1 : 0;
}

// Whether a given text matches any one value of a list of the Person.
static bool
PrivMatchesAnyText(const char* aGiven, const FT_TextList* aList) {
	for (size_t i = 0; i < aList->count; ++i) {
		if (PrivMatches(aGiven, aList->items[i])) {
			return true;
		}
	}
	return false;
}

// The number of given values of a list that match a value of the Person's list.
static size_t
PrivCountList(const FT_TextList* aGiven, const FT_TextList* aList) {
	if (aGiven->items == NULL) {
		return 0; // not given, whatever its count
	}
	size_t count = 0;
	for (size_t i = 0; i < aGiven->count; ++i) {
		if (!PrivIsGiven(aGiven->items[i])) {
			continue;
		}
		if (PrivMatchesAnyText(aGiven->items[i], aList)) {
			++count;
		}
	}
	return count;
}

static const char*
PrivResidenceField(const FT_Residence* aResidence, ResidenceField aField) {
	switch (aField) {
	case RESIDENCE_NAME:
		return aResidence->name;
	case RESIDENCE_START_DATE:
		return aResidence->startDate;
	case RESIDENCE_END_DATE:
		return aResidence->endDate;
	}
	assert(false && "the fields are only named within this file");
	return NULL;
}

// Whether a field of a given Place of Residence is not given, or contained in the same field of a
// Place of Residence of the Person.
static bool
PrivFieldMatches(
	const FT_Residence* aGiven,
	const FT_Residence* aResidence,
	ResidenceField aField) {
	const char* given = PrivResidenceField(aGiven, aField);
	if (!PrivIsGiven(given)) {
		return true;
	}
	return PrivMatches(given, PrivResidenceField(aResidence, aField));
}

// Whether a Place of Residence of the Person contains every given field of a given one.
static bool
PrivResidenceMatches(const FT_Residence* aGiven, const FT_Residence* aResidence) {
	return PrivFieldMatches(aGiven, aResidence, RESIDENCE_NAME)
		   && PrivFieldMatches(aGiven, aResidence, RESIDENCE_START_DATE)
		   && PrivFieldMatches(aGiven, aResidence, RESIDENCE_END_DATE);
}

// Whether a given Place of Residence matches any one Place of Residence of the Person.
static bool
PrivMatchesAnyResidence(const FT_Residence* aGiven, const FT_ResidenceList* aList) {
	for (size_t i = 0; i < aList->count; ++i) {
		if (PrivResidenceMatches(aGiven, &aList->items[i])) {
			return true;
		}
	}
	return false;
}

// The number of given Places of Residence, i.e. with at least one given field, that match a Place
// of Residence of the Person.
static size_t
PrivCountResidences(const FT_ResidenceList* aGiven, const FT_ResidenceList* aList) {
	if (aGiven->items == NULL) {
		return 0; // not given, whatever its count
	}
	size_t count = 0;
	for (size_t i = 0; i < aGiven->count; ++i) {
		const FT_Residence* given = &aGiven->items[i];
		if (!PrivIsGiven(given->name) && !PrivIsGiven(given->startDate)
			&& !PrivIsGiven(given->endDate)) {
			continue;
		}
		if (PrivMatchesAnyResidence(given, aList)) {
			++count;
		}
	}
	return count;
}

// The number of given Details of the prototype that match the Person.
static size_t
PrivCountMatches(const FT_Person* aPrototype, const FT_Person* aPerson) {
	return PrivCountText(aPrototype->title, aPerson->title)
		   + PrivCountList(&aPrototype->firstNames, &aPerson->firstNames)
		   + PrivCountText(aPrototype->titleOfNobility, aPerson->titleOfNobility)
		   + PrivCountList(&aPrototype->lastNames, &aPerson->lastNames)
		   + PrivCountText(aPrototype->gender, aPerson->gender)
		   + PrivCountText(aPrototype->dateOfBirth, aPerson->dateOfBirth)
		   + PrivCountText(aPrototype->placeOfBirth, aPerson->placeOfBirth)
		   + PrivCountText(aPrototype->dateOfDeath, aPerson->dateOfDeath)
		   + PrivCountText(aPrototype->placeOfDeath, aPerson->placeOfDeath)
		   + PrivCountList(&aPrototype->professions, &aPerson->professions)
		   + PrivCountResidences(&aPrototype->placesOfResidence, &aPerson->placesOfResidence)
		   + PrivCountList(&aPrototype->remarks, &aPerson->remarks);
}

FT_Result
FT_Search(
	const FT_Context* aContext,
	const FT_Person* aPrototype,
	size_t aMinimumMatches,
	FT_PersonId* aOutFound,
	size_t aCapacity,
	size_t* aOutCount,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_Search", "at least %zu matches", aMinimumMatches);
	if (aContext == NULL || aPrototype == NULL || aOutCount == NULL
		|| (aOutFound == NULL && aCapacity > 0)) {
		TraceError(aOutTrace, "the Context, the prototype, the buffer or the count is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	if (!PrivCheckCapacity(aContext, aCapacity, aOutTrace)) {
		return TraceEndCall(aOutTrace, FT_ERROR_BUFFER_TOO_SMALL);
	}
	size_t found = 0;
	for (size_t i = 0; i < aContext->personCount; ++i) {
		const FT_Person* person = &aContext->persons[i].person;
		if (PrivCountMatches(aPrototype, person) < aMinimumMatches) {
			continue;
		}
		aOutFound[found] = person->id;
		++found;
	}
	*aOutCount = found;
	return TraceEndCall(aOutTrace, FT_OK);
}

// ----- Family Tree (docs/decisions/adr_0032.md)

// The caller buffer of the walk, both its result and its queue.
typedef struct {
	const FT_Family** families;
	size_t capacity;
	size_t size; // the end of the filled part
} FamilyBuffer;

static void
PrivAppendFamily(FamilyBuffer* aBuffer, const FT_Family* aFamily) {
	// Each Family is appended once, and there are never more Families than Persons, which the
	// capacity was checked against (docs/decisions/adr_0026.md).
	assert(aBuffer->size < aBuffer->capacity);
	// Without the assert, i.e. with NDEBUG, the analyzer cannot see that a buffer of capacity 0
	// means a Context without Persons, which has no Family to append.
	aBuffer->families[aBuffer->size] = aFamily; // NOLINT(clang-analyzer-core.NullDereference)
	++aBuffer->size;
}

// Whether a Family is in the filled part of the buffer.
static bool
PrivContainsFamily(const FamilyBuffer* aBuffer, const FT_Family* aFamily) {
	for (size_t i = 0; i < aBuffer->size; ++i) {
		if (aBuffer->families[i] == aFamily) {
			return true;
		}
	}
	return false;
}

// Appends each Family of a member that is not in the buffer yet.
static void
PrivAppendFamiliesOf(const FT_Context* aContext, FT_PersonId aMember, FamilyBuffer* aBuffer) {
	const ContextPerson* member = FindPerson(aContext, aMember);
	assert(member != NULL && "the Resolver built every Family from Persons of the Context");
	for (size_t i = 0; i < member->familyCount; ++i) {
		if (PrivContainsFamily(aBuffer, member->families[i])) {
			continue;
		}
		PrivAppendFamily(aBuffer, member->families[i]);
	}
}

// Appends the Families of every Parent and every Child of a Family that are not in the buffer yet.
static void
PrivAppendNeighbours(const FT_Context* aContext, const FT_Family* aFamily, FamilyBuffer* aBuffer) {
	for (size_t i = 0; i < aFamily->parentCount; ++i) {
		PrivAppendFamiliesOf(aContext, aFamily->parents[i], aBuffer);
	}
	for (size_t i = 0; i < aFamily->childCount; ++i) {
		PrivAppendFamiliesOf(aContext, aFamily->children[i], aBuffer);
	}
}

FT_Result
FT_GetFamilyTree(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	size_t aDistance,
	const FT_Family** aOutFamilies,
	size_t aFamilyCapacity,
	size_t* aOutFamilyCount,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetFamilyTree", "%lld, Distance %zu", aPerson, aDistance);
	if (aContext == NULL || aOutFamilyCount == NULL
		|| (aOutFamilies == NULL && aFamilyCapacity > 0)) {
		TraceError(aOutTrace, "the Context, the Families or the count is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	if (!PrivCheckCapacity(aContext, aFamilyCapacity, aOutTrace)) {
		return TraceEndCall(aOutTrace, FT_ERROR_BUFFER_TOO_SMALL);
	}
	const ContextPerson* person = PrivFindForView(aContext, aPerson, aOutTrace);
	if (person == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	FamilyBuffer buffer = {aOutFamilies, aFamilyCapacity, 0};
	// Distance 0 needs no search, as the Resolver gives each Family of a Person once.
	for (size_t i = 0; i < person->familyCount; ++i) {
		PrivAppendFamily(&buffer, person->families[i]);
	}
	// A round that adds nothing leaves current at size and ends the walk, and each Family is added
	// once, so there are at most as many rounds as Families, also for a Distance of SIZE_MAX.
	size_t current = 0;
	for (size_t distance = 0; distance < aDistance && current < buffer.size; ++distance) {
		const size_t mark = buffer.size;
		for (; current < mark; ++current) {
			PrivAppendNeighbours(aContext, buffer.families[current], &buffer);
		}
	}
	*aOutFamilyCount = buffer.size;
	return TraceEndCall(aOutTrace, FT_OK);
}

FT_Result
FT_GetPicturePaths(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	const char* const** aOutPaths,
	size_t* aOutCount,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetPicturePaths", "%lld", aPerson);
	if (aContext == NULL || aOutPaths == NULL || aOutCount == NULL) {
		TraceError(aOutTrace, "the Context, the paths or the count is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	const ContextPerson* person = PrivFindForView(aContext, aPerson, aOutTrace);
	if (person == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	*aOutPaths = person->pictures;
	*aOutCount = person->pictureCount;
	return TraceEndCall(aOutTrace, FT_OK);
}

FT_Result
FT_GetRecordingPath(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	const char** aOutPath,
	FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_GetRecordingPath", "%lld", aPerson);
	if (aContext == NULL || aOutPath == NULL) {
		TraceError(aOutTrace, "the Context or the path is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	const ContextPerson* person = PrivFindForView(aContext, aPerson, aOutTrace);
	if (person == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	*aOutPath = person->recording;
	return TraceEndCall(aOutTrace, FT_OK);
}
