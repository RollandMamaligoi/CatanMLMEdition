#include "economy/DevCardDeck.h"

#include <gtest/gtest.h>
#include <map>
#include <vector>

using namespace CatanGame;

namespace
{
std::vector<DevCardType> DrawAll(DevCardDeck& deck)
{
    // Stops after twice the deck size, so a broken Draw fails the tests instead of hanging them.
    std::vector<DevCardType> cards;
    for (int attempt = 0; attempt < 2 * DevCardDeck::TOTAL_CARDS; ++attempt)
    {
        const auto card = deck.Draw();
        if (!card)
            break;
        cards.push_back(*card);
    }
    return cards;
}

std::map<DevCardType, int> CountByType(const std::vector<DevCardType>& cards)
{
    std::map<DevCardType, int> counts;
    for (const DevCardType card : cards)
        ++counts[card];
    return counts;
}
} // namespace

TEST(DevCardDeckTests, ShuffledDeckHoldsTheTwentyFiveCardsOfTheGame)
{
    DevCardDeck deck(12345);
    EXPECT_EQ(deck.Remaining(), 25);
    EXPECT_EQ(DevCardDeck::TOTAL_CARDS, 25);

    const auto counts = CountByType(DrawAll(deck));
    EXPECT_EQ(counts.at(DevCardType::KNIGHT), 14);
    EXPECT_EQ(counts.at(DevCardType::VICTORY_POINT), 5);
    EXPECT_EQ(counts.at(DevCardType::ROAD_BUILDING), 2);
    EXPECT_EQ(counts.at(DevCardType::YEAR_OF_PLENTY), 2);
    EXPECT_EQ(counts.at(DevCardType::MONOPOLY), 2);
    EXPECT_EQ(counts.size(), 5U);
}

TEST(DevCardDeckTests, EveryDrawRemovesOneCard)
{
    DevCardDeck deck(1);
    EXPECT_TRUE(deck.Draw().has_value());
    EXPECT_EQ(deck.Remaining(), 24);
    EXPECT_TRUE(deck.Draw().has_value());
    EXPECT_EQ(deck.Remaining(), 23);
}

TEST(DevCardDeckTests, DrawingFromAnEmptyDeckGivesNothing)
{
    DevCardDeck deck(1);
    for (int i = 0; i < DevCardDeck::TOTAL_CARDS; ++i)
        EXPECT_TRUE(deck.Draw().has_value());
    EXPECT_EQ(deck.Remaining(), 0);
    EXPECT_FALSE(deck.Draw().has_value());
    EXPECT_EQ(deck.Remaining(), 0);
}

TEST(DevCardDeckTests, SameSeedGivesTheSameOrder)
{
    DevCardDeck first(777);
    DevCardDeck second(777);
    EXPECT_EQ(DrawAll(first), DrawAll(second));
}

TEST(DevCardDeckTests, DifferentSeedsGiveDifferentOrders)
{
    DevCardDeck first(1);
    DevCardDeck second(2);
    EXPECT_NE(DrawAll(first), DrawAll(second));
}

TEST(DevCardDeckTests, ADeckWithGivenCardsDrawsThemInThatOrder)
{
    DevCardDeck deck(std::vector<DevCardType>{DevCardType::MONOPOLY, DevCardType::KNIGHT, DevCardType::VICTORY_POINT});
    EXPECT_EQ(deck.Remaining(), 3);
    EXPECT_EQ(deck.Draw(), DevCardType::MONOPOLY);
    EXPECT_EQ(deck.Draw(), DevCardType::KNIGHT);
    EXPECT_EQ(deck.Remaining(), 1);
    EXPECT_EQ(deck.Draw(), DevCardType::VICTORY_POINT);
    EXPECT_FALSE(deck.Draw().has_value());
}

TEST(DevCardDeckTests, AnEmptyDeckGivesNothing)
{
    DevCardDeck deck(std::vector<DevCardType>{});
    EXPECT_EQ(deck.Remaining(), 0);
    EXPECT_FALSE(deck.Draw().has_value());
}
