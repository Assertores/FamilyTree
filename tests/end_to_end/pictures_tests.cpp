// End-to-end tests of docs/features/ftr_0006.md, Looking at the Pictures of a Person, on the
// Library side: the Pictures the carousel of the Browsing Application gets, in their order.
// Showing them one at a time and switching between them is checked with Qt Test
// (docs/decisions/adr_0035.md).

#include "pictures_tests.hpp"

#include "end_to_end.hpp"

#include <check.hpp>
#include <family_tree/api.h>
#include <support/test_support.hpp>

#include <cstddef>
#include <filesystem>
#include <string>
#include <system_error>

namespace {

using end_to_end::DataFolders;
using end_to_end::Open;
using test::ContextGuard;
using test::TraceBuffer;

// Whether the Picture paths of Person 1 of tests/data/media/ are its two Pictures, in the order of
// the Person File, within the Person Folder below the given Data Folder.
bool
HasBothPicturesIn(const FT_Context* aContext, const std::filesystem::path& aDataFolder) {
	const char* const* paths = nullptr;
	size_t count = 0;
	CHECK(FT_GetPicturePaths(aContext, 1, &paths, &count, nullptr), FT_OK);
	CHECK(count, 2U);
	const auto personFolder = aDataFolder / "1_Anna_Berger";
	CHECK(
		std::filesystem::equivalent(
			std::filesystem::u8path(paths[0]),
			personFolder / "Portrait.png"),
		true);
	CHECK(
		std::filesystem::equivalent(
			std::filesystem::u8path(paths[1]),
			personFolder / "Bilder" / "Garten.png"),
		true);
	return true;
}

// A copy of a Data Folder of tests/data/ in the temporary folder of the operating system, as if it
// had been copied to another computer; removed again afterwards.
class CopiedDataFolder {
public:
	explicit CopiedDataFolder(const std::string& aName)
		: myPath(std::filesystem::temp_directory_path() / "family_tree_copied_data_folder") {
		std::filesystem::remove_all(myPath);
		std::filesystem::copy(
			DataFolders() / std::filesystem::u8path(aName),
			myPath,
			std::filesystem::copy_options::recursive);
	}
	CopiedDataFolder(const CopiedDataFolder&) = delete;
	CopiedDataFolder& operator=(const CopiedDataFolder&) = delete;
	CopiedDataFolder(CopiedDataFolder&&) = delete;
	CopiedDataFolder& operator=(CopiedDataFolder&&) = delete;
	// Only running out of memory can still throw here, which may end the run.
	// NOLINTNEXTLINE(bugprone-exception-escape)
	~CopiedDataFolder() {
		// A folder that cannot be removed is left behind; the next run removes it.
		std::error_code ignored;
		std::filesystem::remove_all(myPath, ignored);
	}

	[[nodiscard]] const std::filesystem::path& Path() const { return myPath; }

private:
	std::filesystem::path myPath;
};

// docs/features/ftr_0006.md#looking-at-the-pictures
bool
ThePicturesInThePersonFolderAreOffered() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("media", context, trace), FT_OK);
	CHECK(HasBothPicturesIn(context.Get(), DataFolders() / "media"), true);
	return true;
}

// docs/features/ftr_0006.md#after-moving-the-data-folder
bool
ThePicturesAreFoundAfterTheDataFolderWasCopied() {
	const CopiedDataFolder copy("media");
	ContextGuard context;
	TraceBuffer trace;
	CHECK(FT_Create(copy.Path().u8string().c_str(), &context, &trace), FT_OK);
	CHECK(HasBothPicturesIn(context.Get(), copy.Path()), true);
	return true;
}

// docs/features/ftr_0006.md#a-person-without-pictures
// Showing the Pictures of a Person without any the default way opens nothing, and the Context
// stays usable.
bool
APersonWithoutPicturesHasNoneToShow() {
	ContextGuard context;
	TraceBuffer trace;
	CHECK(Open("media", context, trace), FT_OK);
	const char* const* paths = nullptr;
	size_t count = 1;
	CHECK(FT_GetPicturePaths(context.Get(), 2, &paths, &count, nullptr), FT_OK);
	CHECK(count, 0U);
	CHECK(FT_ShowPicturesOfPerson(context.Get(), 2, nullptr), FT_OK);
	const FT_Person* person = nullptr;
	CHECK(FT_GetPerson(context.Get(), 2, &person, nullptr), FT_OK);
	return true;
}

} // namespace

bool
PicturesSuite() {
	auto result = SUITE("Looking at the Pictures of a Person");
	result &= RUN(ThePicturesInThePersonFolderAreOffered);
	result &= RUN(ThePicturesAreFoundAfterTheDataFolderWasCopied);
	result &= RUN(APersonWithoutPicturesHasNoneToShow);
	return result;
}
