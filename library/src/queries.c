// Queries: views into the Context and caller buffers (docs/decisions/adr_0025.md,
// docs/decisions/adr_0024.md). Stubs: every function that still returns FT_ERROR_NOT_SUPPORTED
// waits for its work package.

#include "internal.h"

#include <assert.h>
#include <family_tree/api.h>
#include <stdbool.h>
#include <stddef.h>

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
	if (aCapacity < aContext->personCount) {
		TraceError(aOutTrace, "the buffer holds %zu of %zu", aCapacity, aContext->personCount);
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

// The stubs write no output yet; remove this block with the last stub.
// NOLINTBEGIN(readability-non-const-parameter)

FT_Result
FT_GetPicturePaths(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	const char* const** aOutPaths,
	size_t* aOutCount,
	FT_Trace* aOutTrace) {
	(void)aContext;
	(void)aPerson;
	(void)aOutPaths;
	(void)aOutCount;
	(void)aOutTrace;
	return FT_ERROR_NOT_SUPPORTED;
}

FT_Result
FT_GetRecordingPath(
	const FT_Context* aContext,
	FT_PersonId aPerson,
	const char** aOutPath,
	FT_Trace* aOutTrace) {
	(void)aContext;
	(void)aPerson;
	(void)aOutPath;
	(void)aOutTrace;
	return FT_ERROR_NOT_SUPPORTED;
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
	(void)aContext;
	(void)aPrototype;
	(void)aMinimumMatches;
	(void)aOutFound;
	(void)aCapacity;
	(void)aOutCount;
	(void)aOutTrace;
	return FT_ERROR_NOT_SUPPORTED;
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
	(void)aContext;
	(void)aPerson;
	(void)aDistance;
	(void)aOutFamilies;
	(void)aFamilyCapacity;
	(void)aOutFamilyCount;
	(void)aOutTrace;
	return FT_ERROR_NOT_SUPPORTED;
}

// NOLINTEND(readability-non-const-parameter)
