// The Default Platform on Linux (docs/decisions/adr_0033.md), with the functions of POSIX that
// glibc declares in C99 without a feature test macro.

#include "internal.h"
#include "platform.h"

#include <dirent.h>
#include <family_tree/api.h>
#include <spawn.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>

// The environment of the Application, which the program that opens a file inherits. POSIX
// defines it, but no header declares it without a feature test macro.
extern char** environ;

// Opens the file in $1 with xdg-open in the background, so that the shell ends at once while the
// program keeps running, and is no child of the Application. The path is an argument of the
// shell, never part of the command (docs/decisions/adr_0033.md). 127 if there is no xdg-open.
static const char theOpenScript[] =
	"command -v xdg-open >/dev/null 2>&1 || exit 127; xdg-open \"$1\" >/dev/null 2>&1 &";

// How many names FolderNames holds at first; it doubles whenever it is full.
enum { FIRST_NAME_CAPACITY = 16 };

// The names of the subfolders found so far, in an array in the Arena. The arrays a larger one
// replaced stay in the Arena until it is freed.
typedef struct {
	const char** names;
	size_t capacity;
	size_t count;
} FolderNames;

// Adds a copy of aName, and grows the array first if it is full.
static FT_Result
PrivAddName(Arena* aArena, FolderNames* aNames, const char* aName) {
	if (aNames->count == aNames->capacity) {
		const size_t grown = aNames->capacity == 0 ? FIRST_NAME_CAPACITY : aNames->capacity * 2;
		if (grown > SIZE_MAX / sizeof(const char*)) {
			return FT_ERROR_OUT_OF_MEMORY;
		}
		const char** larger = (const char**)ArenaAllocate(aArena, grown * sizeof(const char*));
		if (larger == NULL) {
			return FT_ERROR_OUT_OF_MEMORY;
		}
		if (aNames->count > 0) {
			(void)memcpy(
				(void*)larger,
				(const void*)aNames->names,
				aNames->count * sizeof(const char*));
		}
		aNames->names = larger;
		aNames->capacity = grown;
	}
	const char* copy = ArenaCopyText(aArena, aName);
	if (copy == NULL) {
		return FT_ERROR_OUT_OF_MEMORY;
	}
	aNames->names[aNames->count] = copy;
	++aNames->count;
	return FT_OK;
}

FT_Result
PlatformListFolders(
	const char* aPath,
	Arena* aArena,
	const char* const** aOutNames,
	size_t* aOutCount,
	FT_Trace* aTrace) {
	*aOutNames = NULL;
	*aOutCount = 0;
	DIR* folder = opendir(aPath);
	if (folder == NULL) {
		TraceError(aTrace, "the folder %s cannot be listed", aPath);
		return FT_ERROR_PLATFORM;
	}
	FolderNames names = {NULL, 0, 0};
	FT_Result result = FT_OK;
	// Each pass reads one entry, and a folder has finitely many.
	for (size_t pass = 0; pass < SIZE_MAX; ++pass) {
		const struct dirent* entry = readdir(folder);
		if (entry == NULL) {
			break;
		}
		if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
			continue;
		}
		// stat follows the path, as the type in the entry can be unknown on some file systems. An
		// entry that cannot be checked, e.g. as it was removed in between, is no folder.
		const ArenaMark beforePath = ArenaGetMark(aArena);
		const char* path = JoinPath(aArena, aPath, entry->d_name, NULL);
		if (path == NULL) {
			result = FT_ERROR_OUT_OF_MEMORY;
			break;
		}
		struct stat status;
		const bool checked = stat(path, &status) == 0;
		ArenaReset(aArena, beforePath);
		if (!checked || !S_ISDIR(status.st_mode)) {
			continue;
		}
		result = PrivAddName(aArena, &names, entry->d_name);
		if (result != FT_OK) {
			break;
		}
	}
	(void)closedir(folder); // the names are read already
	if (result != FT_OK) {
		return result;
	}
	*aOutNames = names.names;
	*aOutCount = names.count;
	return FT_OK;
}

FT_Result
PlatformFileExists(const char* aPath, bool* aOutExists, FT_Trace* aTrace) {
	(void)aTrace; // every failure of stat means that there is no file to read
	struct stat status;
	const bool found = stat(aPath, &status) == 0;
	*aOutExists = found && S_ISREG(status.st_mode);
	return FT_OK;
}

FT_Result
PlatformReadFile(
	const char* aPath,
	Arena* aArena,
	char** aOutContent,
	bool* aOutFound,
	FT_Trace* aTrace) {
	*aOutContent = NULL;
	*aOutFound = false;
	// fopen also opens a folder, whose size then reads as the largest long on some file systems.
	bool exists = false;
	(void)PlatformFileExists(aPath, &exists, aTrace); // always FT_OK
	if (!exists) {
		return FT_OK; // not found, which the Builder reports
	}
	FILE* file = fopen(aPath, "rb");
	if (file == NULL) {
		return FT_OK; // not found, which the Builder reports
	}
	// -1 stands for a failure of fseek as well, as ftell reports its own failures so.
	long length = -1;
	if (fseek(file, 0, SEEK_END) == 0) {
		length = ftell(file);
	}
	if (fseek(file, 0, SEEK_SET) != 0) {
		length = -1;
	}
	char* content = NULL;
	size_t size = 0;
	if (length >= 0) {
		size = (size_t)length; // not negative, and a long fits a size_t on Linux
		content = ArenaAllocate(aArena, size + 1);
	}
	size_t read = 0;
	if (content != NULL) {
		read = fread(content, 1, size, file);
	}
	(void)fclose(file); // the content is read already
	if (length >= 0 && content == NULL) {
		return FT_ERROR_OUT_OF_MEMORY;
	}
	// A failed read leaves its allocation in the Arena until the call is rolled back.
	if (content == NULL || read != size) {
		TraceError(aTrace, "the file %s cannot be read", aPath);
		return FT_ERROR_PLATFORM;
	}
	// The analyzer cannot see that ArenaAllocate returned size + 1 bytes.
	content[size] = '\0'; // NOLINT(clang-analyzer-security.ArrayBound)
	*aOutContent = content;
	*aOutFound = true;
	return FT_OK;
}

// The arguments of a program as posix_spawn takes them. It does not change them, as POSIX
// guarantees, but its declaration lacks the const.
static char* const*
PrivSpawnArguments(const char* const* aArguments) {
	return (char* const*)(uintptr_t)aArguments;
}

FT_Result
PlatformOpen(const char* aPath, FT_Trace* aTrace) {
	// "sh" after the script is $0 of the shell, so that the path is $1.
	const char* const arguments[] = {"sh", "-c", theOpenScript, "sh", aPath, NULL};
	// spawn.h declares pid_t first, through a header that include-cleaner maps to no public one.
	pid_t shell = 0; // NOLINT(misc-include-cleaner)
	if (posix_spawn(&shell, "/bin/sh", NULL, NULL, PrivSpawnArguments(arguments), environ) != 0) {
		TraceError(aTrace, "the shell to open %s cannot be started", aPath);
		return FT_ERROR_PLATFORM;
	}
	int status = 0;
	if (waitpid(shell, &status, 0) != shell) {
		TraceError(aTrace, "the shell to open %s cannot be waited for", aPath);
		return FT_ERROR_PLATFORM;
	}
	if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
		TraceError(aTrace, "xdg-open is missing, or failed to start for %s", aPath);
		return FT_ERROR_PLATFORM;
	}
	return FT_OK;
}
