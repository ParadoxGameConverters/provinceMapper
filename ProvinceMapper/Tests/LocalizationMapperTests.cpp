#include "Definitions/Definitions.h"
#include "Localization/LocalizationMapper.h"
#include "Provinces/Province.h"
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <string>

namespace
{

// A per-test scratch directory, removed on destruction.
class TempDir
{
  public:
	TempDir()
	{
		static auto counter = 0;
		path = std::filesystem::temp_directory_path() / ("provinceMapperLocMapperTest_" + std::to_string(++counter));
		std::filesystem::create_directories(path);
	}

	~TempDir()
	{
		std::error_code ec;
		std::filesystem::remove_all(path, ec);
	}
	TempDir(const TempDir&) = delete;
	TempDir& operator=(const TempDir&) = delete;

	[[nodiscard]] const std::filesystem::path& getPath() const { return path; }

  private:
	std::filesystem::path path;
};

void writeFile(const std::filesystem::path& path, const std::string& contents)
{
	std::filesystem::create_directories(path.parent_path());
	std::ofstream file(path);
	if (!file.is_open())
		throw std::runtime_error("Failed to create scratch file " + path.string());
	file << contents;
	if (!file)
		throw std::runtime_error("Failed to write scratch file " + path.string());
}

const std::string englishYml = "l_english:\n PROV2:0 \"Testville\"\n PROV3:0 \"Extra\"\n";
const std::string mappingsFile = "0.0.0 = {\n\tlink = { vic2 = 1 hoi4 = 2 }\n}\n";

} // namespace

TEST(LocalizationMapperTests, ScrapeTargetLocsNearLinkFile_FindsLocsOneDirectoryUpFromMappings)
{
	TempDir tmp;
	const auto& mappingsDir = tmp.getPath() / "configurables";
	writeFile(mappingsDir / "province_mappings.txt", mappingsFile);
	// The Vic2ToHoI4 layout: province names parked one directory above the mappings folder.
	writeFile(tmp.getPath() / "!provincenames_l_english.yml", englishYml);

	LocalizationMapper locMapper;
	locMapper.scrapeTargetLocsNearLinkFile(mappingsDir / "province_mappings.txt");

	const auto loc = locMapper.getLocForTargetKey("PROV2");
	ASSERT_TRUE(loc);
	EXPECT_EQ(*loc, "Testville");
	EXPECT_FALSE(locMapper.getLocForSourceKey("PROV2"));
}

TEST(LocalizationMapperTests, ScrapeTargetLocsNearLinkFile_FindsLocsBesideMappings)
{
	TempDir tmp;
	const auto& mappingsDir = tmp.getPath() / "configurables";
	writeFile(mappingsDir / "province_mappings.txt", mappingsFile);
	writeFile(mappingsDir / "province_names_l_english.yml", englishYml);

	LocalizationMapper locMapper;
	locMapper.scrapeTargetLocsNearLinkFile(mappingsDir / "province_mappings.txt");

	const auto loc = locMapper.getLocForTargetKey("PROV2");
	ASSERT_TRUE(loc);
	EXPECT_EQ(*loc, "Testville");
}

TEST(LocalizationMapperTests, ScrapeTargetLocsNearLinkFile_IgnoresNonLocFiles)
{
	TempDir tmp;
	const auto& mappingsDir = tmp.getPath() / "configurables";
	writeFile(mappingsDir / "province_mappings.txt", mappingsFile);
	// Mapping/config txt files must not be misparsed as locs.
	writeFile(tmp.getPath() / "notes.txt", "PROV2:0 \"NotALoc\"\nPROV99;NotALoc\n");

	LocalizationMapper locMapper;
	locMapper.scrapeTargetLocsNearLinkFile(mappingsDir / "province_mappings.txt");

	EXPECT_FALSE(locMapper.getLocForTargetKey("PROV2"));
	EXPECT_FALSE(locMapper.getLocForTargetKey("PROV99"));
}

TEST(LocalizationMapperTests, ScrapeTargetLocsNearLinkFile_IsNotRecursive)
{
	TempDir tmp;
	const auto& mappingsDir = tmp.getPath() / "configurables";
	writeFile(mappingsDir / "province_mappings.txt", mappingsFile);
	writeFile(tmp.getPath() / "deep" / "province_names_l_english.yml", englishYml);

	LocalizationMapper locMapper;
	locMapper.scrapeTargetLocsNearLinkFile(mappingsDir / "province_mappings.txt");

	EXPECT_FALSE(locMapper.getLocForTargetKey("PROV2"));
}

TEST(LocalizationMapperTests, ScrapeTargetLocsNearLinkFile_ToleratesMissingDirectories)
{
	TempDir tmp;

	LocalizationMapper locMapper;
	locMapper.scrapeTargetLocsNearLinkFile("bare_mappings.txt");										// no directories at all
	locMapper.scrapeTargetLocsNearLinkFile(tmp.getPath() / "nowhere" / "province_mappings.txt"); // nonexistent folder
	locMapper.scrapeTargetLocsNearLinkFile("");																					 // empty path

	EXPECT_FALSE(locMapper.getLocForTargetKey("PROV2"));
}

TEST(LocalizationMapperTests, ScrapeExtraTargetFile_LoadsCsv)
{
	TempDir tmp;
	writeFile(tmp.getPath() / "extra.csv", "# comment\nPROV5;Province Five;;\n");

	LocalizationMapper locMapper;
	locMapper.scrapeExtraTargetFile(tmp.getPath() / "extra.csv");

	const auto loc = locMapper.getLocForTargetKey("PROV5");
	ASSERT_TRUE(loc);
	EXPECT_EQ(*loc, "Province Five");
}

TEST(LocalizationMapperTests, ScrapeExtraTargetFile_ToleratesMissingFile)
{
	LocalizationMapper locMapper;
	locMapper.scrapeExtraTargetFile(std::filesystem::temp_directory_path() / "provinceMapperDefinitelyNotHere.yml");
	EXPECT_FALSE(locMapper.getLocForTargetKey("PROV2"));
}

TEST(LocalizationMapperTests, ExtraTargetLocsFlowIntoProvinceNames)
{
	TempDir tmp;
	const auto& mapDir = tmp.getPath() / "map";
	writeFile(mapDir / "definition.csv", "province;red;green;blue;and_coastal_allowed;x\n2;10;20;30;true;x\n3;30;20;10;true;x\n");
	const auto& mappingsDir = tmp.getPath() / "configurables";
	writeFile(mappingsDir / "province_mappings.txt", mappingsFile);
	writeFile(tmp.getPath() / "!provincenames_l_english.yml", englishYml);

	LocalizationMapper locMapper;
	locMapper.scrapeTargetLocsNearLinkFile(mappingsDir / "province_mappings.txt");

	Definitions definitions;
	definitions.loadDefinitions(mapDir, locMapper, LocalizationMapper::LocType::TARGET);

	const auto& province = definitions.getProvinceForID("2");
	ASSERT_NE(province, nullptr);
	ASSERT_TRUE(province->locName);
	EXPECT_EQ(*province->locName, "Testville");
}
