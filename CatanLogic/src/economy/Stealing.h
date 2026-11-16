#pragma once
#include "api/enums/ResourceType.h"
#include "economy/RandomSource.h"
#include "players/Player.h"

#include <optional>

namespace CatanGame
{
// What happens to the cards when a player is robbed. Who may be robbed (a neighbour of the robber's hex) is
// Game's decision, this only moves one card.
namespace Stealing
{
// The thief takes one card chosen at random from the victim's hand, every card in the hand equally likely.
// Returns the stolen resource, or nothing if the victim has no cards or the two are the same player.
std::optional<ResourceType> Steal(Player& thief, Player& victim, IRandomSource& random);
} // namespace Stealing
} // namespace CatanGame
