#include "board/Board.h"
#include "economy/Bank.h"
#include "economy/DevCardEffects.h"
#include "economy/ResourceOps.h"
#include "players/Player.h"

#include <array>
#include <gtest/gtest.h>
#include <optional>
#include <vector>

using namespace CatanGame;

namespace
{
std::vector<Player> MakePlayers(int count)
{
    std::vector<Player> players;
    for (int id = 0; id < count; ++id)
        players.push_back(Player(PlayerId{id}));
    return players;
}
} // namespace

#pragma region Year of Plenty

TEST(DevCardEffectsTests, YearOfPlentyGivesTwoDifferentResourcesFromTheBank)
{
    Player player(PlayerId{0});
    Bank bank;
    EXPECT_TRUE(DevCardEffects::ApplyYearOfPlenty(player, bank, ResourceType::ORE, ResourceType::WOOD));
    EXPECT_EQ(player.Hand(), (ResourceBundle{1, 0, 0, 0, 1}));
    EXPECT_EQ(bank.Available(ResourceType::ORE), 18);
    EXPECT_EQ(bank.Available(ResourceType::WOOD), 18);
    EXPECT_EQ(bank.Available(ResourceType::BRICK), 19);
}

TEST(DevCardEffectsTests, YearOfPlentyAllowsTheSameResourceTwice)
{
    Player player(PlayerId{0});
    Bank bank;
    EXPECT_TRUE(DevCardEffects::ApplyYearOfPlenty(player, bank, ResourceType::WHEAT, ResourceType::WHEAT));
    EXPECT_EQ(player.Hand(), (ResourceBundle{0, 0, 0, 2, 0}));
    EXPECT_EQ(bank.Available(ResourceType::WHEAT), 17);
}

TEST(DevCardEffectsTests, YearOfPlentyFailsWhenTheBankHasOnlyOneOfTheTwoCards)
{
    Player player(PlayerId{0});
    Bank bank;
    bank.Withdraw(ResourceOps::Single(ResourceType::WHEAT, 18)); // one wheat left
    EXPECT_FALSE(DevCardEffects::ApplyYearOfPlenty(player, bank, ResourceType::WHEAT, ResourceType::WHEAT));
    EXPECT_EQ(player.HandSize(), 0);
    EXPECT_EQ(bank.Available(ResourceType::WHEAT), 1);
}

TEST(DevCardEffectsTests, YearOfPlentyFailsWithoutTakingTheFirstCardWhenTheSecondIsMissing)
{
    Player player(PlayerId{0});
    Bank bank;
    bank.Withdraw(ResourceOps::Single(ResourceType::ORE, 19)); // no ore left
    EXPECT_FALSE(DevCardEffects::ApplyYearOfPlenty(player, bank, ResourceType::WOOD, ResourceType::ORE));
    EXPECT_EQ(player.HandSize(), 0);
    EXPECT_EQ(bank.Available(ResourceType::WOOD), 19);
}

#pragma endregion

#pragma region Monopoly

TEST(DevCardEffectsTests, MonopolyTakesAllCardsOfOneResourceFromEveryOtherPlayer)
{
    std::vector<Player> players = MakePlayers(3);
    players[0].AddResources(ResourceBundle{1, 0, 0, 0, 0});
    players[1].AddResources(ResourceBundle{2, 3, 0, 0, 0});
    players[2].AddResources(ResourceBundle{3, 0, 1, 0, 0});

    const int taken = DevCardEffects::ApplyMonopoly(players, PlayerId{0}, ResourceType::WOOD);

    EXPECT_EQ(taken, 5);
    EXPECT_EQ(players[0].Hand(), (ResourceBundle{6, 0, 0, 0, 0}));
    EXPECT_EQ(players[1].Hand(), (ResourceBundle{0, 3, 0, 0, 0}));
    EXPECT_EQ(players[2].Hand(), (ResourceBundle{0, 0, 1, 0, 0}));
}

TEST(DevCardEffectsTests, MonopolyWorksForTheBeneficiaryNotBeingTheFirstPlayer)
{
    std::vector<Player> players = MakePlayers(3);
    players[0].AddResources(ResourceBundle{0, 0, 0, 0, 2});
    players[2].AddResources(ResourceBundle{0, 0, 0, 0, 4});

    EXPECT_EQ(DevCardEffects::ApplyMonopoly(players, PlayerId{1}, ResourceType::ORE), 6);
    EXPECT_EQ(players[1].Hand(), (ResourceBundle{0, 0, 0, 0, 6}));
    EXPECT_EQ(players[0].HandSize(), 0);
    EXPECT_EQ(players[2].HandSize(), 0);
}

TEST(DevCardEffectsTests, MonopolyWhenNobodyHasTheResourceChangesNothing)
{
    std::vector<Player> players = MakePlayers(2);
    players[1].AddResources(ResourceBundle{0, 2, 0, 0, 0});
    EXPECT_EQ(DevCardEffects::ApplyMonopoly(players, PlayerId{0}, ResourceType::SHEEP), 0);
    EXPECT_EQ(players[0].HandSize(), 0);
    EXPECT_EQ(players[1].Hand(), (ResourceBundle{0, 2, 0, 0, 0}));
}

TEST(DevCardEffectsTests, MonopolyWithAnUnknownBeneficiaryChangesNothing)
{
    std::vector<Player> players = MakePlayers(2);
    players[0].AddResources(ResourceBundle{4, 0, 0, 0, 0});
    EXPECT_EQ(DevCardEffects::ApplyMonopoly(players, PlayerId{9}, ResourceType::WOOD), 0);
    EXPECT_EQ(players[0].Hand(), (ResourceBundle{4, 0, 0, 0, 0}));
}

#pragma endregion

#pragma region Road Building

namespace
{
constexpr PlayerId BUILDER{1};

// A board with one settlement of BUILDER, and two edges that can be built in a row from it:
// `first` touches the settlement, `second` continues from the far end of `first`.
struct RoadSetup
{
    Board board{99};
    EdgeId first;
    EdgeId second;
    EdgeId unconnected;

    RoadSetup()
    {
        const VertexId start{0};
        board.PlaceSettlement(BUILDER, start, false);
        first = board.GetEdgesOfVertex(start).front();
        const std::array<VertexId, 2> ends = board.GetEndpoints(first);
        const VertexId farEnd = (ends[0] == start) ? ends[1] : ends[0];
        for (const EdgeId edge : board.GetEdgesOfVertex(farEnd))
            if (edge != first)
            {
                second = edge;
                break;
            }
        // An edge touching nothing of BUILDER's.
        for (int index = IBoard::EDGE_COUNT - 1; index >= 0; --index)
            if (board.CanPlaceRoad(BUILDER, EdgeId{index}) == ActionResult::NOT_CONNECTED)
            {
                unconnected = EdgeId{index};
                break;
            }
    }
};

int RoadsOnBoard(const IBoard& board)
{
    int roads = 0;
    for (int index = 0; index < IBoard::EDGE_COUNT; ++index)
        if (board.GetRoadOwner(EdgeId{index}))
            ++roads;
    return roads;
}
} // namespace

TEST(DevCardEffectsTests, RoadBuildingPlacesTwoRoadsForFree)
{
    RoadSetup setup;
    Player player(BUILDER);

    EXPECT_EQ(DevCardEffects::ApplyRoadBuilding(player, setup.board, setup.first, setup.second), ActionResult::OK);

    EXPECT_EQ(setup.board.GetRoadOwner(setup.first), BUILDER);
    EXPECT_EQ(setup.board.GetRoadOwner(setup.second), BUILDER);
    EXPECT_EQ(player.RoadsLeft(), Player::ROADS_PER_PLAYER - 2);
    EXPECT_EQ(player.HandSize(), 0);
}

TEST(DevCardEffectsTests, RoadBuildingSecondRoadMayConnectThroughTheFirst)
{
    RoadSetup setup;
    Player player(BUILDER);
    // On its own the second road touches nothing of the builder's yet.
    ASSERT_EQ(setup.board.CanPlaceRoad(BUILDER, setup.second), ActionResult::NOT_CONNECTED);

    EXPECT_EQ(DevCardEffects::ApplyRoadBuilding(player, setup.board, setup.first, setup.second), ActionResult::OK);
}

TEST(DevCardEffectsTests, RoadBuildingWithABadFirstRoadChangesNothing)
{
    RoadSetup setup;
    Player player(BUILDER);

    EXPECT_EQ(DevCardEffects::ApplyRoadBuilding(player, setup.board, setup.unconnected, setup.second),
              ActionResult::NOT_CONNECTED);

    EXPECT_EQ(RoadsOnBoard(setup.board), 0);
    EXPECT_EQ(player.RoadsLeft(), Player::ROADS_PER_PLAYER);
}

TEST(DevCardEffectsTests, RoadBuildingWithABadSecondRoadDoesNotKeepTheFirst)
{
    RoadSetup setup;
    Player player(BUILDER);

    EXPECT_EQ(DevCardEffects::ApplyRoadBuilding(player, setup.board, setup.first, setup.unconnected),
              ActionResult::NOT_CONNECTED);

    EXPECT_EQ(RoadsOnBoard(setup.board), 0);
    EXPECT_EQ(player.RoadsLeft(), Player::ROADS_PER_PLAYER);
}

TEST(DevCardEffectsTests, RoadBuildingCannotPlaceTheSameRoadTwice)
{
    RoadSetup setup;
    Player player(BUILDER);

    EXPECT_EQ(DevCardEffects::ApplyRoadBuilding(player, setup.board, setup.first, setup.first),
              ActionResult::POSITION_OCCUPIED);

    EXPECT_EQ(RoadsOnBoard(setup.board), 0);
}

TEST(DevCardEffectsTests, RoadBuildingRefusesAnEdgeOutsideTheBoard)
{
    RoadSetup setup;
    Player player(BUILDER);

    EXPECT_EQ(DevCardEffects::ApplyRoadBuilding(player, setup.board, EdgeId{999}, setup.second),
              ActionResult::INVALID_POSITION);
    EXPECT_EQ(RoadsOnBoard(setup.board), 0);
}

TEST(DevCardEffectsTests, RoadBuildingNeedsTwoRoadsWhenThePlayerHasEnough)
{
    RoadSetup setup;
    Player player(BUILDER);

    EXPECT_EQ(DevCardEffects::ApplyRoadBuilding(player, setup.board, setup.first, std::nullopt),
              ActionResult::INVALID_POSITION);

    EXPECT_EQ(RoadsOnBoard(setup.board), 0);
    EXPECT_EQ(player.RoadsLeft(), Player::ROADS_PER_PLAYER);
}

TEST(DevCardEffectsTests, RoadBuildingWithOneRoadPieceLeftPlacesOnlyOne)
{
    RoadSetup setup;
    Player player(BUILDER);
    while (player.RoadsLeft() > 1)
        player.TakeRoad();

    EXPECT_EQ(DevCardEffects::ApplyRoadBuilding(player, setup.board, setup.first, std::nullopt), ActionResult::OK);

    EXPECT_EQ(setup.board.GetRoadOwner(setup.first), BUILDER);
    EXPECT_EQ(player.RoadsLeft(), 0);
}

TEST(DevCardEffectsTests, RoadBuildingWithOneRoadPieceLeftRefusesTwoRoads)
{
    RoadSetup setup;
    Player player(BUILDER);
    while (player.RoadsLeft() > 1)
        player.TakeRoad();

    EXPECT_EQ(DevCardEffects::ApplyRoadBuilding(player, setup.board, setup.first, setup.second),
              ActionResult::NO_PIECES_LEFT);

    EXPECT_EQ(RoadsOnBoard(setup.board), 0);
    EXPECT_EQ(player.RoadsLeft(), 1);
}

TEST(DevCardEffectsTests, RoadBuildingWithNoRoadPiecesLeftIsRefused)
{
    RoadSetup setup;
    Player player(BUILDER);
    while (player.RoadsLeft() > 0)
        player.TakeRoad();

    EXPECT_EQ(DevCardEffects::ApplyRoadBuilding(player, setup.board, setup.first, std::nullopt),
              ActionResult::NO_PIECES_LEFT);
    EXPECT_EQ(RoadsOnBoard(setup.board), 0);
}

#pragma endregion
