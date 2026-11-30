#include "economy/ResourceDistribution.h"

#include "economy/ResourceOps.h"

#include <algorithm>

namespace CatanGame::ResourceDistribution
{
namespace
{
struct Demand
{
    PlayerId player;
    int amount;
};

// How many cards of `type` each player is owed in total (a player can have several claims).
std::vector<Demand> DemandsFor(const std::vector<ResourceClaim>& claims, ResourceType type)
{
    std::vector<Demand> demands;
    for (const ResourceClaim& claim : claims)
    {
        if (claim.type != type || claim.amount <= 0)
            continue;
        const auto existing = std::ranges::find(demands, claim.player, &Demand::player);
        if (existing == demands.end())
            demands.push_back({claim.player, claim.amount});
        else
            existing->amount += claim.amount;
    }
    return demands;
}

int TotalOf(const std::vector<Demand>& demands)
{
    int total = 0;
    for (const Demand& demand : demands)
        total += demand.amount;
    return total;
}

void Grant(std::vector<Payout>& payouts, PlayerId player, ResourceType type, int amount)
{
    if (amount <= 0)
        return;
    auto entry = std::ranges::find(payouts, player, &Payout::player);
    if (entry == payouts.end())
    {
        payouts.push_back({player, ResourceBundle{}});
        entry = payouts.end() - 1;
    }
    entry->cards = ResourceOps::Add(entry->cards, ResourceOps::Single(type, amount));
}
} // namespace

std::vector<Payout> Plan(const Bank& bank, const std::vector<ResourceClaim>& claims)
{
    std::vector<Payout> payouts;
    for (const ResourceType type : ALL_RESOURCE_TYPES)
    {
        const std::vector<Demand> demands = DemandsFor(claims, type);
        const int available = bank.Available(type);
        if (TotalOf(demands) <= available)
        {
            for (const Demand& demand : demands)
                Grant(payouts, demand.player, type, demand.amount);
        }
        else if (demands.size() == 1)
        {
            Grant(payouts, demands.front().player, type, available);
        }
        // Otherwise several players are owed more than the bank holds: nobody gets this resource.
    }
    return payouts;
}

std::vector<Payout> Distribute(Bank& bank, std::span<Player> players, const std::vector<ResourceClaim>& claims)
{
    std::vector<Payout> paidOut;
    for (const Payout& payout : Plan(bank, claims))
    {
        const auto receiver =
            std::ranges::find_if(players, [&](const Player& player) { return player.Id() == payout.player; });
        if (receiver == players.end() || !bank.Withdraw(payout.cards))
            continue;
        receiver->AddResources(payout.cards);
        paidOut.push_back(payout);
    }
    return paidOut;
}
} // namespace CatanGame::ResourceDistribution
