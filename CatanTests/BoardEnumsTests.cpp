#include "api/enums/ActionResult.h"
#include "api/enums/PortType.h"
#include "api/enums/TerrainType.h"

#include <gtest/gtest.h>

using namespace CatanGame;

TEST(BoardEnumsTests, TerrainTypeToStringNamesEveryTerrain)
{
    EXPECT_EQ(ToString(TerrainType::FOREST), "FOREST");
    EXPECT_EQ(ToString(TerrainType::HILLS), "HILLS");
    EXPECT_EQ(ToString(TerrainType::PASTURE), "PASTURE");
    EXPECT_EQ(ToString(TerrainType::FIELDS), "FIELDS");
    EXPECT_EQ(ToString(TerrainType::MOUNTAINS), "MOUNTAINS");
    EXPECT_EQ(ToString(TerrainType::DESERT), "DESERT");
}

TEST(BoardEnumsTests, PortTypeToStringNamesEveryPort)
{
    EXPECT_EQ(ToString(PortType::GENERIC), "GENERIC");
    EXPECT_EQ(ToString(PortType::WOOD), "WOOD");
    EXPECT_EQ(ToString(PortType::BRICK), "BRICK");
    EXPECT_EQ(ToString(PortType::SHEEP), "SHEEP");
    EXPECT_EQ(ToString(PortType::WHEAT), "WHEAT");
    EXPECT_EQ(ToString(PortType::ORE), "ORE");
}

TEST(BoardEnumsTests, ActionResultToStringNamesThePlacementResults)
{
    EXPECT_EQ(ToString(ActionResult::POSITION_OCCUPIED), "POSITION_OCCUPIED");
    EXPECT_EQ(ToString(ActionResult::TOO_CLOSE_TO_SETTLEMENT), "TOO_CLOSE_TO_SETTLEMENT");
    EXPECT_EQ(ToString(ActionResult::NOT_CONNECTED), "NOT_CONNECTED");
    EXPECT_EQ(ToString(ActionResult::NO_SETTLEMENT_TO_UPGRADE), "NO_SETTLEMENT_TO_UPGRADE");
    EXPECT_EQ(ToString(ActionResult::NO_PIECES_LEFT), "NO_PIECES_LEFT");
    EXPECT_EQ(ToString(ActionResult::ROBBER_ALREADY_THERE), "ROBBER_ALREADY_THERE");
}

TEST(BoardEnumsTests, ActionResultToStringKeepsTheExistingNames)
{
    EXPECT_EQ(ToString(ActionResult::OK), "OK");
    EXPECT_EQ(ToString(ActionResult::INVALID_POSITION), "INVALID_POSITION");
    EXPECT_EQ(ToString(ActionResult::INVALID_PLAYER), "INVALID_PLAYER");
}
