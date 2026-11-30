#include "Provinces/Province.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <memory>
#include <thread>
#include <vector>

TEST(ProvinceTests, ConstructionAssignsGameID)
{
	const Province p("42", 100, 200, 50, "SomeName");
	EXPECT_EQ(p.gameID, "42");
}

TEST(ProvinceTests, ConstructionAssignsColor)
{
	const Province p("1", 10, 20, 30, "");
	EXPECT_EQ(p.r, 10);
	EXPECT_EQ(p.g, 20);
	EXPECT_EQ(p.b, 30);
}

TEST(ProvinceTests, ConstructionAssignsMapDataName)
{
	const Province p("1", 0, 0, 0, "England");
	EXPECT_EQ(p.mapDataName, "England");
}

TEST(ProvinceTests, EachProvinceGetsUniqueInternalID)
{
	const Province p1("1", 0, 0, 0, "");
	const Province p2("2", 0, 0, 1, "");
	const Province p3("3", 0, 1, 0, "");
	EXPECT_NE(p1.internalID, p2.internalID);
	EXPECT_NE(p2.internalID, p3.internalID);
	EXPECT_NE(p1.internalID, p3.internalID);
}

TEST(ProvinceTests, OperatorEqualUsesInternalID)
{
	Province p1("42", 1, 2, 3, "");
	Province p2("42", 1, 2, 3, ""); // same gameID but different internalID
	// Two separately constructed Province objects have different internalIDs even if gameID is the same
	EXPECT_NE(p1, p2);
}

TEST(ProvinceTests, OperatorEqualSameObject)
{
	const Province p("1", 0, 0, 0, "");
	EXPECT_EQ(p, p);
}

TEST(ProvinceTests, OperatorLessUsesInternalID)
{
	const Province p1("100", 0, 0, 0, ""); // created first → lower internalID
	const Province p2("1", 0, 0, 1, "");	// created second → higher internalID
	EXPECT_LT(p1, p2);							// p1 has lower internalID
}

TEST(ProvinceTests, OperatorNotEqualUsesInternalID)
{
	const Province p1("1", 0, 0, 0, "");
	const Province p2("1", 0, 0, 1, ""); // different internalID
	EXPECT_NE(p1, p2);
}

TEST(ProvinceTests, BespokeNameUsesLocName)
{
	Province p("42", 0, 0, 0, "MapName");
	p.locName = "LocalizedName";
	EXPECT_EQ(p.bespokeName(), "LocalizedName (MapName)");
}

TEST(ProvinceTests, BespokeNameUsesMapDataNameWhenNoLoc)
{
	const Province p("42", 0, 0, 0, "MapName");
	EXPECT_EQ(p.bespokeName(), "MapName");
}

TEST(ProvinceTests, BespokeNameUsesUnknownWhenNoNames)
{
	const Province p("42", 0, 0, 0, "");
	EXPECT_EQ(p.bespokeName(), "(Unknown)");
}

TEST(ProvinceTests, ThreadSafeInternalIDAssignment)
{
	constexpr int numThreads = 8;
	constexpr int provincesPerThread = 100;
	std::vector<std::vector<int>> threadIDs(numThreads);

	auto createProvinces = [&](int threadIdx) {
		for (int i = 0; i < provincesPerThread; ++i)
		{
			Province p(std::to_string(i), 0, 0, 0, "");
			threadIDs[threadIdx].push_back(p.internalID);
		}
	};

	std::vector<std::thread> threads;
	for (int t = 0; t < numThreads; ++t)
		threads.emplace_back(createProvinces, t);
	for (auto& th: threads)
		th.join();

	// All internalIDs must be unique across all threads
	std::vector<int> allIDs;
	for (auto& tids: threadIDs)
		allIDs.insert(allIDs.end(), tids.begin(), tids.end());
	std::sort(allIDs.begin(), allIDs.end());
	const bool allUnique = std::adjacent_find(allIDs.begin(), allIDs.end()) == allIDs.end();
	EXPECT_TRUE(allUnique);
}

TEST(ProvinceTests, ProvinceTypeWater)
{
	Province p("1", 0, 0, 0, "");
	p.addProvinceType("sea_zones");
	EXPECT_TRUE(p.isWater());
	EXPECT_FALSE(p.isImpassableOrWasteland());
}

TEST(ProvinceTests, ProvinceTypeWasteland)
{
	Province p("1", 0, 0, 0, "");
	p.addProvinceType("wasteland");
	EXPECT_FALSE(p.isWater());
	EXPECT_TRUE(p.isImpassableOrWasteland());
}
