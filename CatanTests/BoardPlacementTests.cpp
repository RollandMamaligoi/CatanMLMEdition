#include "board/Board.h"

#include <algorithm>
#include <gtest/gtest.h>
#include <set>

using namespace CatanGame;

namespace
{
constexpr std::uint32_t SEED = 42;
constexpr PlayerId FIRST{1};
constexpr PlayerId SECOND{2};
constexpr bool NO_ROAD_NEEDED = false;
constexpr bool ROAD_NEEDED = true;

VertexId Vertex(int id)
{
    return VertexId{id};
}

HexId Hex(int id)
{
    return HexId{id};
}

// The edge that joins the two vertices.
EdgeId EdgeBetween(const IBoard& board, VertexId first, VertexId second)
{
    for (const EdgeId edge : board.GetEdgesOfVertex(first))
    {
        const auto ends = board.GetEndpoints(edge);
        if (ends[0] == second || ends[1] == second)
            return edge;
    }
    return EdgeId{-1};
}

bool Contains(const std::vector<VertexId>& vertices, VertexId vertex)
{
    return std::find(vertices.begin(), vertices.end(), vertex) != vertices.end();
}

bool AreNeighbors(const IBoard& board, VertexId first, VertexId second)
{
    return Contains(board.GetNeighborVertices(first), second);
}
} // namespace

#pragma region Settlements

TEST(BoardPlacementTests, SettlementGoesOnAnEmptyVertexWithoutARoadInSetup)
{
    Board board(SEED);
    EXPECT_EQ(board.CanPlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED), ActionResult::OK);
    EXPECT_EQ(board.PlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED), ActionResult::OK);
    EXPECT_EQ(board.GetBuildingOwner(Vertex(4)), FIRST);
    EXPECT_EQ(board.GetBuildingType(Vertex(4)), BuildingType::SETTLEMENT);
}

TEST(BoardPlacementTests, EmptyBoardHasNoBuildingsAndNoRoads)
{
    const Board board(SEED);
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
    {
        EXPECT_EQ(board.GetBuildingOwner(Vertex(vertex)), std::nullopt);
        EXPECT_EQ(board.GetBuildingType(Vertex(vertex)), std::nullopt);
    }
    for (int edge = 0; edge < IBoard::EDGE_COUNT; ++edge)
        EXPECT_EQ(board.GetRoadOwner(EdgeId{edge}), std::nullopt);
}

TEST(BoardPlacementTests, SettlementOutsideTheBoardIsAnInvalidPosition)
{
    const Board board(SEED);
    for (const bool requireRoad : {NO_ROAD_NEEDED, ROAD_NEEDED})
    {
        EXPECT_EQ(board.CanPlaceSettlement(FIRST, Vertex(-1), requireRoad), ActionResult::INVALID_POSITION);
        EXPECT_EQ(board.CanPlaceSettlement(FIRST, Vertex(54), requireRoad), ActionResult::INVALID_POSITION);
    }
}

TEST(BoardPlacementTests, SettlementOnATakenVertexIsRefusedWhoeverHoldsIt)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED);
    EXPECT_EQ(board.CanPlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED), ActionResult::POSITION_OCCUPIED);
    EXPECT_EQ(board.CanPlaceSettlement(SECOND, Vertex(4), NO_ROAD_NEEDED), ActionResult::POSITION_OCCUPIED);
}

TEST(BoardPlacementTests, SettlementNextToAnotherIsTooClose)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED);
    ASSERT_EQ(board.GetNeighborVertices(Vertex(4)).size(), 3u);
    for (const VertexId neighbor : board.GetNeighborVertices(Vertex(4)))
    {
        EXPECT_EQ(board.CanPlaceSettlement(FIRST, neighbor, NO_ROAD_NEEDED), ActionResult::TOO_CLOSE_TO_SETTLEMENT)
            << "vertex " << neighbor.id;
        EXPECT_EQ(board.CanPlaceSettlement(SECOND, neighbor, NO_ROAD_NEEDED), ActionResult::TOO_CLOSE_TO_SETTLEMENT)
            << "vertex " << neighbor.id;
    }
}

TEST(BoardPlacementTests, SettlementTwoEdgesAwayIsAllowed)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED);
    int checked = 0;
    for (const VertexId neighbor : board.GetNeighborVertices(Vertex(4)))
        for (const VertexId twoAway : board.GetNeighborVertices(neighbor))
            if (twoAway != Vertex(4) && !AreNeighbors(board, Vertex(4), twoAway))
            {
                EXPECT_EQ(board.CanPlaceSettlement(SECOND, twoAway, NO_ROAD_NEEDED), ActionResult::OK)
                    << "vertex " << twoAway.id;
                ++checked;
            }
    EXPECT_GT(checked, 0);
}

TEST(BoardPlacementTests, TakenVertexIsReportedBeforeTheDistanceRule)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED);
    // Vertex 4 itself is also "next to" nothing built, but it is taken: occupied wins.
    EXPECT_EQ(board.CanPlaceSettlement(SECOND, Vertex(4), ROAD_NEEDED), ActionResult::POSITION_OCCUPIED);
}

TEST(BoardPlacementTests, SettlementAfterSetupNeedsOneOfTheOwnRoads)
{
    Board board(SEED);
    EXPECT_EQ(board.CanPlaceSettlement(FIRST, Vertex(4), ROAD_NEEDED), ActionResult::NOT_CONNECTED);

    // Settlement at 0 with roads 0-4 and 4-8: vertex 8 is two edges from the settlement, so it is legal.
    ASSERT_EQ(board.PlaceSettlement(FIRST, Vertex(0), NO_ROAD_NEEDED), ActionResult::OK);
    ASSERT_EQ(board.PlaceRoad(FIRST, EdgeBetween(board, Vertex(0), Vertex(4))), ActionResult::OK);
    ASSERT_EQ(board.PlaceRoad(FIRST, EdgeBetween(board, Vertex(4), Vertex(8))), ActionResult::OK);
    EXPECT_EQ(board.CanPlaceSettlement(FIRST, Vertex(8), ROAD_NEEDED), ActionResult::OK);
    EXPECT_EQ(board.CanPlaceSettlement(SECOND, Vertex(8), ROAD_NEEDED), ActionResult::NOT_CONNECTED);
}

TEST(BoardPlacementTests, RoadOfAnotherPlayerDoesNotConnectASettlement)
{
    Board board(SEED);
    board.PlaceSettlement(SECOND, Vertex(0), NO_ROAD_NEEDED);
    board.PlaceRoad(SECOND, EdgeBetween(board, Vertex(0), Vertex(4)));
    board.PlaceRoad(SECOND, EdgeBetween(board, Vertex(4), Vertex(8)));
    EXPECT_EQ(board.CanPlaceSettlement(FIRST, Vertex(8), ROAD_NEEDED), ActionResult::NOT_CONNECTED);
}

TEST(BoardPlacementTests, FailedPlacementChangesNothing)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED);
    EXPECT_EQ(board.PlaceSettlement(SECOND, Vertex(0), NO_ROAD_NEEDED), ActionResult::TOO_CLOSE_TO_SETTLEMENT);
    EXPECT_EQ(board.PlaceSettlement(SECOND, Vertex(99), NO_ROAD_NEEDED), ActionResult::INVALID_POSITION);
    EXPECT_EQ(board.GetBuildingOwner(Vertex(0)), std::nullopt);
    EXPECT_EQ(board.GetBuildingOwner(Vertex(4)), FIRST);
}

#pragma endregion

#pragma region Roads

TEST(BoardPlacementTests, RoadOutsideTheBoardIsAnInvalidPosition)
{
    const Board board(SEED);
    EXPECT_EQ(board.CanPlaceRoad(FIRST, EdgeId{-1}), ActionResult::INVALID_POSITION);
    EXPECT_EQ(board.CanPlaceRoad(FIRST, EdgeId{72}), ActionResult::INVALID_POSITION);
}

TEST(BoardPlacementTests, RoadWithNothingOfTheOwnerNearbyIsNotConnected)
{
    Board board(SEED);
    EXPECT_EQ(board.CanPlaceRoad(FIRST, EdgeId{1}), ActionResult::NOT_CONNECTED);
    board.PlaceSettlement(SECOND, Vertex(0), NO_ROAD_NEEDED);
    EXPECT_EQ(board.CanPlaceRoad(FIRST, EdgeId{1}), ActionResult::NOT_CONNECTED);
}

TEST(BoardPlacementTests, RoadNextToTheOwnSettlementIsAllowed)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(0), NO_ROAD_NEEDED);
    EXPECT_EQ(board.PlaceRoad(FIRST, EdgeBetween(board, Vertex(0), Vertex(4))), ActionResult::OK);
    EXPECT_EQ(board.GetRoadOwner(EdgeBetween(board, Vertex(0), Vertex(4))), FIRST);
}

TEST(BoardPlacementTests, RoadCanExtendTheOwnRoad)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(0), NO_ROAD_NEEDED);
    board.PlaceRoad(FIRST, EdgeBetween(board, Vertex(0), Vertex(4)));
    EXPECT_EQ(board.CanPlaceRoad(FIRST, EdgeBetween(board, Vertex(4), Vertex(8))), ActionResult::OK);
    EXPECT_EQ(board.CanPlaceRoad(FIRST, EdgeBetween(board, Vertex(4), Vertex(1))), ActionResult::OK);
}

TEST(BoardPlacementTests, RoadAwayFromTheOwnRoadAndBuildingsIsNotConnected)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(0), NO_ROAD_NEEDED);
    board.PlaceRoad(FIRST, EdgeBetween(board, Vertex(0), Vertex(4)));
    // Edge 8-12 leaves vertex 8, which the first player has not reached yet.
    const EdgeId far = EdgeBetween(board, Vertex(8), Vertex(12));
    EXPECT_EQ(board.CanPlaceRoad(FIRST, far), ActionResult::NOT_CONNECTED);
}

TEST(BoardPlacementTests, RoadOnATakenEdgeIsOccupiedWhoeverOwnsIt)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(0), NO_ROAD_NEEDED);
    const EdgeId edge = EdgeBetween(board, Vertex(0), Vertex(4));
    board.PlaceRoad(FIRST, edge);
    EXPECT_EQ(board.CanPlaceRoad(FIRST, edge), ActionResult::POSITION_OCCUPIED);
    EXPECT_EQ(board.CanPlaceRoad(SECOND, edge), ActionResult::POSITION_OCCUPIED);
}

TEST(BoardPlacementTests, OpponentBuildingCutsTheRoadAtThatVertex)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(0), NO_ROAD_NEEDED);
    board.PlaceRoad(FIRST, EdgeBetween(board, Vertex(0), Vertex(4)));
    board.PlaceRoad(FIRST, EdgeBetween(board, Vertex(4), Vertex(8)));
    // The second player takes the end of the road. It is two edges from the only building, so it is legal.
    ASSERT_EQ(board.PlaceSettlement(SECOND, Vertex(8), NO_ROAD_NEEDED), ActionResult::OK);

    int beyondTheCut = 0;
    for (const EdgeId edge : board.GetEdgesOfVertex(Vertex(8)))
        if (edge != EdgeBetween(board, Vertex(4), Vertex(8)))
        {
            EXPECT_EQ(board.CanPlaceRoad(FIRST, edge), ActionResult::NOT_CONNECTED) << "edge " << edge.id;
            ++beyondTheCut;
        }
    EXPECT_GT(beyondTheCut, 0);
    // The road can still grow from the vertex before the cut.
    EXPECT_EQ(board.CanPlaceRoad(FIRST, EdgeBetween(board, Vertex(4), Vertex(1))), ActionResult::OK);
}

TEST(BoardPlacementTests, OwnBuildingConnectsARoadEvenWithoutOtherRoads)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED);
    for (const EdgeId edge : board.GetEdgesOfVertex(Vertex(4)))
        EXPECT_EQ(board.CanPlaceRoad(FIRST, edge), ActionResult::OK) << "edge " << edge.id;
}

TEST(BoardPlacementTests, FailedRoadChangesNothing)
{
    Board board(SEED);
    EXPECT_EQ(board.PlaceRoad(FIRST, EdgeId{1}), ActionResult::NOT_CONNECTED);
    EXPECT_EQ(board.PlaceRoad(FIRST, EdgeId{500}), ActionResult::INVALID_POSITION);
    EXPECT_EQ(board.GetRoadOwner(EdgeId{1}), std::nullopt);
}

#pragma endregion

#pragma region Cities

TEST(BoardPlacementTests, OwnSettlementCanBecomeACity)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED);
    EXPECT_EQ(board.CanUpgradeToCity(FIRST, Vertex(4)), ActionResult::OK);
    EXPECT_EQ(board.UpgradeToCity(FIRST, Vertex(4)), ActionResult::OK);
    EXPECT_EQ(board.GetBuildingType(Vertex(4)), BuildingType::CITY);
    EXPECT_EQ(board.GetBuildingOwner(Vertex(4)), FIRST);
}

TEST(BoardPlacementTests, EmptyVertexCannotBecomeACity)
{
    const Board board(SEED);
    EXPECT_EQ(board.CanUpgradeToCity(FIRST, Vertex(4)), ActionResult::NO_SETTLEMENT_TO_UPGRADE);
}

TEST(BoardPlacementTests, SettlementOfAnotherPlayerCannotBecomeACity)
{
    Board board(SEED);
    board.PlaceSettlement(SECOND, Vertex(4), NO_ROAD_NEEDED);
    EXPECT_EQ(board.UpgradeToCity(FIRST, Vertex(4)), ActionResult::NO_SETTLEMENT_TO_UPGRADE);
    EXPECT_EQ(board.GetBuildingType(Vertex(4)), BuildingType::SETTLEMENT);
}

TEST(BoardPlacementTests, CityCannotBeUpgradedAgain)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED);
    board.UpgradeToCity(FIRST, Vertex(4));
    EXPECT_EQ(board.CanUpgradeToCity(FIRST, Vertex(4)), ActionResult::NO_SETTLEMENT_TO_UPGRADE);
}

TEST(BoardPlacementTests, CityOutsideTheBoardIsAnInvalidPosition)
{
    const Board board(SEED);
    EXPECT_EQ(board.CanUpgradeToCity(FIRST, Vertex(-1)), ActionResult::INVALID_POSITION);
    EXPECT_EQ(board.CanUpgradeToCity(FIRST, Vertex(54)), ActionResult::INVALID_POSITION);
}

TEST(BoardPlacementTests, CityStillBlocksNeighboringSettlements)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED);
    board.UpgradeToCity(FIRST, Vertex(4));
    EXPECT_EQ(board.CanPlaceSettlement(SECOND, Vertex(0), NO_ROAD_NEEDED), ActionResult::TOO_CLOSE_TO_SETTLEMENT);
}

#pragma endregion

#pragma region Robber

TEST(BoardPlacementTests, RobberMovesToAnotherHex)
{
    Board board(SEED);
    const HexId desert = board.GetRobberHex();
    const HexId target = desert == Hex(9) ? Hex(8) : Hex(9);
    EXPECT_EQ(board.MoveRobber(target), ActionResult::OK);
    EXPECT_EQ(board.GetRobberHex(), target);
}

TEST(BoardPlacementTests, RobberCannotStayOnTheSameHex)
{
    Board board(SEED);
    const HexId desert = board.GetRobberHex();
    EXPECT_EQ(board.MoveRobber(desert), ActionResult::ROBBER_ALREADY_THERE);
    EXPECT_EQ(board.GetRobberHex(), desert);
}

TEST(BoardPlacementTests, RobberCannotLeaveTheBoard)
{
    Board board(SEED);
    const HexId desert = board.GetRobberHex();
    EXPECT_EQ(board.MoveRobber(Hex(-1)), ActionResult::INVALID_POSITION);
    EXPECT_EQ(board.MoveRobber(Hex(19)), ActionResult::INVALID_POSITION);
    EXPECT_EQ(board.GetRobberHex(), desert);
}

TEST(BoardPlacementTests, RobberCanMoveBackToTheHexItLeft)
{
    Board board(SEED);
    const HexId desert = board.GetRobberHex();
    const HexId other = desert == Hex(0) ? Hex(1) : Hex(0);
    board.MoveRobber(other);
    EXPECT_EQ(board.MoveRobber(desert), ActionResult::OK);
}

#pragma endregion

#pragma region Queries

TEST(BoardPlacementTests, PlayersAdjacentToAHexAreListedOnceInIdOrder)
{
    Board board(SEED);
    // Corners 0, 2 and 4 of hex 9 are two edges apart from each other.
    const auto corners = board.GetVerticesOfHex(Hex(9));
    board.PlaceSettlement(SECOND, corners[0], NO_ROAD_NEEDED);
    board.PlaceSettlement(FIRST, corners[2], NO_ROAD_NEEDED);
    board.PlaceSettlement(SECOND, corners[4], NO_ROAD_NEEDED);
    EXPECT_EQ(board.GetPlayersAdjacentToHex(Hex(9)), (std::vector<PlayerId>{FIRST, SECOND}));
}

TEST(BoardPlacementTests, HexWithoutBuildingsHasNoAdjacentPlayers)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, board.GetVerticesOfHex(Hex(0))[0], NO_ROAD_NEEDED);
    EXPECT_TRUE(board.GetPlayersAdjacentToHex(Hex(18)).empty());
    EXPECT_EQ(board.GetPlayersAdjacentToHex(Hex(0)), (std::vector<PlayerId>{FIRST}));
}

TEST(BoardPlacementTests, PlayerWithoutBuildingsHasNoPorts)
{
    const Board board(SEED);
    EXPECT_TRUE(board.GetPortsOfPlayer(FIRST).empty());
}

TEST(BoardPlacementTests, PlayerGetsThePortOfTheVertexItBuildsOn)
{
    Board board(SEED);
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
        if (const auto port = board.GetPortAtVertex(Vertex(vertex)))
        {
            Board fresh(SEED);
            fresh.PlaceSettlement(FIRST, Vertex(vertex), NO_ROAD_NEEDED);
            EXPECT_EQ(fresh.GetPortsOfPlayer(FIRST), (std::vector<PortType>{*port})) << "vertex " << vertex;
            EXPECT_TRUE(fresh.GetPortsOfPlayer(SECOND).empty());
        }
}

TEST(BoardPlacementTests, SettlementOffTheHarborsGivesNoPort)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, board.GetVerticesOfHex(Hex(9))[0], NO_ROAD_NEEDED);
    EXPECT_TRUE(board.GetPortsOfPlayer(FIRST).empty());
}

TEST(BoardPlacementTests, TwoHarborsOfTheSameTypeCountOnce)
{
    Board board(SEED);
    std::vector<VertexId> generic;
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
        if (board.GetPortAtVertex(Vertex(vertex)) == PortType::GENERIC)
            generic.push_back(Vertex(vertex));
    ASSERT_EQ(generic.size(), 8u);

    const VertexId first = generic[0];
    const auto other = std::find_if(generic.begin(), generic.end(), [&](VertexId vertex) {
        return vertex != first && !AreNeighbors(board, first, vertex);
    });
    ASSERT_NE(other, generic.end());
    board.PlaceSettlement(FIRST, first, NO_ROAD_NEEDED);
    board.PlaceSettlement(FIRST, *other, NO_ROAD_NEEDED);
    EXPECT_EQ(board.GetPortsOfPlayer(FIRST), (std::vector<PortType>{PortType::GENERIC}));
}

TEST(BoardPlacementTests, PortsOfDifferentTypesAreAllListed)
{
    Board board(SEED);
    std::vector<VertexId> portVertices;
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
        if (board.GetPortAtVertex(Vertex(vertex)))
            portVertices.push_back(Vertex(vertex));

    std::set<PortType> expected;
    for (const VertexId vertex : portVertices)
        if (board.PlaceSettlement(FIRST, vertex, NO_ROAD_NEEDED) == ActionResult::OK)
            expected.insert(*board.GetPortAtVertex(vertex));
    EXPECT_GT(expected.size(), 1u);
    const std::vector<PortType> ports = board.GetPortsOfPlayer(FIRST);
    EXPECT_EQ(std::set<PortType>(ports.begin(), ports.end()), expected);
    EXPECT_EQ(ports.size(), expected.size());
    EXPECT_TRUE(std::is_sorted(ports.begin(), ports.end()));
}

TEST(BoardPlacementTests, EverySetupVertexIsLegalOnAnEmptyBoard)
{
    const Board board(SEED);
    const std::vector<VertexId> legal = board.GetLegalSettlementVertices(FIRST, NO_ROAD_NEEDED);
    ASSERT_EQ(legal.size(), 54u);
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
        EXPECT_EQ(legal[static_cast<std::size_t>(vertex)], Vertex(vertex));
}

TEST(BoardPlacementTests, NoSettlementIsLegalAfterSetupWithoutRoads)
{
    const Board board(SEED);
    EXPECT_TRUE(board.GetLegalSettlementVertices(FIRST, ROAD_NEEDED).empty());
}

TEST(BoardPlacementTests, LegalSettlementsExcludeTakenAndNeighboringVertices)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED);
    const std::vector<VertexId> legal = board.GetLegalSettlementVertices(SECOND, NO_ROAD_NEEDED);
    EXPECT_EQ(legal.size(), 50u);
    for (const int excluded : {4, 0, 1, 8})
        EXPECT_FALSE(Contains(legal, Vertex(excluded))) << "vertex " << excluded;
}

TEST(BoardPlacementTests, LegalSettlementsAgreeWithTheRule)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(0), NO_ROAD_NEEDED);
    board.PlaceRoad(FIRST, EdgeBetween(board, Vertex(0), Vertex(4)));
    board.PlaceRoad(FIRST, EdgeBetween(board, Vertex(4), Vertex(8)));
    for (const bool requireRoad : {NO_ROAD_NEEDED, ROAD_NEEDED})
    {
        const std::vector<VertexId> legal = board.GetLegalSettlementVertices(FIRST, requireRoad);
        for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
            EXPECT_EQ(Contains(legal, Vertex(vertex)),
                      board.CanPlaceSettlement(FIRST, Vertex(vertex), requireRoad) == ActionResult::OK)
                << "vertex " << vertex;
    }
    EXPECT_EQ(board.GetLegalSettlementVertices(FIRST, ROAD_NEEDED), (std::vector<VertexId>{Vertex(8)}));
}

TEST(BoardPlacementTests, NoRoadIsLegalOnAnEmptyBoard)
{
    const Board board(SEED);
    EXPECT_TRUE(board.GetLegalRoadEdges(FIRST).empty());
}

TEST(BoardPlacementTests, LegalRoadsAroundALoneSettlementAreTheEdgesAtItsVertex)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(4), NO_ROAD_NEEDED);
    EXPECT_EQ(board.GetLegalRoadEdges(FIRST), board.GetEdgesOfVertex(Vertex(4)));
    EXPECT_TRUE(board.GetLegalRoadEdges(SECOND).empty());
}

TEST(BoardPlacementTests, LegalRoadsGrowWithTheNetworkAndSkipTakenEdges)
{
    Board board(SEED);
    board.PlaceSettlement(FIRST, Vertex(0), NO_ROAD_NEEDED);
    const EdgeId first = EdgeBetween(board, Vertex(0), Vertex(4));
    board.PlaceRoad(FIRST, first);
    const std::vector<EdgeId> legal = board.GetLegalRoadEdges(FIRST);
    EXPECT_EQ(std::count(legal.begin(), legal.end(), first), 0);
    EXPECT_NE(std::find(legal.begin(), legal.end(), EdgeBetween(board, Vertex(4), Vertex(8))), legal.end());
    EXPECT_TRUE(std::is_sorted(legal.begin(), legal.end()));
}

#pragma endregion
