#include "Dice.h"
#include "mocks/MockDice.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using namespace CatanGame;
using ::testing::Return;

TEST(DiceTests, RollIsAlwaysBetweenTwoAndTwelve)
{
    Dice dice(42);
    for (int i = 0; i < 1000; ++i)
    {
        const DiceRoll roll = dice.Roll();
        EXPECT_GE(roll.first, 1);
        EXPECT_LE(roll.first, 6);
        EXPECT_GE(roll.second, 1);
        EXPECT_LE(roll.second, 6);
    }
}

TEST(DiceTests, SameSeedGivesSameSequence)
{
    Dice a(123);
    Dice b(123);
    for (int i = 0; i < 50; ++i)
    {
        const DiceRoll ra = a.Roll();
        const DiceRoll rb = b.Roll();
        EXPECT_EQ(ra.first, rb.first);
        EXPECT_EQ(ra.second, rb.second);
    }
}

TEST(DiceTests, MockDiceReturnsInjectedValues)
{
    MockDice dice;
    EXPECT_CALL(dice, Roll()).WillOnce(Return(DiceRoll{3, 4})).WillOnce(Return(DiceRoll{6, 6}));

    IDice& asInterface = dice;
    EXPECT_EQ(asInterface.Roll().Total(), 7);
    EXPECT_EQ(asInterface.Roll().Total(), 12);
}
