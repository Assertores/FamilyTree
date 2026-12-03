// The Default Platform on every operating system without a file of its own
// (docs/decisions/adr_0033.md): every operation fails with FT_ERROR_NOT_SUPPORTED. An Application
// on such a system answers every Question itself (docs/requirements/req_0037.md), or a new file
// implements platform.h for it.

#include "internal.h"
#include "platform.h"

#include <family_tree/api.h>
#include <stdbool.h>
#include <stddef.h>

FT_Result
PlatformListFolders(
	const char* aPath,
	Arena* aArena,
	const char* const** aOutNames,
	size_t* aOutCount,
	FT_Trace* aTrace) {
	(void)aArena;
	*aOutNames = NULL;
	*aOutCount = 0;
	TraceError(aTrace, "no Default Platform on this operating system to list %s", aPath);
	return FT_ERROR_NOT_SUPPORTED;
}

FT_Result
PlatformFileExists(const char* aPath, bool* aOutExists, FT_Trace* aTrace) {
	*aOutExists = false;
	TraceError(aTrace, "no Default Platform on this operating system to check %s", aPath);
	return FT_ERROR_NOT_SUPPORTED;
}

FT_Result
PlatformReadFile(
	const char* aPath,
	Arena* aArena,
	char** aOutContent,
	bool* aOutFound,
	FT_Trace* aTrace) {
	(void)aArena;
	*aOutContent = NULL;
	*aOutFound = false;
	TraceError(aTrace, "no Default Platform on this operating system to read %s", aPath);
	return FT_ERROR_NOT_SUPPORTED;
}

FT_Result
PlatformOpen(const char* aPath, FT_Trace* aTrace) {
	TraceError(aTrace, "no Default Platform on this operating system to open %s", aPath);
	return FT_ERROR_NOT_SUPPORTED;
}
