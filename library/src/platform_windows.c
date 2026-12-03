// The Default Platform on Windows (docs/decisions/adr_0033.md). Paths are UTF-8 in the Library and
// UTF-16 in the functions of Windows that take umlauts, so every operation converts its path into
// a fixed buffer on the stack, with "\" between its parts. Nothing is allocated for it, as opening
// a file runs after the creation.

#include "internal.h"
#include "platform.h"

#include <family_tree/api.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

// The Windows SDK has no mapping from the headers that declare its functions to windows.h, the one
// header that can be included alone, so include-cleaner would ask for headers that do not compile.
// NOLINTBEGIN(misc-include-cleaner)
#include <windows.h>

// The longest path the functions of Windows take, in UTF-16 units with the terminating zero.
enum { WIDE_PATH_CAPACITY = 32768 };

// The longest name of an entry of a folder in UTF-8, with the terminating zero: an entry has at
// most MAX_PATH UTF-16 units, and each of them takes at most 3 bytes.
enum { NAME_CAPACITY = 3 * MAX_PATH };

// How many names FolderNames holds at first; it doubles whenever it is full.
enum { FIRST_NAME_CAPACITY = 16 };

// ShellExecuteW reports an error by a result of at most this value.
static const INT_PTR theLastShellError = 32;

// aPath as a path of Windows in aOut, which holds WIDE_PATH_CAPACITY units. False if aPath is not
// valid UTF-8, or too long.
static bool
PrivWidePath(const char* aPath, wchar_t* aOut) {
	const int length =
		MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, aPath, -1, aOut, WIDE_PATH_CAPACITY);
	if (length <= 0) {
		return false;
	}
	for (int i = 0; i < length; ++i) {
		if (aOut[i] == L'/') {
			aOut[i] = L'\\';
		}
	}
	return true;
}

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

// The name of an entry that is a subfolder in UTF-8 in aOut, which holds NAME_CAPACITY bytes. False
// for an entry that is no subfolder, i.e. a file, "." or "..", and for a name that has no UTF-8
// form, which cannot be a Person Folder. Hidden folders are subfolders.
static bool
PrivSubfolderName(const WIN32_FIND_DATAW* aEntry, char* aOut) {
	if ((aEntry->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
		return false;
	}
	if (wcscmp(aEntry->cFileName, L".") == 0 || wcscmp(aEntry->cFileName, L"..") == 0) {
		return false;
	}
	const int written = WideCharToMultiByte(
		CP_UTF8,
		WC_ERR_INVALID_CHARS,
		aEntry->cFileName,
		-1,
		aOut,
		NAME_CAPACITY,
		NULL,
		NULL);
	return written > 0;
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
	// The pattern "/*" finds every entry. Windows collapses the "//" of a path that ends in "/".
	const ArenaMark beforePattern = ArenaGetMark(aArena);
	const char* pattern = JoinPath(aArena, aPath, "*", NULL);
	if (pattern == NULL) {
		return FT_ERROR_OUT_OF_MEMORY;
	}
	wchar_t widePattern[WIDE_PATH_CAPACITY];
	const bool converted = PrivWidePath(pattern, widePattern);
	ArenaReset(aArena, beforePattern);
	if (!converted) {
		TraceError(aTrace, "the folder %s has no path that Windows takes", aPath);
		return FT_ERROR_PLATFORM;
	}
	WIN32_FIND_DATAW entry;
	HANDLE search = FindFirstFileW(widePattern, &entry);
	if (search == INVALID_HANDLE_VALUE) {
		// Only the root of a drive can have no entry at all, not even "." and "..".
		if (GetLastError() == ERROR_FILE_NOT_FOUND) {
			return FT_OK;
		}
		TraceError(aTrace, "the folder %s cannot be listed", aPath);
		return FT_ERROR_PLATFORM;
	}
	FolderNames names = {NULL, 0, 0};
	FT_Result result = FT_OK;
	// Each pass reads one entry, and a folder has finitely many.
	for (BOOL found = TRUE; found != FALSE; found = FindNextFileW(search, &entry)) {
		char name[NAME_CAPACITY];
		if (!PrivSubfolderName(&entry, name)) {
			continue;
		}
		result = PrivAddName(aArena, &names, name);
		if (result != FT_OK) {
			break;
		}
	}
	if (result == FT_OK && GetLastError() != ERROR_NO_MORE_FILES) {
		TraceError(aTrace, "the folder %s cannot be listed", aPath);
		result = FT_ERROR_PLATFORM;
	}
	(void)FindClose(search); // the entries are read already
	if (result != FT_OK) {
		return result;
	}
	*aOutNames = names.names;
	*aOutCount = names.count;
	return FT_OK;
}

FT_Result
PlatformFileExists(const char* aPath, bool* aOutExists, FT_Trace* aTrace) {
	(void)aTrace; // every failure means that there is no file to read
	*aOutExists = false;
	wchar_t path[WIDE_PATH_CAPACITY];
	if (!PrivWidePath(aPath, path)) {
		return FT_OK;
	}
	const DWORD attributes = GetFileAttributesW(path);
	*aOutExists =
		attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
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
	wchar_t path[WIDE_PATH_CAPACITY];
	if (!PrivWidePath(aPath, path)) {
		return FT_OK; // not found, which the Builder reports
	}
	// _wfopen_s, as the Microsoft runtime deprecates _wfopen. It leaves file NULL on an error, also
	// for a folder.
	FILE* file = NULL;
	(void)_wfopen_s(&file, path, L"rb");
	if (file == NULL) {
		return FT_OK; // not found, which the Builder reports
	}
	// -1 stands for a failure of fseek as well, as ftell reports its own failures so. A file larger
	// than a long, i.e. 2 GiB, cannot be read.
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
		size = (size_t)length; // not negative, and a long fits a size_t on Windows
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

// Whether ShellExecuteW started a program. Its result is an HINSTANCE only for compatibility with
// 16-bit Windows; Microsoft documents to read it as an INT_PTR.
static bool
PrivShellSucceeded(HINSTANCE aResult) {
	return (INT_PTR)aResult > theLastShellError;
}

FT_Result
PlatformOpen(const char* aPath, FT_Trace* aTrace) {
	wchar_t path[WIDE_PATH_CAPACITY];
	if (!PrivWidePath(aPath, path)) {
		TraceError(aTrace, "the file %s has no path that Windows takes", aPath);
		return FT_ERROR_PLATFORM;
	}
	// The path is an argument of its own, never part of a command (docs/decisions/adr_0033.md).
	HINSTANCE result = ShellExecuteW(NULL, L"open", path, NULL, NULL, SW_SHOWNORMAL);
	if (!PrivShellSucceeded(result)) {
		TraceError(aTrace, "no program could be started to open %s", aPath);
		return FT_ERROR_PLATFORM;
	}
	return FT_OK;
}

// NOLINTEND(misc-include-cleaner)
