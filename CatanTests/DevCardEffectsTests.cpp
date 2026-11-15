#include "economy/Bank.h"
#include "economy/DevCardEffects.h"
#include "economy/ResourceOps.h"
#include "players/Player.h"

#include <gtest/gtest.h>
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
