#include "economy/Costs.h"
#include "economy/ResourceOps.h"

#include <gtest/gtest.h>

using namespace CatanGame;

TEST(CostsTests, RoadCostsOneWoodAndOneBrick)
{
    EXPECT_EQ(Costs::ROAD, (ResourceBundle{1, 1, 0, 0, 0}));
}

TEST(CostsTests, SettlementCostsOneWoodBrickSheepAndWheat)
{
    EXPECT_EQ(Costs::SETTLEMENT, (ResourceBundle{1, 1, 1, 1, 0}));
}

TEST(CostsTests, CityCostsTwoWheatAndThreeOre)
{
    EXPECT_EQ(Costs::CITY, (ResourceBundle{0, 0, 0, 2, 3}));
}

TEST(CostsTests, DevelopmentCardCostsOneSheepWheatAndOre)
{
    EXPECT_EQ(Costs::DEVELOPMENT_CARD, (ResourceBundle{0, 0, 1, 1, 1}));
}

TEST(CostsTests, OfReturnsTheCostOfTheBuildingType)
{
    EXPECT_EQ(Costs::Of(BuildingType::SETTLEMENT), Costs::SETTLEMENT);
    EXPECT_EQ(Costs::Of(BuildingType::CITY), Costs::CITY);
}

TEST(CostsTests, CardCountsMatchTheBuildingCostCard)
{
    EXPECT_EQ(ResourceOps::Total(Costs::ROAD), 2);
    EXPECT_EQ(ResourceOps::Total(Costs::SETTLEMENT), 4);
    EXPECT_EQ(ResourceOps::Total(Costs::CITY), 5);
    EXPECT_EQ(ResourceOps::Total(Costs::DEVELOPMENT_CARD), 3);
}
