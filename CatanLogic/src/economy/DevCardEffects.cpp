#include "economy/DevCardEffects.h"

#include "economy/ResourceOps.h"

#include <algorithm>

namespace CatanGame::DevCardEffects
{
bool ApplyYearOfPlenty(Player& player, Bank& bank, ResourceType first, ResourceType second)
{
    const ResourceBundle requested = ResourceOps::Add(ResourceOps::Single(first), ResourceOps::Single(second));
    if (!bank.Withdraw(requested))
        return false;
    player.AddResources(requested);
    return true;
}

int ApplyMonopoly(std::span<Player> players, PlayerId beneficiary, ResourceType type)
{
    const auto receiver =
        std::ranges::find_if(players, [&](const Player& player) { return player.Id() == beneficiary; });
    if (receiver == players.end())
        return 0;

    int cardsTaken = 0;
    for (Player& other : players)
    {
        if (other.Id() == beneficiary)
            continue;
        const int cards = ResourceOps::Get(other.Hand(), type);
        if (cards > 0 && other.RemoveResources(ResourceOps::Single(type, cards)))
            cardsTaken += cards;
    }
    receiver->AddResources(ResourceOps::Single(type, cardsTaken));
    return cardsTaken;
}
} // namespace CatanGame::DevCardEffects
