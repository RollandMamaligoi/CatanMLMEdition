#include "economy/DiscardRules.h"

#include "economy/ResourceOps.h"

namespace CatanGame::DiscardRules
{
bool MustDiscard(const Player& player)
{
    return CardsToDiscard(player.HandSize()) > 0;
}

bool IsValidDiscard(const Player& player, const ResourceBundle& cards)
{
    return MustDiscard(player) && !ResourceOps::HasNegative(cards) &&
           ResourceOps::Total(cards) == CardsToDiscard(player.HandSize()) && player.CanAfford(cards);
}

bool Discard(Player& player, Bank& bank, const ResourceBundle& cards)
{
    if (!IsValidDiscard(player, cards))
        return false;
    player.RemoveResources(cards);
    bank.Deposit(cards);
    return true;
}
} // namespace CatanGame::DiscardRules
