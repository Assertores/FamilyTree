// Resolver: computes what follows from the Relations when a Context is created
// (docs/decisions/adr_0027.md): the links, Generations (docs/decisions/adr_0028.md), the report of
// a conflict (docs/decisions/adr_0030.md), Siblings, Partners and Families
// (docs/decisions/adr_0029.md).

#include "internal.h"

#include <assert.h>
#include <family_tree/api.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

static const char theRelationsFile[] = "relations.csv";

// The working memory of the Resolver, one entry per Person by the same index, and one more that
// stands for the bottom of the stack.
typedef struct WorkEntry {
	struct WorkEntry* below; // the entry below on the stack; NULL if not on the stack
	const ContextPerson* movedBy;
	const ContextPerson* seenFor;
} WorkEntry;

static void*
PrivAllocateArray(Arena* aArena, size_t aCount, size_t aSize) {
	if (aCount > SIZE_MAX / aSize) {
		return NULL;
	}
	return ArenaAllocate(aArena, aCount * aSize);
}

// The index of a Person in the Persons of the Context. Subtracting pointers is only defined within
// one array; every Person the Resolver handles lies there, as the links only point there.
static size_t
PrivIndex(const FT_Context* aContext, const ContextPerson* aPerson) {
	return (size_t)(aPerson - aContext->persons);
}

// The Person of a Person Id that is known to exist, as the Relations to unknown Persons are left
// out before the Resolver runs.
static ContextPerson*
PrivPerson(FT_Context* aContext, FT_PersonId aPerson) {
	const size_t index = FindPersonIndex(aContext, aPerson);
	assert(index < aContext->personCount && "the Relations to unknown Persons are left out");
	return &aContext->persons[index];
}

// Whether the Relation makes one Person the Parent of the other, and which.
static bool
PrivParentAndChild(const FT_Relation* aRelation, FT_PersonId* aOutParent, FT_PersonId* aOutChild) {
	switch (aRelation->type) {
	case FT_RELATION_UNRESTRICTED:
		return false;
	case FT_RELATION_STRICTLY_LOWER:
		*aOutParent = aRelation->first;
		*aOutChild = aRelation->second;
		return true;
	case FT_RELATION_STRICTLY_HIGHER:
		*aOutParent = aRelation->second;
		*aOutChild = aRelation->first;
		return true;
	}
	return false;
}

// ----- Links

// The bytes of aCount elements of aSize bytes; the largest size_t if they do not fit one, which no
// allocation can get.
static size_t
PrivArrayBytes(size_t aCount, size_t aSize) {
	return aCount > SIZE_MAX / aSize ? SIZE_MAX : aCount * aSize;
}

// The sum of two sizes in bytes, kept at the largest size_t if it does not fit one.
static size_t
PrivSumBytes(size_t aFirst, size_t aSecond) {
	return aFirst > SIZE_MAX - aSecond ? SIZE_MAX : aFirst + aSecond;
}

// The memory aOffset bytes into an allocation, for an array that shares the allocation with the
// arrays before it. Memory from an allocator has no type until it is used, so another type may
// start there, but only at an offset that is aligned for it. The callers arrange that by putting
// the more strictly aligned arrays first; the assertion checks it for aAlignment, the size of the
// most strictly aligned member of the type.
static void*
PrivArrayAt(void* aAllocation, size_t aOffset, size_t aAlignment) {
	char* start = (char*)aAllocation + aOffset;
	(void)aAlignment; // only the assertion uses it, which a release build leaves out
	assert((uintptr_t)start % aAlignment == 0 && "the arrays are aligned");
	return start;
}

// Whether Relation aRelation of aPerson makes them the Parent of another Person, as the first of
// their Relations to say so; several different Relations can name the same Parent and Child, and
// each of them is listed at the Parent. A Person who is their own Parent is handled before.
static bool
PrivStartsLink(const ContextPerson* aPerson, size_t aRelation, FT_PersonId* aOutChild) {
	FT_PersonId parent = 0;
	FT_PersonId child = 0;
	const bool isLink = PrivParentAndChild(&aPerson->relations[aRelation], &parent, &child);
	if (!isLink || parent != aPerson->person.id) {
		return false;
	}
	assert(child != parent && "a Person who is their own Parent fails the creation first");
	for (size_t i = 0; i < aRelation; ++i) {
		FT_PersonId earlierParent = 0;
		FT_PersonId earlierChild = 0;
		const bool isEarlierLink =
			PrivParentAndChild(&aPerson->relations[i], &earlierParent, &earlierChild);
		if (isEarlierLink && earlierParent == parent && earlierChild == child) {
			return false;
		}
	}
	*aOutChild = child;
	return true;
}

// Counts the Parents and Children of each Person and all links, and reports every Person who is
// their own Parent. Returns whether anyone is.
static bool
PrivCountLinks(FT_Context* aContext, size_t* aOutTotal, FT_Trace* aTrace) {
	bool ownParent = false;
	size_t total = 0;
	for (size_t i = 0; i < aContext->personCount; ++i) {
		ContextPerson* person = &aContext->persons[i];
		for (size_t j = 0; j < person->relationCount; ++j) {
			const FT_Relation* relation = &person->relations[j];
			FT_PersonId parent = 0;
			FT_PersonId child = 0;
			const bool isLink = PrivParentAndChild(relation, &parent, &child);
			if (isLink && parent == child) {
				TraceError(
					aTrace,
					"%s: Relation %lld,%lld makes Person %lld their own Parent",
					theRelationsFile,
					relation->first,
					relation->second,
					parent);
				ownParent = true;
				continue;
			}
			if (!PrivStartsLink(person, j, &child)) {
				continue;
			}
			++person->childCount;
			++PrivPerson(aContext, child)->parentCount;
			++total;
		}
	}
	*aOutTotal = total;
	return ownParent;
}

// Adds a Person to links sorted by Person Id; each link is added once.
static void
PrivInsertLink(ContextPerson** aLinks, FT_PersonId* aIds, size_t* aCount, ContextPerson* aPerson) {
	const FT_PersonId personId = aPerson->person.id;
	size_t position = 0;
	for (; position < *aCount && aIds[position] < personId; ++position) {
	}
	assert((position == *aCount || aIds[position] != personId) && "each link is added once");
	for (size_t i = *aCount; i > position; --i) {
		aLinks[i] = aLinks[i - 1];
		aIds[i] = aIds[i - 1];
	}
	aLinks[position] = aPerson;
	aIds[position] = personId;
	++*aCount;
}

static void
PrivFillLinks(FT_Context* aContext) {
	for (size_t i = 0; i < aContext->personCount; ++i) {
		ContextPerson* parent = &aContext->persons[i];
		for (size_t j = 0; j < parent->relationCount; ++j) {
			FT_PersonId childId = 0;
			if (!PrivStartsLink(parent, j, &childId)) {
				continue;
			}
			ContextPerson* child = PrivPerson(aContext, childId);
			PrivInsertLink(parent->children, parent->childIds, &parent->childCount, child);
			PrivInsertLink(child->parents, child->parentIds, &child->parentCount, parent);
		}
	}
}

// Gives each Person pointers to their Parents and Children, and the same as Person Ids. Every link
// is one Parent and one Child, so each of the four arrays holds exactly as many entries as there
// are links, and they share one allocation: the Person Ids first, as a Person Id is at least as
// strictly aligned as a pointer.
static Result
PrivLink(FT_Context* aContext, Arena* aArena, FT_Trace* aTrace) {
	size_t total = 0;
	if (PrivCountLinks(aContext, &total, aTrace)) {
		return RESULT_CONFLICTING_GENERATIONS;
	}
	const size_t idBytes = PrivArrayBytes(PrivSumBytes(total, total), sizeof(FT_PersonId));
	const size_t pointerBytes = PrivArrayBytes(PrivSumBytes(total, total), sizeof(ContextPerson*));
	void* allocation = ArenaAllocate(aArena, PrivSumBytes(idBytes, pointerBytes));
	if (allocation == NULL) {
		return RESULT_OUT_OF_MEMORY;
	}
	FT_PersonId* parentIds = (FT_PersonId*)allocation;
	FT_PersonId* childIds = &parentIds[total];
	ContextPerson** parents =
		(ContextPerson**)PrivArrayAt(allocation, idBytes, sizeof(ContextPerson*));
	ContextPerson** children = &parents[total];
	size_t parentAt = 0;
	size_t childAt = 0;
	for (size_t i = 0; i < aContext->personCount; ++i) {
		ContextPerson* person = &aContext->persons[i];
		person->parents = &parents[parentAt];
		person->parentIds = &parentIds[parentAt];
		person->children = &children[childAt];
		person->childIds = &childIds[childAt];
		parentAt += person->parentCount;
		childAt += person->childCount;
		person->parentCount = 0;
		person->childCount = 0;
	}
	PrivFillLinks(aContext);
	return RESULT_OK;
}

// ----- Report of a conflict

static bool
PrivIsParentOf(const ContextPerson* aParent, const ContextPerson* aChild) {
	for (size_t i = 0; i < aChild->parentCount; ++i) {
		if (aChild->parents[i] == aParent) {
			return true;
		}
	}
	return false;
}

// Reports every Relation that makes aParent a Parent of aChild.
static void
PrivReportLink(const ContextPerson* aParent, const ContextPerson* aChild, FT_Trace* aTrace) {
	for (size_t i = 0; i < aParent->relationCount; ++i) {
		const FT_Relation* relation = &aParent->relations[i];
		FT_PersonId parent = 0;
		FT_PersonId child = 0;
		if (!PrivParentAndChild(relation, &parent, &child)) {
			continue;
		}
		if (parent != aParent->person.id || child != aChild->person.id) {
			continue;
		}
		TraceError(
			aTrace,
			"%s: Relation %lld,%lld \"%s\" makes %lld a Parent of %lld",
			theRelationsFile,
			relation->first,
			relation->second,
			relation->relationship,
			parent,
			child);
	}
}

// The first Child of two Persons by Person Id; both lists of Children are sorted.
static const ContextPerson*
PrivFirstSharedChild(const ContextPerson* aFirst, const ContextPerson* aSecond) {
	size_t position = 0;
	for (size_t i = 0; i < aFirst->childCount; ++i) {
		for (; position < aSecond->childCount && aSecond->childIds[position] < aFirst->childIds[i];
			 ++position) {
		}
		if (position < aSecond->childCount && aSecond->childIds[position] == aFirst->childIds[i]) {
			return aFirst->children[i];
		}
	}
	return NULL;
}

// Reports why aMover moved aPerson: as their Parent, or as a Parent of a Child they share.
static void
PrivReportStep(const ContextPerson* aPerson, const ContextPerson* aMover, FT_Trace* aTrace) {
	if (PrivIsParentOf(aMover, aPerson)) {
		PrivReportLink(aMover, aPerson, aTrace);
		return;
	}
	const ContextPerson* child = PrivFirstSharedChild(aPerson, aMover);
	assert(child != NULL && "a move that is no step to a Child is one to a co-Parent");
	PrivReportLink(aMover, child, aTrace);
	PrivReportLink(aPerson, child, aTrace);
}

// Walks back along "moved by" onto the cycle, and reports the Relations once round it.
static void
PrivReportConflict(
	const FT_Context* aContext,
	const WorkEntry* aEntries,
	const ContextPerson* aBeyond,
	FT_Trace* aTrace) {
	TraceError(aTrace, "%s: the Generations conflict, through:", theRelationsFile);
	const ContextPerson* start = aBeyond;
	for (size_t i = 0; i < aContext->personCount; ++i) {
		start = aEntries[PrivIndex(aContext, start)].movedBy;
		assert(start != NULL && "a Person beyond the bound has a chain of movers");
	}
	const ContextPerson* person = start;
	for (size_t i = 0; i < aContext->personCount; ++i) {
		const ContextPerson* mover = aEntries[PrivIndex(aContext, person)].movedBy;
		assert(mover != NULL && "every Person on the cycle was moved");
		PrivReportStep(person, mover, aTrace);
		person = mover;
		if (person == start) {
			return;
		}
	}
}

// ----- Generations

// The Person of a working entry, by the same index. The entry has to be one of the entries of the
// Persons, which holds for every entry taken off the stack, as the one that stands for its bottom
// is never taken off.
static ContextPerson*
PrivPersonOfEntry(FT_Context* aContext, const WorkEntry* aEntries, const WorkEntry* aEntry) {
	const size_t index = (size_t)(aEntry - aEntries);
	assert(index < aContext->personCount && "the bottom of the stack is never taken off");
	return &aContext->persons[index];
}

// Whether the Generation of a Person reached a bound counted in Persons. Generations start at 0
// and only grow, so converting one to size_t keeps its value.
static bool
PrivReachesBound(const ContextPerson* aPerson, size_t aBound) {
	assert(aPerson->generation >= 0 && "Generations are never negative");
	return (size_t)aPerson->generation >= aBound;
}

// Moves aMoved down to aGeneration, if that is deeper, and stacks them unless they are stacked;
// aMover is the Person who moves them.
static void
PrivMoveDown(
	const FT_Context* aContext,
	WorkEntry* aEntries,
	WorkEntry** aTop,
	const ContextPerson* aMover,
	ContextPerson* aMoved,
	int aGeneration) {
	if (aMoved->generation >= aGeneration) {
		return;
	}
	aMoved->generation = aGeneration;
	WorkEntry* entry = &aEntries[PrivIndex(aContext, aMoved)];
	entry->movedBy = aMover;
	if (entry->below != NULL) {
		return;
	}
	entry->below = *aTop;
	*aTop = entry;
}

// Pulls the co-Parents of each Child to the Generation of aPerson, then pushes the Child below it;
// the caller made sure that one Generation below aPerson fits an int.
static void
PrivMoveRelatives(
	const FT_Context* aContext,
	WorkEntry* aEntries,
	WorkEntry** aTop,
	ContextPerson* aPerson) {
	const int generation = aPerson->generation;
	assert(aPerson->childCount == 0 || generation < INT_MAX);
	for (size_t i = 0; i < aPerson->childCount; ++i) {
		ContextPerson* child = aPerson->children[i];
		for (size_t j = 0; j < child->parentCount; ++j) {
			if (child->parents[j] == aPerson) {
				continue;
			}
			PrivMoveDown(aContext, aEntries, aTop, aPerson, child->parents[j], generation);
		}
		PrivMoveDown(aContext, aEntries, aTop, aPerson, child, generation + 1);
	}
}

// At most the number of Persons times that number plus one Persons are taken off the stack
// (docs/decisions/adr_0028.md), one in each pass; the loop finds the stack empty in its head,
// without a pass of its own. A count too large to multiply cannot be reached in memory, so the
// largest value serves as the bound.
static unsigned long long
PrivGenerationPasses(size_t aCount) {
	if (aCount >= UINT32_MAX) {
		return ULLONG_MAX;
	}
	const unsigned long long count = aCount;
	return count * (count + 1);
}

static Result
PrivAssignGenerations(FT_Context* aContext, WorkEntry* aEntries, FT_Trace* aTrace) {
	const size_t count = aContext->personCount;
	WorkEntry* bottom = &aEntries[count];
	WorkEntry* top = bottom;
	for (size_t i = 0; i < count; ++i) {
		aContext->persons[i].generation = 0;
		aEntries[i].below = top;
		top = &aEntries[i];
	}
	const unsigned long long passes = PrivGenerationPasses(count);
	for (unsigned long long pass = 0; pass < passes && top != bottom; ++pass) {
		WorkEntry* entry = top;
		top = entry->below;
		entry->below = NULL;
		ContextPerson* person = PrivPersonOfEntry(aContext, aEntries, entry);
		if (PrivReachesBound(person, count)) {
			PrivReportConflict(aContext, aEntries, person, aTrace);
			return RESULT_CONFLICTING_GENERATIONS;
		}
		// Only a Person with Children moves someone one Generation below themselves.
		if (person->childCount > 0 && PrivReachesBound(person, (size_t)INT_MAX)) {
			TraceError(aTrace, "Person %lld: too many Generations", person->person.id);
			return RESULT_TOO_MANY_GENERATIONS;
		}
		PrivMoveRelatives(aContext, aEntries, &top, person);
	}
	assert(top == bottom && "the bound of the loop holds");
	return RESULT_OK;
}

// ----- Siblings and Partners

// Counts the Siblings of aPerson, the Children of their Parents, or else their Partners, the
// Parents of their Children; writes them to aOut unless it is NULL. A Person counts once, through
// the mark in their working entry.
static size_t
PrivCollectRelatives(
	const FT_Context* aContext,
	WorkEntry* aEntries,
	const ContextPerson* aPerson,
	bool aSiblings,
	FT_PersonId* aOut) {
	ContextPerson* const* links = aSiblings ? aPerson->parents : aPerson->children;
	const size_t linkCount = aSiblings ? aPerson->parentCount : aPerson->childCount;
	size_t found = 0;
	for (size_t i = 0; i < linkCount; ++i) {
		ContextPerson* const* others = aSiblings ? links[i]->children : links[i]->parents;
		const size_t otherCount = aSiblings ? links[i]->childCount : links[i]->parentCount;
		for (size_t j = 0; j < otherCount; ++j) {
			WorkEntry* entry = &aEntries[PrivIndex(aContext, others[j])];
			if (others[j] == aPerson || entry->seenFor == aPerson) {
				continue;
			}
			entry->seenFor = aPerson;
			if (aOut != NULL) {
				aOut[found] = others[j]->person.id;
			}
			++found;
		}
	}
	return found;
}

// A mark from an earlier run names the same Person, so it is cleared between two runs.
static void
PrivClearMarks(WorkEntry* aEntries, size_t aCount) {
	for (size_t i = 0; i < aCount; ++i) {
		aEntries[i].seenFor = NULL;
	}
}

// Counts the Siblings or Partners of everyone, allocates one array, and gives each a slice.
static Result
PrivBuildRelatives(FT_Context* aContext, Arena* aArena, WorkEntry* aEntries, bool aSiblings) {
	const size_t count = aContext->personCount;
	size_t total = 0;
	PrivClearMarks(aEntries, count);
	for (size_t i = 0; i < count; ++i) {
		total += PrivCollectRelatives(aContext, aEntries, &aContext->persons[i], aSiblings, NULL);
	}
	FT_PersonId* ids = PrivAllocateArray(aArena, total, sizeof(FT_PersonId));
	if (ids == NULL) {
		return RESULT_OUT_OF_MEMORY;
	}
	PrivClearMarks(aEntries, count);
	size_t position = 0;
	for (size_t i = 0; i < count; ++i) {
		ContextPerson* person = &aContext->persons[i];
		const size_t found =
			PrivCollectRelatives(aContext, aEntries, person, aSiblings, &ids[position]);
		if (aSiblings) {
			person->siblings = &ids[position];
			person->siblingCount = found;
		} else {
			person->partners = &ids[position];
			person->partnerCount = found;
		}
		position += found;
	}
	return RESULT_OK;
}

// ----- Families

// Whether every Person Id of aPart is in aWhole; both are sorted.
static bool
PrivIsSubset(
	const FT_PersonId* aPart,
	size_t aPartCount,
	const FT_PersonId* aWhole,
	size_t aWholeCount) {
	size_t matched = 0;
	for (size_t i = 0; i < aWholeCount && matched < aPartCount; ++i) {
		if (aWhole[i] == aPart[matched]) {
			++matched;
		}
	}
	return matched == aPartCount;
}

static bool
PrivHasSameParents(const ContextPerson* aFirst, const ContextPerson* aSecond) {
	if (aFirst->parentCount != aSecond->parentCount) {
		return false;
	}
	for (size_t i = 0; i < aFirst->parentCount; ++i) {
		if (aFirst->parents[i] != aSecond->parents[i]) {
			return false;
		}
	}
	return true;
}

// Whether aChild adds a Family: it has Parents, and no Child with a smaller Person Id has exactly
// the same ones (lines 3 and 5 of the algorithm in docs/decisions/adr_0029.md).
static bool
PrivAddsFamily(const ContextPerson* aChild) {
	if (aChild->parentCount == 0) {
		return false;
	}
	const ContextPerson* parent = aChild->parents[0];
	for (size_t i = 0; i < parent->childCount; ++i) {
		const ContextPerson* other = parent->children[i];
		if (other->person.id >= aChild->person.id) {
			return true; // the Children are sorted, so no earlier one follows
		}
		if (PrivHasSameParents(other, aChild)) {
			return false;
		}
	}
	return true;
}

// Whether aOther is a Child of every Parent of aChild (line 6 of the algorithm).
static bool
PrivIsCommonChild(const ContextPerson* aChild, const ContextPerson* aOther) {
	return PrivIsSubset(
		aChild->parentIds,
		aChild->parentCount,
		aOther->parentIds,
		aOther->parentCount);
}

// The first run of the algorithm: counts the Families, their Children, and the Families of each
// Person.
static void
PrivCountFamilies(FT_Context* aContext, size_t* aOutFamilies, size_t* aOutChildren) {
	size_t families = 0;
	size_t children = 0;
	for (size_t i = 0; i < aContext->personCount; ++i) {
		ContextPerson* child = &aContext->persons[i];
		if (!PrivAddsFamily(child)) {
			continue;
		}
		++families;
		for (size_t j = 0; j < child->parentCount; ++j) {
			++child->parents[j]->familyCount;
		}
		const ContextPerson* parent = child->parents[0];
		for (size_t j = 0; j < parent->childCount; ++j) {
			if (!PrivIsCommonChild(child, parent->children[j])) {
				continue;
			}
			++parent->children[j]->familyCount;
			++children;
		}
	}
	*aOutFamilies = families;
	*aOutChildren = children;
}

static void
PrivAddFamily(ContextPerson* aPerson, const FT_Family* aFamily) {
	aPerson->families[aPerson->familyCount] = aFamily;
	++aPerson->familyCount;
}

// The second run of the algorithm, which makes the same decisions as the first.
static void
PrivFillFamilies(FT_Context* aContext, FT_Family* aFamilies, FT_PersonId* aChildren) {
	size_t familyAt = 0;
	size_t childAt = 0;
	for (size_t i = 0; i < aContext->personCount; ++i) {
		ContextPerson* child = &aContext->persons[i];
		if (!PrivAddsFamily(child)) {
			continue;
		}
		FT_Family* family = &aFamilies[familyAt];
		++familyAt;
		family->parents = child->parentIds;
		family->parentCount = child->parentCount;
		family->children = &aChildren[childAt];
		family->childCount = 0;
		for (size_t j = 0; j < child->parentCount; ++j) {
			PrivAddFamily(child->parents[j], family);
		}
		const ContextPerson* parent = child->parents[0];
		for (size_t j = 0; j < parent->childCount; ++j) {
			if (!PrivIsCommonChild(child, parent->children[j])) {
				continue;
			}
			aChildren[childAt] = parent->children[j]->person.id;
			++childAt;
			++family->childCount;
			PrivAddFamily(parent->children[j], family);
		}
	}
}

// Builds the Families in one allocation: the Children of the Families first, as a Person Id is at
// least as strictly aligned as the pointers and sizes of a Family, then the Families, then the
// pointers of each Person to their Families.
static Result
PrivBuildFamilies(FT_Context* aContext, Arena* aArena) {
	size_t familyTotal = 0;
	size_t childTotal = 0;
	PrivCountFamilies(aContext, &familyTotal, &childTotal);
	size_t pointerTotal = 0;
	for (size_t i = 0; i < aContext->personCount; ++i) {
		pointerTotal += aContext->persons[i].familyCount;
	}
	const size_t childBytes = PrivArrayBytes(childTotal, sizeof(FT_PersonId));
	const size_t familyBytes = PrivArrayBytes(familyTotal, sizeof(FT_Family));
	const size_t pointerBytes = PrivArrayBytes(pointerTotal, sizeof(FT_Family*));
	void* allocation =
		ArenaAllocate(aArena, PrivSumBytes(PrivSumBytes(childBytes, familyBytes), pointerBytes));
	if (allocation == NULL) {
		return RESULT_OUT_OF_MEMORY;
	}
	FT_PersonId* children = (FT_PersonId*)allocation;
	FT_Family* families = (FT_Family*)PrivArrayAt(allocation, childBytes, sizeof(size_t));
	const FT_Family** pointers =
		(const FT_Family**)PrivArrayAt(allocation, childBytes + familyBytes, sizeof(FT_Family*));
	size_t position = 0;
	for (size_t i = 0; i < aContext->personCount; ++i) {
		ContextPerson* person = &aContext->persons[i];
		person->families = &pointers[position];
		position += person->familyCount;
		person->familyCount = 0;
	}
	PrivFillFamilies(aContext, families, children);
	return RESULT_OK;
}

// ----- The steps

static Result
PrivRunSteps(FT_Context* aContext, Arena* aArena, WorkEntry* aEntries, FT_Trace* aTrace) {
	TraceStep(aTrace, "assigning the Generations");
	Result result = PrivAssignGenerations(aContext, aEntries, aTrace);
	if (result != RESULT_OK) {
		return result;
	}
	TraceStep(aTrace, "collecting the Siblings");
	result = PrivBuildRelatives(aContext, aArena, aEntries, true);
	if (result != RESULT_OK) {
		return result;
	}
	TraceStep(aTrace, "collecting the Partners");
	result = PrivBuildRelatives(aContext, aArena, aEntries, false);
	if (result != RESULT_OK) {
		return result;
	}
	TraceStep(aTrace, "building the Families");
	return PrivBuildFamilies(aContext, aArena);
}

Result
ResolveContext(FT_Context* aContext, Arena* aArena, Arena* aScratch, FT_Trace* aTrace) {
	TraceOpen(aTrace, "ResolveContext", "%zu Persons", aContext->personCount);
	TraceStep(aTrace, "linking Parents and Children");
	const Result linked = PrivLink(aContext, aArena, aTrace);
	if (linked != RESULT_OK) {
		return TraceCloseResult(aTrace, linked);
	}
	// One more entry than Persons, for the bottom of the stack.
	WorkEntry* entries = PrivAllocateArray(aScratch, aContext->personCount + 1, sizeof(WorkEntry));
	if (entries == NULL) {
		return TraceCloseResult(aTrace, RESULT_OUT_OF_MEMORY);
	}
	for (size_t i = 0; i <= aContext->personCount; ++i) {
		const WorkEntry empty = {NULL, NULL, NULL};
		entries[i] = empty;
	}
	return TraceCloseResult(aTrace, PrivRunSteps(aContext, aArena, entries, aTrace));
}
