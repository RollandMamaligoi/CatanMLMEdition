#include "economy/Bank.h"
#include "economy/RandomSource.h"
#include "economy/Stealing.h"
#include "players/Player.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using namespace CatanGame;
using ::testing::Return;

namespace
{
class MockRandomSource : public IRandomSource
{
  public:
    MOCK_METHOD(int, NextInt, (int bound), (override));
};

Player MakePlayerHolding(PlayerId id, const ResourceBundle& hand)
{
    Player player(id);
    player.AddResources(hand);
    return player;
}
} // namespace

#pragma region Stealing

TEST(StealingTests, TheRandomNumberIsDrawnFromTheWholeHand)
{
    Player thief(PlayerId{1});
    Player victim = MakePlayerHolding(PlayerId{2}, {.wood = 2, .ore = 3});
    MockRandomSource random;

    EXPECT_CALL(random, NextInt(5)).WillOnce(Return(0));

    Stealing::Steal(thief, victim, random);
}

TEST(StealingTests, TheHandIsLaidOutResourceByResource)
{
    // Hand: wood, wood, brick, ore, ore, ore -> positions 0-1 wood, 2 brick, 3-5 ore.
    const ResourceBundle hand{.wood = 2, .brick = 1, .ore = 3};
    const std::vector<std::pair<int, ResourceType>> expected = {{0, ResourceType::WOOD},  {1, ResourceType::WOOD},
                                                                {2, ResourceType::BRICK}, {3, ResourceType::ORE},
                                                                {4, ResourceType::ORE},   {5, ResourceType::ORE}};

    for (const auto& [index, resource] : expected)
    {
        Player thief(PlayerId{1});
        Player victim = MakePlayerHolding(PlayerId{2}, hand);
        MockRandomSource random;
        EXPECT_CALL(random, NextInt(6)).WillOnce(Return(index));

        EXPECT_EQ(Stealing::Steal(thief, victim, random), resource) << index;
    }
}

TEST(StealingTests, TheCardMovesFromTheVictimToTheThief)
{
    Player thief = MakePlayerHolding(PlayerId{1}, {.sheep = 1});
    Player victim = MakePlayerHolding(PlayerId{2}, {.wood = 1, .brick = 1});
    MockRandomSource random;
    EXPECT_CALL(random, NextInt(2)).WillOnce(Return(1));

    ASSERT_EQ(Stealing::Steal(thief, victim, random), ResourceType::BRICK);

    EXPECT_EQ(thief.Hand(), (ResourceBundle{.brick = 1, .sheep = 1}));
    EXPECT_EQ(victim.Hand(), (ResourceBundle{.wood = 1}));
}

TEST(StealingTests, ExactlyOneCardMoves)
{
    Player thief(PlayerId{1});
    Player victim = MakePlayerHolding(PlayerId{2}, {.wood = 3, .wheat = 3});
    MockRandomSource random;
    EXPECT_CALL(random, NextInt(6)).WillOnce(Return(4));

    Stealing::Steal(thief, victim, random);

    EXPECT_EQ(thief.HandSize(), 1);
    EXPECT_EQ(victim.HandSize(), 5);
}

TEST(StealingTests, NothingIsStolenFromAnEmptyHand)
{
    Player thief(PlayerId{1});
    Player victim(PlayerId{2});
    MockRandomSource random;
    EXPECT_CALL(random, NextInt(::testing::_)).Times(0);

    EXPECT_EQ(Stealing::Steal(thief, victim, random), std::nullopt);
    EXPECT_EQ(thief.HandSize(), 0);
}

TEST(StealingTests, APlayerCannotStealFromThemselves)
{
    Player player = MakePlayerHolding(PlayerId{1}, {.wood = 2});
    MockRandomSource random;
    EXPECT_CALL(random, NextInt(::testing::_)).Times(0);

    EXPECT_EQ(Stealing::Steal(player, player, random), std::nullopt);
    EXPECT_EQ(player.Hand(), (ResourceBundle{.wood = 2}));
}

TEST(StealingTests, ABadRandomNumberNeverStealsACardThatIsNotThere)
{
    Player thief(PlayerId{1});
    Player victim = MakePlayerHolding(PlayerId{2}, {.wood = 1, .ore = 1});
    MockRandomSource random;
    EXPECT_CALL(random, NextInt(2)).WillOnce(Return(99));
    EXPECT_CALL(random, NextInt(1)).WillOnce(Return(-5));

    EXPECT_EQ(Stealing::Steal(thief, victim, random), ResourceType::ORE);
    EXPECT_EQ(Stealing::Steal(thief, victim, random), ResourceType::WOOD);
    EXPECT_EQ(victim.HandSize(), 0);
}

#pragma endregion

#pragma region The real random source

TEST(StealingTests, TheSameSeedStealsTheSameCards)
{
    const ResourceBundle hand{.wood = 3, .brick = 3, .sheep = 3, .wheat = 3, .ore = 3};
    Player firstThief(PlayerId{1});
    Player secondThief(PlayerId{1});
    Player firstVictim = MakePlayerHolding(PlayerId{2}, hand);
    Player secondVictim = MakePlayerHolding(PlayerId{2}, hand);
    SeededRandomSource firstRandom(42);
    SeededRandomSource secondRandom(42);

    for (int i = 0; i < 10; ++i)
        EXPECT_EQ(Stealing::Steal(firstThief, firstVictim, firstRandom),
                  Stealing::Steal(secondThief, secondVictim, secondRandom));
}

TEST(StealingTests, TheRealSourceStaysInsideTheBound)
{
    SeededRandomSource random(7);
    for (int i = 0; i < 1000; ++i)
    {
        const int value = random.NextInt(5);
        EXPECT_GE(value, 0);
        EXPECT_LT(value, 5);
    }
}

#pragma endregion
