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
    EXPECT_EQ(ToString(ActionResult::WRONG_PHASE), "WRONG_PHASE");
    EXPECT_EQ(ToString(ActionResult::NOT_YOUR_TURN), "NOT_YOUR_TURN");
    EXPECT_EQ(ToString(ActionResult::NOT_ENOUGH_RESOURCES), "NOT_ENOUGH_RESOURCES");
    EXPECT_EQ(ToString(ActionResult::INVALID_POSITION), "INVALID_POSITION");
    EXPECT_EQ(ToString(ActionResult::NOT_IMPLEMENTED), "NOT_IMPLEMENTED");
    EXPECT_EQ(ToString(ActionResult::TRADE_NOT_FOUND), "TRADE_NOT_FOUND");
    EXPECT_EQ(ToString(ActionResult::TRADE_NOT_FOR_YOU), "TRADE_NOT_FOR_YOU");
    EXPECT_EQ(ToString(ActionResult::TRADE_ALREADY_PENDING), "TRADE_ALREADY_PENDING");
    EXPECT_EQ(ToString(ActionResult::INVALID_PLAYER), "INVALID_PLAYER");
}

TEST(BoardEnumsTests, ToStringOfAValueOutsideTheEnumIsUnknown)
{
    EXPECT_EQ(ToString(static_cast<ActionResult>(999)), "UNKNOWN");
    EXPECT_EQ(ToString(static_cast<TerrainType>(999)), "UNKNOWN");
    EXPECT_EQ(ToString(static_cast<PortType>(999)), "UNKNOWN");
}
