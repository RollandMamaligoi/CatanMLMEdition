#include "economy/Bank.h"
#include "economy/ResourceDistribution.h"
#include "economy/ResourceOps.h"
#include "players/Player.h"

#include <gtest/gtest.h>
#include <vector>

using namespace CatanGame;

namespace
{
constexpr PlayerId ALICE{0};
constexpr PlayerId BOB{1};
constexpr PlayerId CAROL{2};

ResourceBundle CardsFor(const std::vector<Payout>& payouts, PlayerId player)
{
    for (const Payout& payout : payouts)
    {
        if (payout.player == player)
            return payout.cards;
    }
    return ResourceBundle{};
}

// A bank that holds only `left` cards of `type` (everything else is still at 19).
Bank BankWithOnly(ResourceType type, int left)
{
    Bank bank;
    bank.Withdraw(ResourceOps::Single(type, Bank::INITIAL_STOCK_PER_RESOURCE - left));
    return bank;
}

std::vector<Player> MakePlayers()
{
    std::vector<Player> players;
    players.push_back(Player(ALICE));
    players.push_back(Player(BOB));
    players.push_back(Player(CAROL));
    return players;
}
} // namespace

#pragma region Plan

TEST(ResourceDistributionTests, NoClaimsPaysNothing)
{
    EXPECT_TRUE(ResourceDistribution::Plan(Bank{}, {}).empty());
}

TEST(ResourceDistributionTests, ASettlementGetsOneCardAndACityTwo)
{
    const std::vector<ResourceClaim> claims = {{ALICE, ResourceType::WOOD, 1}, {BOB, ResourceType::WHEAT, 2}};
    const auto payouts = ResourceDistribution::Plan(Bank{}, claims);
    EXPECT_EQ(payouts.size(), 2U);
    EXPECT_EQ(CardsFor(payouts, ALICE), (ResourceBundle{1, 0, 0, 0, 0}));
    EXPECT_EQ(CardsFor(payouts, BOB), (ResourceBundle{0, 0, 0, 2, 0}));
}

TEST(ResourceDistributionTests, SeveralClaimsOfOnePlayerAreAddedUp)
{
    const std::vector<ResourceClaim> claims = {
        {ALICE, ResourceType::ORE, 1}, {ALICE, ResourceType::ORE, 2}, {ALICE, ResourceType::SHEEP, 1}};
    const auto payouts = ResourceDistribution::Plan(Bank{}, claims);
    EXPECT_EQ(payouts.size(), 1U);
    EXPECT_EQ(CardsFor(payouts, ALICE), (ResourceBundle{0, 0, 1, 0, 3}));
}

TEST(ResourceDistributionTests, TwoPlayersCanShareOneResourceWhenTheBankCoversBoth)
{
    const Bank bank = BankWithOnly(ResourceType::BRICK, 3);
    const std::vector<ResourceClaim> claims = {{ALICE, ResourceType::BRICK, 1}, {BOB, ResourceType::BRICK, 2}};
    const auto payouts = ResourceDistribution::Plan(bank, claims);
    EXPECT_EQ(CardsFor(payouts, ALICE), (ResourceBundle{0, 1, 0, 0, 0}));
    EXPECT_EQ(CardsFor(payouts, BOB), (ResourceBundle{0, 2, 0, 0, 0}));
}

TEST(ResourceDistributionTests, WhenTheBankCannotCoverTwoPlayersNobodyGetsThatResource)
{
    const Bank bank = BankWithOnly(ResourceType::BRICK, 2);
    const std::vector<ResourceClaim> claims = {{ALICE, ResourceType::BRICK, 1}, {BOB, ResourceType::BRICK, 2}};
    EXPECT_TRUE(ResourceDistribution::Plan(bank, claims).empty());
}

TEST(ResourceDistributionTests, ShortageOfOneResourceDoesNotBlockTheOthers)
{
    const Bank bank = BankWithOnly(ResourceType::BRICK, 2);
    const std::vector<ResourceClaim> claims = {{ALICE, ResourceType::BRICK, 1},
                                               {BOB, ResourceType::BRICK, 2},
                                               {ALICE, ResourceType::WOOD, 1},
                                               {BOB, ResourceType::SHEEP, 1}};
    const auto payouts = ResourceDistribution::Plan(bank, claims);
    EXPECT_EQ(CardsFor(payouts, ALICE), (ResourceBundle{1, 0, 0, 0, 0}));
    EXPECT_EQ(CardsFor(payouts, BOB), (ResourceBundle{0, 0, 1, 0, 0}));
}

TEST(ResourceDistributionTests, ASinglePlayerOwedMoreThanTheBankHoldsGetsWhatIsLeft)
{
    const Bank bank = BankWithOnly(ResourceType::WHEAT, 1);
    const std::vector<ResourceClaim> claims = {{ALICE, ResourceType::WHEAT, 2}};
    EXPECT_EQ(CardsFor(ResourceDistribution::Plan(bank, claims), ALICE), (ResourceBundle{0, 0, 0, 1, 0}));
}

TEST(ResourceDistributionTests, ASinglePlayerWithSeveralClaimsStillCountsAsOnePlayer)
{
    const Bank bank = BankWithOnly(ResourceType::WHEAT, 2);
    const std::vector<ResourceClaim> claims = {{ALICE, ResourceType::WHEAT, 2}, {ALICE, ResourceType::WHEAT, 1}};
    EXPECT_EQ(CardsFor(ResourceDistribution::Plan(bank, claims), ALICE), (ResourceBundle{0, 0, 0, 2, 0}));
}

TEST(ResourceDistributionTests, AnEmptyBankPaysNothingEvenToASinglePlayer)
{
    const Bank bank = BankWithOnly(ResourceType::ORE, 0);
    const std::vector<ResourceClaim> claims = {{ALICE, ResourceType::ORE, 1}};
    EXPECT_TRUE(ResourceDistribution::Plan(bank, claims).empty());
}

TEST(ResourceDistributionTests, ClaimsWithAnAmountOfZeroOrLessAreIgnored)
{
    const std::vector<ResourceClaim> claims = {{ALICE, ResourceType::WOOD, 0}, {BOB, ResourceType::WOOD, -2}};
    EXPECT_TRUE(ResourceDistribution::Plan(Bank{}, claims).empty());
}

TEST(ResourceDistributionTests, PlanningDoesNotChangeTheBank)
{
    const Bank bank;
    ResourceDistribution::Plan(bank, {{ALICE, ResourceType::WOOD, 3}});
    EXPECT_EQ(bank.Available(ResourceType::WOOD), 19);
}

#pragma endregion

#pragma region Distribute

TEST(ResourceDistributionTests, DistributeMovesTheCardsFromTheBankToThePlayers)
{
    Bank bank;
    std::vector<Player> players = MakePlayers();
    const std::vector<ResourceClaim> claims = {{ALICE, ResourceType::WOOD, 1}, {CAROL, ResourceType::ORE, 2}};

    const auto paidOut = ResourceDistribution::Distribute(bank, players, claims);

    EXPECT_EQ(paidOut.size(), 2U);
    EXPECT_EQ(players[0].Hand(), (ResourceBundle{1, 0, 0, 0, 0}));
    EXPECT_EQ(players[1].HandSize(), 0);
    EXPECT_EQ(players[2].Hand(), (ResourceBundle{0, 0, 0, 0, 2}));
    EXPECT_EQ(bank.Available(ResourceType::WOOD), 18);
    EXPECT_EQ(bank.Available(ResourceType::ORE), 17);
}

TEST(ResourceDistributionTests, DistributeUnderShortageLeavesTheBankAndPlayersUntouched)
{
    Bank bank = BankWithOnly(ResourceType::SHEEP, 1);
    std::vector<Player> players = MakePlayers();
    const std::vector<ResourceClaim> claims = {{ALICE, ResourceType::SHEEP, 1}, {BOB, ResourceType::SHEEP, 1}};

    EXPECT_TRUE(ResourceDistribution::Distribute(bank, players, claims).empty());
    EXPECT_EQ(players[0].HandSize(), 0);
    EXPECT_EQ(players[1].HandSize(), 0);
    EXPECT_EQ(bank.Available(ResourceType::SHEEP), 1);
}

TEST(ResourceDistributionTests, DistributeSkipsAnUnknownPlayerAndKeepsTheirCardsInTheBank)
{
    Bank bank;
    std::vector<Player> players = MakePlayers();
    const std::vector<ResourceClaim> claims = {{PlayerId{9}, ResourceType::WOOD, 2}, {ALICE, ResourceType::BRICK, 1}};

    const auto paidOut = ResourceDistribution::Distribute(bank, players, claims);

    EXPECT_EQ(paidOut.size(), 1U);
    EXPECT_EQ(players[0].Hand(), (ResourceBundle{0, 1, 0, 0, 0}));
    EXPECT_EQ(bank.Available(ResourceType::WOOD), 19);
}

#pragma endregion
