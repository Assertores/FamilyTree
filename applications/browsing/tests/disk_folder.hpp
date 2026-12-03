#pragma once

// A Data Folder on the disk for the tests of the Browsing Application, as it reads its data with
// the Default Platform.

#include <support/test_support.hpp>

#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <system_error>
#include <vector>

// In the temporary folder of the operating system, removed again afterwards. Tests that need
// several at once give each a name.
class DiskFolder {
public:
	explicit DiskFolder(const std::string& aName = "data")
		: myPath(
			  std::filesystem::temp_directory_path() / "family_tree_browsing_test"
			  / std::filesystem::u8path(aName)) {
		std::filesystem::remove_all(myPath);
		std::filesystem::create_directories(myPath);
	}
	DiskFolder(const DiskFolder&) = delete;
	DiskFolder& operator=(const DiskFolder&) = delete;
	DiskFolder(DiskFolder&&) = delete;
	DiskFolder& operator=(DiskFolder&&) = delete;
	// Only running out of memory can still throw here, which may end the run.
	// NOLINTNEXTLINE(bugprone-exception-escape)
	~DiskFolder() {
		// A folder that cannot be removed is left behind; the next run removes it.
		std::error_code ignored;
		std::filesystem::remove_all(myPath, ignored);
	}

	DiskFolder& AddFile(const std::string& aRelativePath, const std::string& aContent) {
		const auto path = myPath / std::filesystem::u8path(aRelativePath);
		std::filesystem::create_directories(path.parent_path());
		std::ofstream(path, std::ios::binary) << aContent;
		return *this;
	}

	// A copy of a file of tests/data/, e.g. a Picture.
	DiskFolder& CopyFile(const std::string& aRelativePath, const std::string& aTestData) {
		const auto path = myPath / std::filesystem::u8path(aRelativePath);
		std::filesystem::create_directories(path.parent_path());
		std::filesystem::copy_file(
			std::filesystem::u8path(std::string(FT_TEST_DATA) + "/" + aTestData),
			path,
			std::filesystem::copy_options::overwrite_existing);
		return *this;
	}

	// The further keys as in test::PersonFile.
	DiskFolder&
	AddPerson(long long aId, const std::string& aFolder, const std::string& aFurtherKeys = "") {
		return AddFile(aFolder + "/data.json", test::PersonFile(aId, aFurtherKeys));
	}

	DiskFolder& SetRelations(const std::vector<std::string>& aRows) {
		return AddFile("relations.csv", test::RelationsFile(aRows));
	}

	[[nodiscard]] std::filesystem::path Path() const { return myPath; }
	[[nodiscard]] std::string Text() const { return myPath.generic_u8string(); }

private:
	std::filesystem::path myPath;
};
