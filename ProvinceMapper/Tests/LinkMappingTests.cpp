#include "LinkMapper/LinkMapping.h"
#include "Provinces/Province.h"
#include <gtest/gtest.h>
#include <memory>
#include <sstream>

class StubDefs: public DefinitionsInterface
{
  public:
	void addProvince(std::shared_ptr<Province> p) { provinces.emplace(p->gameID, p); }

	void registerPixel(int, int, unsigned char, unsigned char, unsigned char) override {}
	void registerBorderPixel(int, int, unsigned char, unsigned char, unsigned char) override {}
	void loadLocalizations(const LocalizationMapper&, LocalizationMapper::LocType) override {}
	void loadVic3Regions(const std::filesystem::path&) override {}
	void registerNeighbor(unsigned int, unsigned int) override {}
	void ditchAdjacencies(const std::filesystem::path&) override {}
	std::map<unsigned int, std::set<unsigned int>> getNeighborChromas() const override { return {}; }
	std::optional<std::string> getNameForChroma(unsigned int) override { return std::nullopt; }
	std::optional<std::string> getMiscForChroma(unsigned int) override { return std::nullopt; }
	std::optional<std::string> getIDForChroma(unsigned int) override { return std::nullopt; }
	std::shared_ptr<Province> getProvinceForChroma(unsigned int) override { return nullptr; }
	std::shared_ptr<Province> getProvinceForID(const std::string& id) override
	{
		if (const auto it = provinces.find(id); it != provinces.end())
			return it->second;
		return nullptr;
	}
	std::shared_ptr<Province> getProvinceByInternalID(int id) override
	{
		for (const auto& [key, prov]: provinces)
			if (prov->internalID == id)
				return prov;
		return nullptr;
	}
};

TEST(LinkMappingTests, OutputUsesGameID)
{
	auto srcDefs = std::make_shared<StubDefs>();
	auto tgtDefs = std::make_shared<StubDefs>();

	auto p1 = std::make_shared<Province>("42", 1, 0, 0, "England");
	auto p2 = std::make_shared<Province>("99", 0, 1, 0, "France");
	srcDefs->addProvince(p1);
	tgtDefs->addProvince(p2);

	const std::string input = "{ source = 42 target = 99 }";
	std::istringstream stream(input);
	const LinkMapping lm(stream, srcDefs, tgtDefs, "source", "target", 1);

	std::ostringstream out;
	out << lm;
	const auto output = out.str();

	// The output must contain the gameID strings, not integers
	EXPECT_NE(output.find("source = 42"), std::string::npos);
	EXPECT_NE(output.find("target = 99"), std::string::npos);
}

TEST(LinkMappingTests, AddSourceByGameID)
{
	auto srcDefs = std::make_shared<StubDefs>();
	auto tgtDefs = std::make_shared<StubDefs>();
	auto p = std::make_shared<Province>("7", 0, 0, 0, "Rome");
	srcDefs->addProvince(p);

	LinkMapping lm(srcDefs, tgtDefs, "s", "t", 1);
	lm.addSource("7");
	ASSERT_EQ(lm.getSources().size(), 1u);
	EXPECT_EQ(lm.getSources()[0]->gameID, "7");
}

TEST(LinkMappingTests, AddSourceIdempotent)
{
	auto srcDefs = std::make_shared<StubDefs>();
	auto tgtDefs = std::make_shared<StubDefs>();
	auto p = std::make_shared<Province>("7", 0, 0, 0, "");
	srcDefs->addProvince(p);

	LinkMapping lm(srcDefs, tgtDefs, "s", "t", 1);
	lm.addSource("7");
	lm.addSource("7"); // second add should be ignored
	EXPECT_EQ(lm.getSources().size(), 1u);
}

TEST(LinkMappingTests, ToggleSourceAddsWhenMissing)
{
	auto srcDefs = std::make_shared<StubDefs>();
	auto tgtDefs = std::make_shared<StubDefs>();
	auto p = std::make_shared<Province>("42", 0, 0, 0, "");
	srcDefs->addProvince(p);

	LinkMapping lm(srcDefs, tgtDefs, "s", "t", 1);
	const auto resultAdd = lm.toggleSource("42");
	EXPECT_EQ(resultAdd, Mapping::MAPPED);
	EXPECT_EQ(lm.getSources().size(), 1u);
}

TEST(LinkMappingTests, ToggleSourceRemovesWhenPresent)
{
	auto srcDefs = std::make_shared<StubDefs>();
	auto tgtDefs = std::make_shared<StubDefs>();
	auto p = std::make_shared<Province>("42", 0, 0, 0, "");
	srcDefs->addProvince(p);

	LinkMapping lm(srcDefs, tgtDefs, "s", "t", 1);
	const auto result1 = lm.toggleSource("42");						 // add
	[[maybe_unused]] const auto result2 = lm.toggleSource("42"); // remove
	EXPECT_EQ(result1, Mapping::MAPPED);
	EXPECT_EQ(result2, Mapping::UNMAPPED);
	EXPECT_EQ(lm.getSources().size(), 0u);
}

TEST(LinkMappingTests, CommentOnlyOutput)
{
	auto srcDefs = std::make_shared<StubDefs>();
	auto tgtDefs = std::make_shared<StubDefs>();
	const std::string input = R"({ comment = "This is a comment" })";
	std::istringstream stream(input);
	const LinkMapping lm(stream, srcDefs, tgtDefs, "s", "t", 1);

	std::ostringstream out;
	out << lm;
	EXPECT_NE(out.str().find("comment = \"This is a comment\""), std::string::npos);
	EXPECT_EQ(lm.getSources().size(), 0u);
	EXPECT_EQ(lm.getTargets().size(), 0u);
}
