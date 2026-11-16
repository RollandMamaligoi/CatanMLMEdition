#include "economy/Stealing.h"

#include "economy/ResourceOps.h"

#include <algorithm>

namespace CatanGame::Stealing
{
namespace
{
// The card at position `index` when the hand is laid out resource by resource.
ResourceType CardAt(const ResourceBundle& hand, int index)
{
    for (const ResourceType type : ALL_RESOURCE_TYPES)
    {
        index -= ResourceOps::Get(hand, type);
        if (index < 0)
            return type;
    }
    return ALL_RESOURCE_TYPES.back();
}
} // namespace

std::optional<ResourceType> Steal(Player& thief, Player& victim, IRandomSource& random)
{
    if (thief.Id() == victim.Id() || victim.HandSize() == 0)
        return std::nullopt;

    const int handSize = victim.HandSize();
    // A source that breaks its promise (a number outside 0..handSize-1) still never steals a card that is not there.
    const int index = std::clamp(random.NextInt(handSize), 0, handSize - 1);
    const ResourceType stolen = CardAt(victim.Hand(), index);
    const ResourceBundle card = ResourceOps::Single(stolen);

    victim.RemoveResources(card);
    thief.AddResources(card);
    return stolen;
}
} // namespace CatanGame::Stealing
