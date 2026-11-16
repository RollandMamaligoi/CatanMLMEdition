#include "board/Board.h"
#include "board/LongestRoad.h"

#include <algorithm>
#include <gtest/gtest.h>

using namespace CatanGame;

namespace
{
constexpr std::uint32_t SEED = 42;
constexpr PlayerId FIRST{1};
constexpr PlayerId SECOND{2};
constexpr HexId CENTER_HEX{9};
constexpr HexId TOP_LEFT_HEX{0};

int Length(const Board& board, PlayerId player)
{
    return LongestRoad::LengthOf(board, player);
}

// A settlement on corner 0 of the hex, and roads on the sides first..last (side i joins corners i and i + 1),
// so they form a chain that starts at the settlement.
void BuildChainAroundHex(Board& board, PlayerId player, HexId hex, int firstSide, int lastSide)
{
    board.PlaceSettlement(player, board.GetVerticesOfHex(hex)[0], false);
    for (int side = firstSide; side <= lastSide; ++side)
        ASSERT_EQ(board.PlaceRoad(player, board.GetEdgesOfHex(hex)[static_cast<std::size_t>(side)]), ActionResult::OK)
            << "side " << side;
}

// A road that continues from `vertex`, away from the edge `cameBy`.
EdgeId BuildRoadBeyond(Board& board, PlayerId player, VertexId vertex, EdgeId cameBy)
{
    for (const EdgeId edge : board.GetEdgesOfVertex(vertex))
        if (edge != cameBy && board.PlaceRoad(player, edge) == ActionResult::OK)
            return edge;
    return EdgeId{-1};
}

VertexId FarEnd(const Board& board, EdgeId edge, VertexId from)
{
    const auto ends = board.GetEndpoints(edge);
    return ends[0] == from ? ends[1] : ends[0];
}
} // namespace

#pragma region Simple shapes

TEST(LongestRoadTests, PlayerWithoutRoadsHasLengthZero)
{
    const Board board(SEED);
    EXPECT_EQ(Length(board, FIRST), 0);
}

TEST(LongestRoadTests, BuildingsAloneDoNotCount)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, VertexId{4}, false);
    EXPECT_EQ(Length(board, FIRST), 0);
}

TEST(LongestRoadTests, SingleRoadHasLengthOne)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 0);
    EXPECT_EQ(Length(board, FIRST), 1);
}

TEST(LongestRoadTests, LinearRoadCountsEveryPiece)
{
    for (int pieces = 1; pieces <= 5; ++pieces)
    {
        Board board(SEED);
        BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, pieces - 1);
        EXPECT_EQ(Length(board, FIRST), pieces) << pieces << " pieces";
    }
}

TEST(LongestRoadTests, PiecesAreCountedFromEitherEnd)
{
    Board board(SEED);
    // The settlement is at the far end, so the roads are placed from corner 3 back towards corner 0.
    board.PlaceSettlement(FIRST, board.GetVerticesOfHex(CENTER_HEX)[3], false);
    for (const int side : {2, 1, 0})
        ASSERT_EQ(board.PlaceRoad(FIRST, board.GetEdgesOfHex(CENTER_HEX)[static_cast<std::size_t>(side)]),
                  ActionResult::OK);
    EXPECT_EQ(Length(board, FIRST), 3);
}

#pragma endregion

#pragma region Cycles and branches

TEST(LongestRoadTests, ClosedLoopOfSixCountsSix)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 5);
    EXPECT_EQ(Length(board, FIRST), 6);
}

TEST(LongestRoadTests, ChainJustBelowTheLoopCountsFive)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 4);
    EXPECT_EQ(Length(board, FIRST), 5);
}

TEST(LongestRoadTests, LoopWithATailCountsTheTailPlusTheWholeLoop)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 5);
    // A road that leaves the loop at corner 3 and is not one of the hex sides.
    const VertexId corner3 = board.GetVerticesOfHex(CENTER_HEX)[3];
    const auto hexEdges = board.GetEdgesOfHex(CENTER_HEX);
    const std::vector<EdgeId> atCorner = board.GetEdgesOfVertex(corner3);
    const auto tail = std::find_if(atCorner.begin(), atCorner.end(), [&](EdgeId edge) {
        return std::find(hexEdges.begin(), hexEdges.end(), edge) == hexEdges.end();
    });
    ASSERT_NE(tail, atCorner.end());
    ASSERT_EQ(board.PlaceRoad(FIRST, *tail), ActionResult::OK);
    EXPECT_EQ(Length(board, FIRST), 7);
}

TEST(LongestRoadTests, BranchingNetworkCountsTheTwoLongestArms)
{
    Board board(SEED);
    // Corner 0 of the center hex touches three hexes, so three roads leave it.
    const VertexId junction = board.GetVerticesOfHex(CENTER_HEX)[0];
    board.PlaceSettlement(FIRST, junction, false);
    const std::vector<EdgeId> arms = board.GetEdgesOfVertex(junction);
    ASSERT_EQ(arms.size(), 3u);
    for (const EdgeId arm : arms)
        ASSERT_EQ(board.PlaceRoad(FIRST, arm), ActionResult::OK);
    // Arms of 1, 1 and 1 roads: two of them make a road of 2.
    EXPECT_EQ(Length(board, FIRST), 2);

    ASSERT_NE(BuildRoadBeyond(board, FIRST, FarEnd(board, arms[0], junction), arms[0]).id, -1);
    // Arms of 2, 1 and 1: the longest road runs along the long arm and one short one.
    EXPECT_EQ(Length(board, FIRST), 3);

    ASSERT_NE(BuildRoadBeyond(board, FIRST, FarEnd(board, arms[1], junction), arms[1]).id, -1);
    // Arms of 2, 2 and 1: the third arm cannot be used as well.
    EXPECT_EQ(Length(board, FIRST), 4);
}

TEST(LongestRoadTests, SeparateNetworksAreNotAddedUp)
{
    Board board(SEED);
    const auto corners = board.GetVerticesOfHex(CENTER_HEX);
    const auto sides = board.GetEdgesOfHex(CENTER_HEX);
    board.PlaceSettlement(FIRST, corners[0], false);
    board.PlaceSettlement(FIRST, corners[3], false);
    for (const int side : {0, 1, 3, 4})
        ASSERT_EQ(board.PlaceRoad(FIRST, sides[static_cast<std::size_t>(side)]), ActionResult::OK);
    // Sides 0-1 and 3-4 are two networks of two roads, with side 2 missing between them.
    EXPECT_EQ(Length(board, FIRST), 2);
}

#pragma endregion

#pragma region Interruption by an opponent

TEST(LongestRoadTests, OpponentSettlementInTheMiddleCutsTheRoad)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 3);
    ASSERT_EQ(Length(board, FIRST), 4);

    const VertexId middle = board.GetVerticesOfHex(CENTER_HEX)[2];
    ASSERT_EQ(board.PlaceSettlement(SECOND, middle, false), ActionResult::OK);
    // The chain of 4 now stops at the middle vertex: two halves of 2 roads.
    EXPECT_EQ(Length(board, FIRST), 2);
}

TEST(LongestRoadTests, OpponentSettlementOnALoopLeavesOneChainWithBothEndsAtTheSettlement)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 5);
    ASSERT_EQ(Length(board, FIRST), 6);

    ASSERT_EQ(board.PlaceSettlement(SECOND, board.GetVerticesOfHex(CENTER_HEX)[3], false), ActionResult::OK);
    // The road may begin and end at the opponent's settlement, so all six roads still make one chain.
    EXPECT_EQ(Length(board, FIRST), 6);
}

TEST(LongestRoadTests, OpponentSettlementOnALoopWithATailCutsTheTail)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 5);
    const VertexId corner3 = board.GetVerticesOfHex(CENTER_HEX)[3];
    const auto hexEdges = board.GetEdgesOfHex(CENTER_HEX);
    const std::vector<EdgeId> atCorner = board.GetEdgesOfVertex(corner3);
    const auto tail = std::find_if(atCorner.begin(), atCorner.end(), [&](EdgeId edge) {
        return std::find(hexEdges.begin(), hexEdges.end(), edge) == hexEdges.end();
    });
    ASSERT_NE(tail, atCorner.end());
    ASSERT_EQ(board.PlaceRoad(FIRST, *tail), ActionResult::OK);
    ASSERT_EQ(Length(board, FIRST), 7);

    // Corner 3 is where the tail joins the loop. With the opponent there the tail cannot lead into the loop.
    ASSERT_EQ(board.PlaceSettlement(SECOND, corner3, false), ActionResult::OK);
    EXPECT_EQ(Length(board, FIRST), 6);
}

TEST(LongestRoadTests, OpponentSettlementAtTheEndOfTheRoadDoesNotShortenIt)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 3);
    ASSERT_EQ(board.PlaceSettlement(SECOND, board.GetVerticesOfHex(CENTER_HEX)[4], false), ActionResult::OK);
    EXPECT_EQ(Length(board, FIRST), 4);
}

TEST(LongestRoadTests, OwnCityOnTheRoadDoesNotCutIt)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 3);
    const VertexId middle = board.GetVerticesOfHex(CENTER_HEX)[2];
    ASSERT_EQ(board.PlaceSettlement(FIRST, middle, false), ActionResult::OK);
    ASSERT_EQ(board.UpgradeToCity(FIRST, middle), ActionResult::OK);
    EXPECT_EQ(Length(board, FIRST), 4);
}

#pragma endregion

#pragma region Several players

TEST(LongestRoadTests, EachPlayerGetsTheLengthOfTheirOwnRoads)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 3);
    BuildChainAroundHex(board, SECOND, TOP_LEFT_HEX, 0, 1);
    EXPECT_EQ(Length(board, FIRST), 4);
    EXPECT_EQ(Length(board, SECOND), 2);
}

TEST(LongestRoadTests, EqualRoadsOfTwoPlayersGiveEqualLengths)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 2);
    BuildChainAroundHex(board, SECOND, TOP_LEFT_HEX, 0, 2);
    EXPECT_EQ(Length(board, FIRST), 3);
    EXPECT_EQ(Length(board, SECOND), 3);
    EXPECT_EQ(Length(board, FIRST), Length(board, SECOND));
}

TEST(LongestRoadTests, ThePlayerWhoHasNoRoadsStaysAtZeroWhileTheOtherBuilds)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 3);
    EXPECT_EQ(Length(board, SECOND), 0);
}

#pragma endregion

#pragma region Through the board

TEST(LongestRoadTests, BoardReportsTheSameLengthThroughIBoard)
{
    Board board(SEED);
    BuildChainAroundHex(board, FIRST, CENTER_HEX, 0, 4);
    const IBoard& view = board;
    EXPECT_EQ(view.GetLongestRoadLength(FIRST), 5);
    EXPECT_EQ(view.GetLongestRoadLength(SECOND), 0);
}

TEST(LongestRoadTests, LengthGrowsWithEachNewRoad)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, board.GetVerticesOfHex(CENTER_HEX)[0], false);
    for (int side = 0; side < 5; ++side)
    {
        board.PlaceRoad(FIRST, board.GetEdgesOfHex(CENTER_HEX)[static_cast<std::size_t>(side)]);
        EXPECT_EQ(board.GetLongestRoadLength(FIRST), side + 1);
    }
}

#pragma endregion
