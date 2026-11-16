#include "api/IPlayer.h"
#include "economy/Bank.h"
#include "economy/Costs.h"
#include "economy/ResourceOps.h"
#include "players/Player.h"

#include <gtest/gtest.h>

using namespace CatanGame;

namespace
{
constexpr PlayerId PLAYER_ID{2};

Player MakePlayer()
{
    return Player(PLAYER_ID);
}
} // namespace

#pragma region Start state

TEST(PlayerTests, KeepsTheIdItWasCreatedWith)
{
    EXPECT_EQ(MakePlayer().Id(), PLAYER_ID);
}

TEST(PlayerTests, StartsWithAnEmptyHandAndAFullSupplyOfPieces)
{
    const Player player = MakePlayer();
    EXPECT_TRUE(ResourceOps::IsEmpty(player.Hand()));
    EXPECT_EQ(player.HandSize(), 0);
    EXPECT_EQ(player.RoadsLeft(), 15);
    EXPECT_EQ(player.SettlementsLeft(), 5);
    EXPECT_EQ(player.CitiesLeft(), 4);
    EXPECT_EQ(player.BuildingVictoryPoints(), 0);
    EXPECT_EQ(player.KnightsPlayed(), 0);
}
#pragma endregion

#pragma region Resource cards

TEST(PlayerTests, AddedCardsEndUpInTheHand)
{
    Player player = MakePlayer();
    EXPECT_TRUE(player.AddResources(ResourceBundle{1, 2, 0, 0, 3}));
    EXPECT_TRUE(player.AddResources(ResourceBundle{1, 0, 0, 4, 0}));
    EXPECT_EQ(player.Hand(), (ResourceBundle{2, 2, 0, 4, 3}));
    EXPECT_EQ(player.HandSize(), 11);
}

TEST(PlayerTests, AddingANegativeAmountIsRejectedAndChangesNothing)
{
    Player player = MakePlayer();
    player.AddResources(ResourceBundle{3, 3, 3, 3, 3});
    EXPECT_FALSE(player.AddResources(ResourceBundle{5, -1, 0, 0, 0}));
    EXPECT_EQ(player.Hand(), (ResourceBundle{3, 3, 3, 3, 3}));
}

TEST(PlayerTests, RemovedCardsLeaveTheHand)
{
    Player player = MakePlayer();
    player.AddResources(ResourceBundle{2, 2, 2, 2, 2});
    EXPECT_TRUE(player.RemoveResources(ResourceBundle{1, 0, 2, 0, 1}));
    EXPECT_EQ(player.Hand(), (ResourceBundle{1, 2, 0, 2, 1}));
}

TEST(PlayerTests, CanRemoveTheWholeHand)
{
    Player player = MakePlayer();
    player.AddResources(ResourceBundle{1, 2, 3, 4, 5});
    EXPECT_TRUE(player.RemoveResources(ResourceBundle{1, 2, 3, 4, 5}));
    EXPECT_EQ(player.HandSize(), 0);
}

TEST(PlayerTests, RemovingMoreThanTheHandHoldsRemovesNothing)
{
    Player player = MakePlayer();
    player.AddResources(ResourceBundle{2, 2, 2, 2, 2});
    EXPECT_FALSE(player.RemoveResources(ResourceBundle{1, 1, 3, 1, 1}));
    EXPECT_EQ(player.Hand(), (ResourceBundle{2, 2, 2, 2, 2}));
}

TEST(PlayerTests, RemovingANegativeAmountIsRejectedAndChangesNothing)
{
    Player player = MakePlayer();
    player.AddResources(ResourceBundle{2, 2, 2, 2, 2});
    EXPECT_FALSE(player.RemoveResources(ResourceBundle{-1, 0, 0, 0, 0}));
    EXPECT_EQ(player.Hand(), (ResourceBundle{2, 2, 2, 2, 2}));
}

TEST(PlayerTests, CanAffordExactlyWhatTheHandCovers)
{
    Player player = MakePlayer();
    player.AddResources(Costs::CITY);
    EXPECT_TRUE(player.CanAfford(Costs::CITY));
    EXPECT_FALSE(player.CanAfford(Costs::SETTLEMENT));
}

TEST(PlayerTests, CannotAffordWhenOneCardShort)
{
    Player player = MakePlayer();
    player.AddResources(ResourceBundle{0, 0, 0, 2, 2});
    EXPECT_FALSE(player.CanAfford(Costs::CITY));
    player.AddResources(ResourceBundle{0, 0, 0, 0, 1});
    EXPECT_TRUE(player.CanAfford(Costs::CITY));
}
#pragma endregion

#pragma region Paying

namespace
{
// A player holding `hand`, with the same cards taken out of `bank`, as in a real game.
Player MakePlayerHolding(const ResourceBundle& hand, Bank& bank)
{
    Player player(PLAYER_ID);
    bank.Withdraw(hand);
    player.AddResources(hand);
    return player;
}
} // namespace

TEST(PlayerTests, PayingMovesTheCostFromTheHandToTheBank)
{
    Bank bank;
    Player player = MakePlayerHolding(ResourceBundle{2, 2, 1, 1, 0}, bank);
    const int bankBefore = ResourceOps::Total(bank.Stock());

    EXPECT_TRUE(player.Pay(bank, Costs::SETTLEMENT));

    EXPECT_EQ(player.Hand(), (ResourceBundle{1, 1, 0, 0, 0}));
    EXPECT_EQ(ResourceOps::Total(bank.Stock()), bankBefore + 4);
    EXPECT_EQ(bank.Available(ResourceType::SHEEP), 19);
    EXPECT_EQ(bank.Available(ResourceType::WOOD), 19 - 2 + 1);
}

TEST(PlayerTests, PayingExactlyTheHandLeavesItEmpty)
{
    Bank bank;
    Player player = MakePlayerHolding(Costs::CITY, bank);
    EXPECT_TRUE(player.Pay(bank, Costs::CITY));
    EXPECT_EQ(player.HandSize(), 0);
    EXPECT_EQ(bank.Stock(), (ResourceBundle{19, 19, 19, 19, 19}));
}

TEST(PlayerTests, ACostOneCardBeyondTheHandChangesNothing)
{
    Bank bank;
    Player player = MakePlayerHolding(ResourceBundle{0, 0, 0, 2, 2}, bank); // a city needs 3 ore
    const ResourceBundle bankBefore = bank.Stock();

    EXPECT_FALSE(player.Pay(bank, Costs::CITY));

    EXPECT_EQ(player.Hand(), (ResourceBundle{0, 0, 0, 2, 2}));
    EXPECT_EQ(bank.Stock(), bankBefore);
}

TEST(PlayerTests, ANegativeCostChangesNothing)
{
    Bank bank;
    Player player = MakePlayerHolding(ResourceBundle{3, 3, 3, 3, 3}, bank);
    const ResourceBundle bankBefore = bank.Stock();

    EXPECT_FALSE(player.Pay(bank, ResourceBundle{1, -1, 0, 0, 0}));

    EXPECT_EQ(player.Hand(), (ResourceBundle{3, 3, 3, 3, 3}));
    EXPECT_EQ(bank.Stock(), bankBefore);
}

TEST(PlayerTests, AnEmptyCostSucceedsAndChangesNothing)
{
    Bank bank;
    Player player = MakePlayerHolding(ResourceBundle{1, 1, 1, 1, 1}, bank);
    const ResourceBundle bankBefore = bank.Stock();

    EXPECT_TRUE(player.Pay(bank, ResourceBundle{}));

    EXPECT_EQ(player.HandSize(), 5);
    EXPECT_EQ(bank.Stock(), bankBefore);
}

TEST(PlayerTests, EveryCostFromTheCostCardCanBePaidInOnePurchase)
{
    Bank bank;
    Player player = MakePlayerHolding(ResourceBundle{1, 1, 2, 3, 4}, bank);
    EXPECT_TRUE(player.Pay(bank, Costs::ROAD));
    EXPECT_TRUE(player.Pay(bank, Costs::DEVELOPMENT_CARD));
    EXPECT_TRUE(player.Pay(bank, Costs::CITY));
    EXPECT_EQ(player.Hand(), (ResourceBundle{0, 0, 1, 0, 0}));
    EXPECT_FALSE(player.Pay(bank, Costs::DEVELOPMENT_CARD));
}

#pragma endregion

#pragma region Pieces

TEST(PlayerTests, TakingARoadUsesOnePieceAndTheSixteenthFails)
{
    Player player = MakePlayer();
    EXPECT_TRUE(player.TakeRoad());
    EXPECT_EQ(player.RoadsLeft(), 14);
    for (int i = 0; i < 14; ++i)
        EXPECT_TRUE(player.TakeRoad());
    EXPECT_EQ(player.RoadsLeft(), 0);
    EXPECT_FALSE(player.TakeRoad());
    EXPECT_EQ(player.RoadsLeft(), 0);
}

TEST(PlayerTests, TakingSettlementsStopsAfterFive)
{
    Player player = MakePlayer();
    for (int i = 0; i < 5; ++i)
        EXPECT_TRUE(player.TakeSettlement());
    EXPECT_EQ(player.SettlementsLeft(), 0);
    EXPECT_FALSE(player.TakeSettlement());
}

TEST(PlayerTests, UpgradingNeedsASettlementOnTheBoard)
{
    Player player = MakePlayer();
    EXPECT_FALSE(player.UpgradeToCity());
    EXPECT_EQ(player.CitiesLeft(), 4);
    EXPECT_EQ(player.SettlementsLeft(), 5);
}

TEST(PlayerTests, UpgradingUsesACityPieceAndReturnsTheSettlementPiece)
{
    Player player = MakePlayer();
    player.TakeSettlement();
    player.TakeSettlement();
    EXPECT_TRUE(player.UpgradeToCity());
    EXPECT_EQ(player.CitiesLeft(), 3);
    EXPECT_EQ(player.SettlementsLeft(), 4);
}

TEST(PlayerTests, UpgradingStopsAfterFourCities)
{
    Player player = MakePlayer();
    for (int i = 0; i < 5; ++i)
        player.TakeSettlement();
    for (int i = 0; i < 4; ++i)
        EXPECT_TRUE(player.UpgradeToCity());
    player.TakeSettlement();
    EXPECT_FALSE(player.UpgradeToCity());
    EXPECT_EQ(player.CitiesLeft(), 0);
}

TEST(PlayerTests, BuildingPointsAreOnePerSettlementAndTwoPerCity)
{
    Player player = MakePlayer();
    player.TakeSettlement();
    player.TakeSettlement();
    player.TakeSettlement();
    EXPECT_EQ(player.BuildingVictoryPoints(), 3);
    player.UpgradeToCity();
    EXPECT_EQ(player.BuildingVictoryPoints(), 4); // 2 settlements + 1 city
    player.UpgradeToCity();
    EXPECT_EQ(player.BuildingVictoryPoints(), 5); // 1 settlement + 2 cities
}

TEST(PlayerTests, RoadsDoNotGiveVictoryPoints)
{
    Player player = MakePlayer();
    player.TakeRoad();
    player.TakeRoad();
    EXPECT_EQ(player.BuildingVictoryPoints(), 0);
}
#pragma endregion

#pragma region Development cards

TEST(PlayerTests, ABoughtCardCannotBePlayedInTheSameTurn)
{
    Player player = MakePlayer();
    player.AddDevCard(DevCardType::KNIGHT);
    EXPECT_EQ(player.DevCardCount(DevCardType::KNIGHT), 1);
    EXPECT_FALSE(player.CanPlayDevCard(DevCardType::KNIGHT));
    EXPECT_FALSE(player.PlayDevCard(DevCardType::KNIGHT));
    EXPECT_EQ(player.DevCardCount(DevCardType::KNIGHT), 1);
    EXPECT_EQ(player.KnightsPlayed(), 0);
}

TEST(PlayerTests, ACardBecomesPlayableAtTheNextStartOfTurn)
{
    Player player = MakePlayer();
    player.AddDevCard(DevCardType::MONOPOLY);
    player.StartTurn();
    EXPECT_TRUE(player.CanPlayDevCard(DevCardType::MONOPOLY));
    EXPECT_TRUE(player.PlayDevCard(DevCardType::MONOPOLY));
    EXPECT_EQ(player.DevCardCount(DevCardType::MONOPOLY), 0);
}

TEST(PlayerTests, CannotPlayACardThePlayerDoesNotHave)
{
    Player player = MakePlayer();
    player.StartTurn();
    EXPECT_FALSE(player.CanPlayDevCard(DevCardType::YEAR_OF_PLENTY));
    EXPECT_FALSE(player.PlayDevCard(DevCardType::YEAR_OF_PLENTY));
}

TEST(PlayerTests, OnlyOneDevelopmentCardCanBePlayedPerTurn)
{
    Player player = MakePlayer();
    player.AddDevCard(DevCardType::KNIGHT);
    player.AddDevCard(DevCardType::KNIGHT);
    player.AddDevCard(DevCardType::ROAD_BUILDING);
    player.StartTurn();
    EXPECT_TRUE(player.PlayDevCard(DevCardType::KNIGHT));
    EXPECT_FALSE(player.CanPlayDevCard(DevCardType::KNIGHT));
    EXPECT_FALSE(player.CanPlayDevCard(DevCardType::ROAD_BUILDING));
    EXPECT_FALSE(player.PlayDevCard(DevCardType::ROAD_BUILDING));
    EXPECT_EQ(player.DevCardCount(DevCardType::KNIGHT), 1);
    EXPECT_EQ(player.DevCardCount(DevCardType::ROAD_BUILDING), 1);

    player.StartTurn();
    EXPECT_TRUE(player.PlayDevCard(DevCardType::KNIGHT));
    EXPECT_EQ(player.KnightsPlayed(), 2);
}

TEST(PlayerTests, ACardBoughtTodayDoesNotMakeTheOlderCopiesUnplayable)
{
    Player player = MakePlayer();
    player.AddDevCard(DevCardType::KNIGHT);
    player.StartTurn();
    player.AddDevCard(DevCardType::KNIGHT); // bought this turn
    EXPECT_TRUE(player.PlayDevCard(DevCardType::KNIGHT));
    EXPECT_EQ(player.DevCardCount(DevCardType::KNIGHT), 1);

    player.StartTurn();
    EXPECT_TRUE(player.PlayDevCard(DevCardType::KNIGHT)); // the one bought last turn
    EXPECT_EQ(player.KnightsPlayed(), 2);
}

TEST(PlayerTests, OnlyKnightsCountAsPlayedKnights)
{
    Player player = MakePlayer();
    player.AddDevCard(DevCardType::ROAD_BUILDING);
    player.StartTurn();
    player.PlayDevCard(DevCardType::ROAD_BUILDING);
    EXPECT_EQ(player.KnightsPlayed(), 0);
}

TEST(PlayerTests, VictoryPointCardsAreKeptAndNeverPlayed)
{
    Player player = MakePlayer();
    player.AddDevCard(DevCardType::VICTORY_POINT);
    player.AddDevCard(DevCardType::VICTORY_POINT);
    player.StartTurn();
    EXPECT_EQ(player.DevCardCount(DevCardType::VICTORY_POINT), 2);
    EXPECT_FALSE(player.CanPlayDevCard(DevCardType::VICTORY_POINT));
    EXPECT_FALSE(player.PlayDevCard(DevCardType::VICTORY_POINT));
    EXPECT_EQ(player.DevCardCount(DevCardType::VICTORY_POINT), 2);
}

TEST(PlayerTests, PlayersDoNotShareState)
{
    Player first(PlayerId{0});
    const Player second(PlayerId{1});
    first.AddResources(ResourceBundle{1, 1, 1, 1, 1});
    first.TakeRoad();
    first.AddDevCard(DevCardType::KNIGHT);
    EXPECT_EQ(second.HandSize(), 0);
    EXPECT_EQ(second.RoadsLeft(), 15);
    EXPECT_EQ(second.DevCardCount(DevCardType::KNIGHT), 0);
}
#pragma endregion

#pragma region Read-only interface

TEST(PlayerTests, CanBeReadThroughTheApiInterface)
{
    Player player = MakePlayer();
    player.AddResources(ResourceBundle{1, 0, 2, 0, 0});
    player.TakeRoad();
    player.TakeSettlement();
    player.AddDevCard(DevCardType::KNIGHT);

    const IPlayer& view = player;
    EXPECT_EQ(view.Id(), PLAYER_ID);
    EXPECT_EQ(view.Hand(), (ResourceBundle{1, 0, 2, 0, 0}));
    EXPECT_EQ(view.HandSize(), 3);
    EXPECT_EQ(view.RoadsLeft(), 14);
    EXPECT_EQ(view.SettlementsLeft(), 4);
    EXPECT_EQ(view.CitiesLeft(), 4);
    EXPECT_EQ(view.DevCardCount(DevCardType::KNIGHT), 1);
    EXPECT_EQ(view.KnightsPlayed(), 0);
}

TEST(PlayerTests, TheInterfaceReferenceSeesLaterChanges)
{
    Player player = MakePlayer();
    const IPlayer& view = player;
    player.TakeRoad();
    player.AddResources(ResourceBundle{0, 0, 0, 0, 4});
    player.AddDevCard(DevCardType::KNIGHT);
    player.StartTurn();
    player.PlayDevCard(DevCardType::KNIGHT);
    EXPECT_EQ(view.RoadsLeft(), 14);
    EXPECT_EQ(view.HandSize(), 4);
    EXPECT_EQ(view.DevCardCount(DevCardType::KNIGHT), 0);
    EXPECT_EQ(view.KnightsPlayed(), 1);
}

#pragma endregion
