#include "economy/Bank.h"
#include "economy/DiscardRules.h"
#include "economy/ResourceOps.h"
#include "players/Player.h"

#include <gtest/gtest.h>

using namespace CatanGame;

namespace
{
// A player holding `hand`, with the same cards taken out of `bank`, as in a real game.
Player MakePlayerHolding(const ResourceBundle& hand, Bank& bank)
{
    Player player(PlayerId{0});
    bank.Withdraw(hand);
    player.AddResources(hand);
    return player;
}
} // namespace

#pragma region How many cards

TEST(DiscardRulesTests, NobodyDiscardsUpToSevenCards)
{
    for (int handSize = 0; handSize <= 7; ++handSize)
        EXPECT_EQ(DiscardRules::CardsToDiscard(handSize), 0) << handSize;
}

TEST(DiscardRulesTests, EightOrMoreCardsMeansDiscardingHalfRoundedDown)
{
    EXPECT_EQ(DiscardRules::CardsToDiscard(8), 4);
    EXPECT_EQ(DiscardRules::CardsToDiscard(9), 4);
    EXPECT_EQ(DiscardRules::CardsToDiscard(10), 5);
    EXPECT_EQ(DiscardRules::CardsToDiscard(11), 5);
    EXPECT_EQ(DiscardRules::CardsToDiscard(15), 7);
}

TEST(DiscardRulesTests, OnlyAHandAboveTheLimitMustDiscard)
{
    Bank bank;
    EXPECT_FALSE(DiscardRules::MustDiscard(MakePlayerHolding(ResourceBundle{2, 2, 2, 1, 0}, bank))); // 7 cards
    EXPECT_TRUE(DiscardRules::MustDiscard(MakePlayerHolding(ResourceBundle{2, 2, 2, 1, 1}, bank)));  // 8 cards
}

TEST(DiscardRulesTests, DevelopmentCardsDoNotCountTowardsTheLimit)
{
    Player player(PlayerId{0});
    player.AddResources(ResourceBundle{1, 1, 1, 1, 1});
    for (int i = 0; i < 10; ++i)
        player.AddDevCard(DevCardType::VICTORY_POINT);
    EXPECT_FALSE(DiscardRules::MustDiscard(player));
}

#pragma endregion

#pragma region Validating a discard

TEST(DiscardRulesTests, ADiscardOfExactlyHalfFromTheHandIsValid)
{
    Bank bank;
    const Player player = MakePlayerHolding(ResourceBundle{3, 2, 2, 1, 1}, bank); // 9 cards, discard 4
    EXPECT_TRUE(DiscardRules::IsValidDiscard(player, ResourceBundle{2, 1, 1, 0, 0}));
    EXPECT_TRUE(DiscardRules::IsValidDiscard(player, ResourceBundle{3, 0, 0, 1, 0}));
}

TEST(DiscardRulesTests, TooFewOrTooManyCardsIsNotAValidDiscard)
{
    Bank bank;
    const Player player = MakePlayerHolding(ResourceBundle{3, 2, 2, 1, 1}, bank); // must discard 4
    EXPECT_FALSE(DiscardRules::IsValidDiscard(player, ResourceBundle{2, 1, 0, 0, 0}));
    EXPECT_FALSE(DiscardRules::IsValidDiscard(player, ResourceBundle{2, 1, 1, 1, 0}));
    EXPECT_FALSE(DiscardRules::IsValidDiscard(player, ResourceBundle{}));
}

TEST(DiscardRulesTests, CardsThePlayerDoesNotHoldAreNotAValidDiscard)
{
    Bank bank;
    const Player player = MakePlayerHolding(ResourceBundle{3, 2, 2, 1, 1}, bank); // no more than 1 ore
    EXPECT_FALSE(DiscardRules::IsValidDiscard(player, ResourceBundle{0, 0, 0, 0, 4}));
    EXPECT_FALSE(DiscardRules::IsValidDiscard(player, ResourceBundle{1, 1, 0, 0, 2})); // right total, 2 ore held: 1
}

TEST(DiscardRulesTests, ANegativeAmountIsNotAValidDiscardEvenWithTheRightTotal)
{
    Bank bank;
    const Player player = MakePlayerHolding(ResourceBundle{3, 2, 2, 1, 1}, bank);
    EXPECT_FALSE(DiscardRules::IsValidDiscard(player, ResourceBundle{5, -1, 0, 0, 0}));
}

TEST(DiscardRulesTests, APlayerAtTheLimitCannotDiscardAnything)
{
    Bank bank;
    const Player player = MakePlayerHolding(ResourceBundle{2, 2, 2, 1, 0}, bank); // 7 cards
    EXPECT_FALSE(DiscardRules::IsValidDiscard(player, ResourceBundle{}));
    EXPECT_FALSE(DiscardRules::IsValidDiscard(player, ResourceBundle{1, 0, 0, 0, 0}));
}

#pragma endregion

#pragma region Discarding

TEST(DiscardRulesTests, DiscardMovesTheCardsFromTheHandBackToTheBank)
{
    Bank bank;
    Player player = MakePlayerHolding(ResourceBundle{3, 2, 2, 1, 1}, bank);
    const int bankBefore = ResourceOps::Total(bank.Stock());

    EXPECT_TRUE(DiscardRules::Discard(player, bank, ResourceBundle{2, 1, 1, 0, 0}));

    EXPECT_EQ(player.Hand(), (ResourceBundle{1, 1, 1, 1, 1}));
    EXPECT_EQ(ResourceOps::Total(bank.Stock()), bankBefore + 4);
    EXPECT_EQ(bank.Available(ResourceType::WOOD), 19 - 3 + 2);
}

TEST(DiscardRulesTests, AnInvalidDiscardChangesNothing)
{
    Bank bank;
    Player player = MakePlayerHolding(ResourceBundle{3, 2, 2, 1, 1}, bank);
    const ResourceBundle bankBefore = bank.Stock();

    EXPECT_FALSE(DiscardRules::Discard(player, bank, ResourceBundle{1, 0, 0, 0, 0}));

    EXPECT_EQ(player.Hand(), (ResourceBundle{3, 2, 2, 1, 1}));
    EXPECT_EQ(bank.Stock(), bankBefore);
}

TEST(DiscardRulesTests, ADiscardCannotBeRepeatedOnceTheHandIsDownToTheLimit)
{
    Bank bank;
    Player player = MakePlayerHolding(ResourceBundle{3, 2, 2, 1, 1}, bank); // 9 cards, discards 4, left 5
    EXPECT_TRUE(DiscardRules::Discard(player, bank, ResourceBundle{2, 1, 1, 0, 0}));
    EXPECT_FALSE(DiscardRules::MustDiscard(player));
    EXPECT_FALSE(DiscardRules::Discard(player, bank, ResourceBundle{1, 0, 0, 0, 0}));
    EXPECT_EQ(player.HandSize(), 5);
}

#pragma endregion
