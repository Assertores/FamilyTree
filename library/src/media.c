// Showing Pictures and playing Recordings with the programs of the operating system, for every
// operating system (docs/decisions/adr_0006.md); the Default Platform opens the files
// (docs/decisions/adr_0033.md).

#include "internal.h"
#include "platform.h"

#include <family_tree/api.h>
#include <stddef.h>

// Opens a Media file in a public call of its own, with aFunction as its name in the Trace.
static FT_Result
PrivOpenMedia(const char* aFunction, const char* aPath, FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, aFunction, "%s", aPath != NULL ? aPath : "");
	if (aPath == NULL) {
		TraceError(aOutTrace, "the path is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	return TraceEndCall(aOutTrace, PlatformOpen(aPath, aOutTrace));
}

// Pictures and Recordings are opened alike for now, but by functions of their own, so that each
// can be opened differently later.
FT_Result
FT_DefaultShowPicture(const char* aPath, FT_Trace* aOutTrace) {
	return PrivOpenMedia("FT_DefaultShowPicture", aPath, aOutTrace);
}

FT_Result
FT_DefaultPlayRecording(const char* aPath, FT_Trace* aOutTrace) {
	return PrivOpenMedia("FT_DefaultPlayRecording", aPath, aOutTrace);
}

// The Person of a convenience function, or NULL after reporting that it is unknown.
static const ContextPerson*
PrivFindForMedia(const FT_Context* aContext, FT_PersonId aPerson, FT_Trace* aOutTrace) {
	const ContextPerson* person = FindPerson(aContext, aPerson);
	if (person == NULL) {
		TraceError(aOutTrace, "unknown Person Id %lld", aPerson);
	}
	return person;
}

// The convenience functions call the Default Platform directly, not the public defaults, so that
// a public call never runs within another one.

FT_Result
FT_ShowPicturesOfPerson(const FT_Context* aContext, FT_PersonId aPerson, FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_ShowPicturesOfPerson", "%lld", aPerson);
	if (aContext == NULL) {
		TraceError(aOutTrace, "the Context is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	const ContextPerson* person = PrivFindForMedia(aContext, aPerson, aOutTrace);
	if (person == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	// Every Picture is tried, also after one failed, and the first error is returned.
	FT_Result result = FT_OK;
	for (size_t i = 0; i < person->pictureCount; ++i) {
		const FT_Result opened = PlatformOpen(person->pictures[i], aOutTrace);
		if (result == FT_OK) {
			result = opened;
		}
	}
	return TraceEndCall(aOutTrace, result);
}

FT_Result
FT_PlayRecordingOfPerson(const FT_Context* aContext, FT_PersonId aPerson, FT_Trace* aOutTrace) {
	TraceOpen(aOutTrace, "FT_PlayRecordingOfPerson", "%lld", aPerson);
	if (aContext == NULL) {
		TraceError(aOutTrace, "the Context is NULL");
		return TraceEndCall(aOutTrace, FT_ERROR_INVALID_ARGUMENT);
	}
	const ContextPerson* person = PrivFindForMedia(aContext, aPerson, aOutTrace);
	if (person == NULL) {
		return TraceEndCall(aOutTrace, FT_ERROR_UNKNOWN_PERSON);
	}
	if (person->recording == NULL) {
		TraceStep(aOutTrace, "no Recording to play");
		return TraceEndCall(aOutTrace, FT_OK);
	}
	return TraceEndCall(aOutTrace, PlatformOpen(person->recording, aOutTrace));
}
