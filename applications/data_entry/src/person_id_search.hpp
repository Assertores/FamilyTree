#pragma once

// The search for a Person Id in a Data Folder (docs/decisions/adr_0038.md).

#include <filesystem>
#include <optional>

// Where the Person File of a Person Folder is (docs/requirements/req_0001.md).
std::filesystem::path PersonFileIn(const std::filesystem::path& aPersonFolder);

// The first Person File of the Data Folder around aPersonFolder with the given Person Id, apart
// from the one in aPersonFolder itself. A file that does not open as a Person File is skipped.
std::optional<std::filesystem::path> FindOtherPersonFile(
	const std::filesystem::path& aPersonFolder,
	long long aPersonId);
