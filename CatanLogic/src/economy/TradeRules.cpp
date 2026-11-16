#include "economy/TradeRules.h"

#include "economy/ResourceOps.h"

#include <algorithm>

namespace CatanGame::TradeRules
{
namespace
{
// The harbor that trades `resource` at 2:1.
constexpr PortType SpecificPortOf(ResourceType resource)
{
    switch (resource)
    {
    case ResourceType::WOOD:
        return PortType::WOOD;
    case ResourceType::BRICK:
        return PortType::BRICK;
    case ResourceType::SHEEP:
        return PortType::SHEEP;
    case ResourceType::WHEAT:
        return PortType::WHEAT;
    case ResourceType::ORE:
        return PortType::ORE;
    }
    return PortType::GENERIC;
}
} // namespace

int BankRate(std::span<const PortType> ports, ResourceType give)
{
    const auto has = [&](PortType port) { return std::ranges::find(ports, port) != ports.end(); };
    if (has(SpecificPortOf(give)))
        return SPECIFIC_PORT_RATE;
    if (has(PortType::GENERIC))
        return GENERIC_PORT_RATE;
    return BANK_RATE;
}

bool TradeWithBank(Player& player, Bank& bank, ResourceType give, ResourceType receive, int rate)
{
    if (give == receive || rate <= 0)
        return false;

    const ResourceBundle payment = ResourceOps::Single(give, rate);
    const ResourceBundle card = ResourceOps::Single(receive);
    if (!player.CanAfford(payment) || !bank.CanPay(card))
        return false;

    player.Pay(bank, payment);
    bank.Withdraw(card);
    player.AddResources(card);
    return true;
}

bool TradeBetweenPlayers(Player& first, Player& second, const ResourceBundle& fromFirst,
                         const ResourceBundle& fromSecond)
{
    if (first.Id() == second.Id())
        return false;
    if (ResourceOps::HasNegative(fromFirst) || ResourceOps::HasNegative(fromSecond))
        return false;
    if (ResourceOps::IsEmpty(fromFirst) || ResourceOps::IsEmpty(fromSecond))
        return false;
    if (!first.CanAfford(fromFirst) || !second.CanAfford(fromSecond))
        return false;

    first.RemoveResources(fromFirst);
    second.RemoveResources(fromSecond);
    first.AddResources(fromSecond);
    second.AddResources(fromFirst);
    return true;
}
} // namespace CatanGame::TradeRules
