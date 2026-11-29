// The Default Platform: the operations every operating system implements in a source file of its
// own, of which the build compiles exactly one (docs/decisions/adr_0033.md). It knows nothing
// about Questions; the Builder decides what to ask it. Paths are UTF-8, with "/" between their
// parts (docs/decisions/adr_0041.md).
#ifndef FT_PLATFORM_H
#define FT_PLATFORM_H

#include "internal.h"

#include <family_tree/api.h>
#include <stdbool.h>
#include <stddef.h>

// The first three are the operations of the Platform (docs/glossary.md#platform). Their results
// look like the answer of an Application after the Builder copied it.

// The names of the subfolders of aPath, allocated in aArena; NULL if there are none.
// FT_ERROR_PLATFORM if aPath cannot be listed.
FT_Result PlatformListFolders(
	const char* aPath,
	Arena* aArena,
	const char* const** aOutNames,
	size_t* aOutCount,
	FT_Trace* aTrace);
// Whether the file aPath exists.
FT_Result PlatformFileExists(const char* aPath, bool* aOutExists, FT_Trace* aTrace);
// The content of the file aPath, zero terminated and allocated in aArena; aOutFound is false if
// the file cannot be opened, and the content is NULL then. FT_ERROR_PLATFORM if it was opened but
// cannot be read.
FT_Result PlatformReadFile(
	const char* aPath,
	Arena* aArena,
	char** aOutContent,
	bool* aOutFound,
	FT_Trace* aTrace);

// Opens the file aPath with the program the operating system uses for it, and returns without
// waiting for the program. Allocates nothing, as it runs after the creation. FT_ERROR_PLATFORM if
// the program could not be started.
FT_Result PlatformOpen(const char* aPath, FT_Trace* aTrace);

#endif // FT_PLATFORM_H
