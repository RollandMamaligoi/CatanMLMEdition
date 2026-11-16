#include "economy/Bank.h"
#include "economy/ResourceOps.h"
#include "economy/TradeRules.h"
#include "players/Player.h"

#include <array>
#include <gtest/gtest.h>
#include <vector>

using namespace CatanGame;

namespace
{

Player MakePlayerHolding(PlayerId id, const ResourceBundle& hand, Bank& bank)
{
    Player player(id);
    bank.Withdraw(hand);
    player.AddResources(hand);
    return player;
}
} // namespace

#pragma region Rates

TEST(TradeRulesTests, WithoutAHarborTheRateIsFourToOne)
{
    for (const ResourceType type : ALL_RESOURCE_TYPES)
        EXPECT_EQ(TradeRules::BankRate({}, type), TradeRules::BANK_RATE);
}

TEST(TradeRulesTests, AGenericHarborMakesItThreeToOneForEveryResource)
{
    const std::array ports = {PortType::GENERIC};
    for (const ResourceType type : ALL_RESOURCE_TYPES)
        EXPECT_EQ(TradeRules::BankRate(ports, type), TradeRules::GENERIC_PORT_RATE);
}

TEST(TradeRulesTests, ASpecificHarborMakesItTwoToOneOnlyForItsResource)
{
    const std::array ports = {PortType::WHEAT};
    EXPECT_EQ(TradeRules::BankRate(ports, ResourceType::WHEAT), TradeRules::SPECIFIC_PORT_RATE);
    EXPECT_EQ(TradeRules::BankRate(ports, ResourceType::WOOD), TradeRules::BANK_RATE);
}

TEST(TradeRulesTests, EachSpecificHarborMatchesItsOwnResource)
{
    EXPECT_EQ(TradeRules::BankRate(std::array{PortType::WOOD}, ResourceType::WOOD), 2);
    EXPECT_EQ(TradeRules::BankRate(std::array{PortType::BRICK}, ResourceType::BRICK), 2);
    EXPECT_EQ(TradeRules::BankRate(std::array{PortType::SHEEP}, ResourceType::SHEEP), 2);
    EXPECT_EQ(TradeRules::BankRate(std::array{PortType::WHEAT}, ResourceType::WHEAT), 2);
    EXPECT_EQ(TradeRules::BankRate(std::array{PortType::ORE}, ResourceType::ORE), 2);
    EXPECT_EQ(TradeRules::BankRate(std::array{PortType::ORE}, ResourceType::WOOD), 4);
}

TEST(TradeRulesTests, TheBestHarborWins)
{
    const std::array ports = {PortType::GENERIC, PortType::ORE, PortType::WOOD};
    EXPECT_EQ(TradeRules::BankRate(ports, ResourceType::ORE), 2);
    EXPECT_EQ(TradeRules::BankRate(ports, ResourceType::SHEEP), 3);
}

#pragma endregion

#pragma region Trading with the bank

TEST(TradeRulesTests, BankTradeSwapsRateCardsForOne)
{
    Bank bank;
    Player player = MakePlayerHolding(PlayerId{1}, {.wood = 4}, bank);

    ASSERT_TRUE(TradeRules::TradeWithBank(player, bank, ResourceType::WOOD, ResourceType::ORE, 4));

    EXPECT_EQ(player.Hand(), (ResourceBundle{.ore = 1}));
    EXPECT_EQ(bank.Available(ResourceType::WOOD), Bank::INITIAL_STOCK_PER_RESOURCE);
    EXPECT_EQ(bank.Available(ResourceType::ORE), Bank::INITIAL_STOCK_PER_RESOURCE - 1);
}

TEST(TradeRulesTests, BankTradeAtAHarborRateTakesFewerCards)
{
    Bank bank;
    Player player = MakePlayerHolding(PlayerId{1}, {.sheep = 3, .wheat = 1}, bank);

    ASSERT_TRUE(TradeRules::TradeWithBank(player, bank, ResourceType::SHEEP, ResourceType::BRICK, 3));

    EXPECT_EQ(player.Hand(), (ResourceBundle{.brick = 1, .wheat = 1}));
}

TEST(TradeRulesTests, BankTradeFailsWithoutEnoughCards)
{
    Bank bank;
    Player player = MakePlayerHolding(PlayerId{1}, {.wood = 3}, bank);

    EXPECT_FALSE(TradeRules::TradeWithBank(player, bank, ResourceType::WOOD, ResourceType::ORE, 4));
    EXPECT_EQ(player.Hand(), (ResourceBundle{.wood = 3}));
    EXPECT_EQ(bank.Available(ResourceType::ORE), Bank::INITIAL_STOCK_PER_RESOURCE);
}

TEST(TradeRulesTests, BankTradeFailsWhenTheBankHasNoCardToGive)
{
    Bank bank;
    bank.Withdraw({.ore = Bank::INITIAL_STOCK_PER_RESOURCE});
    Player player = MakePlayerHolding(PlayerId{1}, {.wood = 4}, bank);

    EXPECT_FALSE(TradeRules::TradeWithBank(player, bank, ResourceType::WOOD, ResourceType::ORE, 4));
    EXPECT_EQ(player.Hand(), (ResourceBundle{.wood = 4}));
    EXPECT_EQ(bank.Available(ResourceType::WOOD), Bank::INITIAL_STOCK_PER_RESOURCE - 4);
}

TEST(TradeRulesTests, BankTradeRefusesTheSameResourceAndBadRates)
{
    Bank bank;
    Player player = MakePlayerHolding(PlayerId{1}, {.wood = 4}, bank);

    EXPECT_FALSE(TradeRules::TradeWithBank(player, bank, ResourceType::WOOD, ResourceType::WOOD, 4));
    EXPECT_FALSE(TradeRules::TradeWithBank(player, bank, ResourceType::WOOD, ResourceType::ORE, 0));
    EXPECT_FALSE(TradeRules::TradeWithBank(player, bank, ResourceType::WOOD, ResourceType::ORE, -2));
    EXPECT_EQ(player.Hand(), (ResourceBundle{.wood = 4}));
}

#pragma endregion

#pragma region Trading between players

TEST(TradeRulesTests, PlayersSwapTheOfferedCards)
{
    Bank bank;
    Player anna = MakePlayerHolding(PlayerId{1}, {.wood = 2, .brick = 1}, bank);
    Player ben = MakePlayerHolding(PlayerId{2}, {.wheat = 2, .ore = 1}, bank);

    ASSERT_TRUE(TradeRules::TradeBetweenPlayers(anna, ben, {.wood = 2}, {.wheat = 1}));

    EXPECT_EQ(anna.Hand(), (ResourceBundle{.brick = 1, .wheat = 1}));
    EXPECT_EQ(ben.Hand(), (ResourceBundle{.wood = 2, .wheat = 1, .ore = 1}));
}

TEST(TradeRulesTests, ATradeNeverChangesTheBank)
{
    Bank bank;
    Player anna = MakePlayerHolding(PlayerId{1}, {.wood = 1}, bank);
    Player ben = MakePlayerHolding(PlayerId{2}, {.ore = 1}, bank);
    const ResourceBundle before = bank.Stock();

    ASSERT_TRUE(TradeRules::TradeBetweenPlayers(anna, ben, {.wood = 1}, {.ore = 1}));

    EXPECT_EQ(bank.Stock(), before);
}

TEST(TradeRulesTests, TradeFailsIfEitherPlayerLacksTheCards)
{
    Bank bank;
    Player anna = MakePlayerHolding(PlayerId{1}, {.wood = 1}, bank);
    Player ben = MakePlayerHolding(PlayerId{2}, {.ore = 1}, bank);

    EXPECT_FALSE(TradeRules::TradeBetweenPlayers(anna, ben, {.wood = 2}, {.ore = 1}));
    EXPECT_FALSE(TradeRules::TradeBetweenPlayers(anna, ben, {.wood = 1}, {.ore = 2}));
    EXPECT_EQ(anna.Hand(), (ResourceBundle{.wood = 1}));
    EXPECT_EQ(ben.Hand(), (ResourceBundle{.ore = 1}));
}

TEST(TradeRulesTests, GiftsAreNotTrades)
{
    Bank bank;
    Player anna = MakePlayerHolding(PlayerId{1}, {.wood = 1}, bank);
    Player ben = MakePlayerHolding(PlayerId{2}, {.ore = 1}, bank);

    EXPECT_FALSE(TradeRules::TradeBetweenPlayers(anna, ben, {.wood = 1}, {}));
    EXPECT_FALSE(TradeRules::TradeBetweenPlayers(anna, ben, {}, {.ore = 1}));
    EXPECT_FALSE(TradeRules::TradeBetweenPlayers(anna, ben, {}, {}));
}

TEST(TradeRulesTests, NegativeAmountsAreRefused)
{
    Bank bank;
    Player anna = MakePlayerHolding(PlayerId{1}, {.wood = 2}, bank);
    Player ben = MakePlayerHolding(PlayerId{2}, {.ore = 2}, bank);

    EXPECT_FALSE(TradeRules::TradeBetweenPlayers(anna, ben, {.wood = 3, .brick = -1}, {.ore = 1}));
    EXPECT_FALSE(TradeRules::TradeBetweenPlayers(anna, ben, {.wood = 1}, {.sheep = -1, .ore = 3}));
    EXPECT_EQ(anna.Hand(), (ResourceBundle{.wood = 2}));
    EXPECT_EQ(ben.Hand(), (ResourceBundle{.ore = 2}));
}

TEST(TradeRulesTests, APlayerCannotTradeWithThemselves)
{
    Bank bank;
    Player anna = MakePlayerHolding(PlayerId{1}, {.wood = 1, .ore = 1}, bank);

    EXPECT_FALSE(TradeRules::TradeBetweenPlayers(anna, anna, {.wood = 1}, {.ore = 1}));
    EXPECT_EQ(anna.Hand(), (ResourceBundle{.wood = 1, .ore = 1}));
}

#pragma endregion
