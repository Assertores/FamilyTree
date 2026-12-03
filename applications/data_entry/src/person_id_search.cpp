#include "person_id_search.hpp"

#include "person_file_document.hpp"

#include <algorithm>
#include <filesystem>
#include <optional>
#include <system_error>
#include <vector>

namespace {

// The folders directly within a folder, sorted, so that the result does not depend on the order
// the operating system lists them in. What cannot be listed is left out.
std::vector<std::filesystem::path>
PrivSubfolders(const std::filesystem::path& aFolder) {
	std::vector<std::filesystem::path> folders;
	std::error_code error;
	// Ends, as each pass moves to the next entry, and an error moves the iterator to the end.
	for (std::filesystem::directory_iterator entry(aFolder, error), end; entry != end;
		 entry.increment(error)) {
		std::error_code notAFolder;
		if (entry->is_directory(notAFolder)) {
			folders.push_back(entry->path());
		}
	}
	std::sort(folders.begin(), folders.end());
	return folders;
}

// Whether both are the same folder, also when their paths are written differently.
bool
PrivIsSameFolder(const std::filesystem::path& aLeft, const std::filesystem::path& aRight) {
	std::error_code missing;
	return std::filesystem::equivalent(aLeft, aRight, missing);
}

} // namespace

std::filesystem::path
PersonFileIn(const std::filesystem::path& aPersonFolder) {
	return aPersonFolder / "data.json";
}

std::optional<std::filesystem::path>
FindOtherPersonFile(const std::filesystem::path& aPersonFolder, long long aPersonId) {
	for (const auto& folder : PrivSubfolders(aPersonFolder.parent_path())) {
		if (PrivIsSameFolder(folder, aPersonFolder)) {
			continue;
		}
		std::filesystem::path personFile = PersonFileIn(folder);
		PersonFileDocument document;
		if (PersonFileDocument::Open(personFile, document) != OpenResult::Opened) {
			continue;
		}
		if (document.Details().id == aPersonId) {
			return personFile;
		}
	}
	return std::nullopt;
}
