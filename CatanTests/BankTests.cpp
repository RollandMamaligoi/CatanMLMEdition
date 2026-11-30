#include "economy/Bank.h"
#include "economy/ResourceOps.h"

#include <gtest/gtest.h>

using namespace CatanGame;

namespace
{
constexpr int FULL_STOCK = 19;
}

TEST(BankTests, StartsWithNineteenCardsOfEveryResource)
{
    const Bank bank;
    EXPECT_EQ(Bank::INITIAL_STOCK_PER_RESOURCE, FULL_STOCK);
    for (const ResourceType type : ALL_RESOURCE_TYPES)
        EXPECT_EQ(bank.Available(type), FULL_STOCK) << ToString(type);
    EXPECT_EQ(ResourceOps::Total(bank.Stock()), 5 * FULL_STOCK);
}

TEST(BankTests, CanPayAnAmountUpToTheWholeStock)
{
    const Bank bank;
    EXPECT_TRUE(bank.CanPay(ResourceBundle{}));
    EXPECT_TRUE(bank.CanPay(ResourceBundle{1, 2, 3, 4, 5}));
    EXPECT_TRUE(bank.CanPay(ResourceBundle{FULL_STOCK, FULL_STOCK, FULL_STOCK, FULL_STOCK, FULL_STOCK}));
}

TEST(BankTests, CannotPayOneCardMoreThanTheStockOfAnyResource)
{
    const Bank bank;
    for (const ResourceType type : ALL_RESOURCE_TYPES)
        EXPECT_FALSE(bank.CanPay(ResourceOps::Single(type, FULL_STOCK + 1))) << ToString(type);
}

TEST(BankTests, CannotPayWhenOnlyOneResourceOfTheAmountIsShort)
{
    const Bank bank;
    EXPECT_FALSE(bank.CanPay(ResourceBundle{1, 1, 1, 1, FULL_STOCK + 1}));
}

TEST(BankTests, WithdrawTakesExactlyTheRequestedCards)
{
    Bank bank;
    EXPECT_TRUE(bank.Withdraw(ResourceBundle{1, 2, 3, 4, 5}));
    EXPECT_EQ(bank.Stock(), (ResourceBundle{18, 17, 16, 15, 14}));
}

TEST(BankTests, WithdrawFailsAndChangesNothingWhenOneResourceIsShort)
{
    Bank bank;
    // Wood and brick are available, ore is not: no card may leave the supply.
    EXPECT_FALSE(bank.Withdraw(ResourceBundle{5, 5, 0, 0, FULL_STOCK + 1}));
    EXPECT_EQ(bank.Stock(), (ResourceBundle{FULL_STOCK, FULL_STOCK, FULL_STOCK, FULL_STOCK, FULL_STOCK}));
}

TEST(BankTests, WithdrawingTheWholeStockEmptiesTheSupply)
{
    Bank bank;
    EXPECT_TRUE(bank.Withdraw(ResourceBundle{FULL_STOCK, FULL_STOCK, FULL_STOCK, FULL_STOCK, FULL_STOCK}));
    EXPECT_TRUE(ResourceOps::IsEmpty(bank.Stock()));
    for (const ResourceType type : ALL_RESOURCE_TYPES)
        EXPECT_FALSE(bank.CanPay(ResourceOps::Single(type))) << ToString(type);
}

TEST(BankTests, DepositAddsTheCardsBackToTheSupply)
{
    Bank bank;
    ASSERT_TRUE(bank.Withdraw(ResourceBundle{4, 0, 0, 0, 2}));
    EXPECT_TRUE(bank.Deposit(ResourceBundle{1, 0, 0, 0, 2}));
    EXPECT_EQ(bank.Stock(), (ResourceBundle{16, FULL_STOCK, FULL_STOCK, FULL_STOCK, FULL_STOCK}));
}

TEST(BankTests, WithdrawThenDepositOfTheSameAmountRestoresTheStock)
{
    Bank bank;
    const ResourceBundle amount{3, 1, 4, 1, 5};
    ASSERT_TRUE(bank.Withdraw(amount));
    ASSERT_TRUE(bank.Deposit(amount));
    EXPECT_EQ(bank.Stock(), (ResourceBundle{FULL_STOCK, FULL_STOCK, FULL_STOCK, FULL_STOCK, FULL_STOCK}));
}

TEST(BankTests, NegativeAmountsAreRejectedEverywhere)
{
    Bank bank;
    const ResourceBundle negative = ResourceOps::Single(ResourceType::SHEEP, -2);
    EXPECT_FALSE(bank.CanPay(negative));
    EXPECT_FALSE(bank.Withdraw(negative));
    EXPECT_FALSE(bank.Deposit(negative));
    EXPECT_EQ(bank.Available(ResourceType::SHEEP), FULL_STOCK);
}
