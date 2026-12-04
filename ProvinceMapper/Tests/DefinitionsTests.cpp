#include "Definitions/Definitions.h"
#include "Localization/LocalizationMapper.h"
#include "Provinces/Pixel.h"
#include "Provinces/Province.h"
#include <gtest/gtest.h>
#include <unordered_set>


class TestableDefinitions: public Definitions
{
  public:
	void addProvince(std::shared_ptr<Province> prov)
	{
		provinces.emplace(prov->gameID, prov);
		provincesByInternalID.emplace(prov->internalID, prov);
		chromaCache.emplace(pixelPack(prov->r, prov->g, prov->b), prov);
	}
};

TEST(DefinitionsTests, GetProvinceForID_ReturnsCorrectProvince)
{
	TestableDefinitions d;
	auto prov = std::make_shared<Province>("42", 10, 20, 30, "England");
	d.addProvince(prov);

	const auto found = d.getProvinceForID("42");
	ASSERT_NE(found, nullptr);
	EXPECT_EQ(found->gameID, "42");
	EXPECT_EQ(found->internalID, prov->internalID);
}

TEST(DefinitionsTests, GetProvinceForID_ReturnsNullForMissing)
{
	TestableDefinitions d;
	EXPECT_EQ(d.getProvinceForID("999"), nullptr);
}

TEST(DefinitionsTests, GetProvinceByInternalID_ReturnsCorrectProvince)
{
	TestableDefinitions d;
	auto prov = std::make_shared<Province>("7", 5, 10, 15, "");
	d.addProvince(prov);

	const auto found = d.getProvinceByInternalID(prov->internalID);
	ASSERT_NE(found, nullptr);
	EXPECT_EQ(found->gameID, "7");
}

TEST(DefinitionsTests, GetProvinceByInternalID_ReturnsNullForMissing)
{
	TestableDefinitions d;
	EXPECT_EQ(d.getProvinceByInternalID(-9999), nullptr);
}

TEST(DefinitionsTests, GetProvinces_KeyIsGameID)
{
	TestableDefinitions d;
	auto p1 = std::make_shared<Province>("100", 1, 0, 0, "P1");
	auto p2 = std::make_shared<Province>("200", 0, 1, 0, "P2");
	d.addProvince(p1);
	d.addProvince(p2);

	const auto& provs = d.getProvinces();
	EXPECT_EQ(provs.size(), 2u);
	EXPECT_NE(provs.find("100"), provs.end());
	EXPECT_NE(provs.find("200"), provs.end());
	EXPECT_EQ(provs.find("100")->second->gameID, "100");
}

TEST(DefinitionsTests, AllProvincesHaveUniqueInternalIDs)
{
	TestableDefinitions d;
	std::vector<std::shared_ptr<Province>> provinces;
	for (int i = 0; i < 100; ++i)
	{
		auto p = std::make_shared<Province>(std::to_string(i), (unsigned char)i, 0, 0, "");
		provinces.push_back(p);
		d.addProvince(p);
	}

	std::unordered_set<int> ids;
	for (const auto& p: provinces)
		ids.insert(p->internalID);
	EXPECT_EQ(ids.size(), 100u);
}

TEST(DefinitionsTests, GetProvinceForChroma_Works)
{
	TestableDefinitions d;
	auto prov = std::make_shared<Province>("55", 100, 150, 200, "");
	d.addProvince(prov);

	const auto found = d.getProvinceForChroma(pixelPack(100, 150, 200));
	ASSERT_NE(found, nullptr);
	EXPECT_EQ(found->gameID, "55");
}

TEST(DefinitionsTests, GetIDForChroma_ReturnsGameID)
{
	TestableDefinitions d;
	auto prov = std::make_shared<Province>("99", 1, 2, 3, "");
	d.addProvince(prov);

	const auto id = d.getIDForChroma(pixelPack(1, 2, 3));
	ASSERT_TRUE(id.has_value());
	EXPECT_EQ(*id, "99");
}
