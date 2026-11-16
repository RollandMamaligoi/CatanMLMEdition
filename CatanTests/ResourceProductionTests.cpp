#include "board/Board.h"
#include "economy/ResourceProduction.h"

#include <algorithm>
#include <gtest/gtest.h>
#include <optional>

using namespace CatanGame;

namespace
{
constexpr PlayerId ANNA{1};
constexpr PlayerId BEN{2};
constexpr std::uint32_t SEED = 1234;

// The first hex of the board that produces something (has a number token).
HexId FirstProducingHex(const IBoard& board)
{
    for (int index = 0; index < IBoard::HEX_COUNT; ++index)
        if (board.GetNumberToken(HexId{index}).has_value())
            return HexId{index};
    return HexId{0};
}

int RollOf(const IBoard& board, HexId hex)
{
    return *board.GetNumberToken(hex);
}

ResourceType ResourceOfHex(const IBoard& board, HexId hex)
{
    return *ResourceProduction::ResourceOf(board.GetTerrain(hex));
}

// A settlement of `player` on the first corner of `hex`, placed as in the setup phase.
VertexId Settle(Board& board, PlayerId player, HexId hex)
{
    const VertexId vertex = board.GetVerticesOfHex(hex)[0];
    EXPECT_EQ(board.PlaceSettlement(player, vertex, false), ActionResult::OK);
    return vertex;
}

int TotalOwed(const std::vector<ResourceClaim>& claims, PlayerId player)
{
    int total = 0;
    for (const ResourceClaim& claim : claims)
        if (claim.player == player)
            total += claim.amount;
    return total;
}
} // namespace

#pragma region Terrain to resource

TEST(ResourceProductionTests, EveryTerrainProducesItsResource)
{
    EXPECT_EQ(ResourceProduction::ResourceOf(TerrainType::FOREST), ResourceType::WOOD);
    EXPECT_EQ(ResourceProduction::ResourceOf(TerrainType::HILLS), ResourceType::BRICK);
    EXPECT_EQ(ResourceProduction::ResourceOf(TerrainType::PASTURE), ResourceType::SHEEP);
    EXPECT_EQ(ResourceProduction::ResourceOf(TerrainType::FIELDS), ResourceType::WHEAT);
    EXPECT_EQ(ResourceProduction::ResourceOf(TerrainType::MOUNTAINS), ResourceType::ORE);
}

TEST(ResourceProductionTests, TheDesertProducesNothing)
{
    EXPECT_EQ(ResourceProduction::ResourceOf(TerrainType::DESERT), std::nullopt);
}

#pragma endregion

#pragma region Claims for a roll

TEST(ResourceProductionTests, AnEmptyBoardOwesNothing)
{
    const Board board(SEED);
    for (int roll = 2; roll <= 12; ++roll)
        EXPECT_TRUE(ResourceProduction::ClaimsForRoll(board, roll).empty()) << roll;
}

TEST(ResourceProductionTests, ASettlementIsOwedOneCardOfTheHexResource)
{
    Board board(SEED);
    const HexId hex = FirstProducingHex(board);
    Settle(board, ANNA, hex);

    const auto claims = ResourceProduction::ClaimsForRoll(board, RollOf(board, hex));

    const auto ownClaim = std::ranges::find(claims, ResourceOfHex(board, hex), &ResourceClaim::type);
    ASSERT_NE(ownClaim, claims.end());
    EXPECT_EQ(ownClaim->player, ANNA);
    EXPECT_GE(ownClaim->amount, ResourceProduction::SETTLEMENT_YIELD);
}

TEST(ResourceProductionTests, ACityIsOwedTwoCardsPerHex)
{
    Board board(SEED);
    const HexId hex = FirstProducingHex(board);
    const VertexId vertex = Settle(board, ANNA, hex);
    const int roll = RollOf(board, hex);
    const int asSettlement = TotalOwed(ResourceProduction::ClaimsForRoll(board, roll), ANNA);

    ASSERT_EQ(board.UpgradeToCity(ANNA, vertex), ActionResult::OK);

    EXPECT_EQ(TotalOwed(ResourceProduction::ClaimsForRoll(board, roll), ANNA), 2 * asSettlement);
}

TEST(ResourceProductionTests, OnlyTheRolledNumberProduces)
{
    Board board(SEED);
    const HexId hex = FirstProducingHex(board);
    Settle(board, ANNA, hex);
    const std::vector<HexId> touched = board.GetHexesOfVertex(board.GetVerticesOfHex(hex)[0]);

    for (int roll = 2; roll <= 12; ++roll)
    {
        const bool someTouchedHexHasThisToken =
            std::ranges::any_of(touched, [&](HexId touchedHex) { return board.GetNumberToken(touchedHex) == roll; });
        EXPECT_EQ(!ResourceProduction::ClaimsForRoll(board, roll).empty(), someTouchedHexHasThisToken) << roll;
    }
}

TEST(ResourceProductionTests, ASevenProducesNothing)
{
    Board board(SEED);
    Settle(board, ANNA, FirstProducingHex(board));

    EXPECT_TRUE(ResourceProduction::ClaimsForRoll(board, 7).empty());
}

TEST(ResourceProductionTests, TwoPlayersOnTheSameHexAreBothOwed)
{
    Board board(SEED);
    const HexId hex = FirstProducingHex(board);
    const std::array<VertexId, IBoard::SIDES_PER_HEX> corners = board.GetVerticesOfHex(hex);
    ASSERT_EQ(board.PlaceSettlement(ANNA, corners[0], false), ActionResult::OK);
    ASSERT_EQ(board.PlaceSettlement(BEN, corners[2], false), ActionResult::OK);

    const auto claims = ResourceProduction::ClaimsForRoll(board, RollOf(board, hex));

    EXPECT_GE(TotalOwed(claims, ANNA), 1);
    EXPECT_GE(TotalOwed(claims, BEN), 1);
}

TEST(ResourceProductionTests, TheHexUnderTheRobberProducesNothing)
{
    Board board(SEED);
    const HexId hex = FirstProducingHex(board);
    Settle(board, ANNA, hex);
    const int roll = RollOf(board, hex);
    ASSERT_EQ(board.MoveRobber(hex), ActionResult::OK);

    const auto claims = ResourceProduction::ClaimsForRoll(board, roll);

    // Other hexes of the same corner may share the number, but this one must not be among the claims
    // unless a different hex under the settlement also carries the token.
    const std::vector<HexId> touched = board.GetHexesOfVertex(board.GetVerticesOfHex(hex)[0]);
    const auto otherProducers = std::ranges::count_if(
        touched, [&](HexId touchedHex) { return touchedHex != hex && board.GetNumberToken(touchedHex) == roll; });
    EXPECT_EQ(static_cast<long long>(claims.size()), otherProducers);
}

#pragma endregion
