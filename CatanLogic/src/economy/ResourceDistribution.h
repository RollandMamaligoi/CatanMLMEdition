#pragma once
#include "api/enums/ResourceType.h"
#include "api/structs/PlayerId.h"
#include "api/structs/ResourceBundle.h"
#include "economy/Bank.h"
#include "players/Player.h"

#include <span>
#include <vector>

namespace CatanGame
{
// "This player is owed `amount` cards of `type`": one claim per settlement (1 card) or city (2 cards)
// next to a hex that produced. Game builds the claims from the board, this module only pays them.
struct ResourceClaim
{
    PlayerId player;
    ResourceType type;
    int amount;
};

// What one player actually receives.
struct Payout
{
    PlayerId player;
    ResourceBundle cards;
};

// Pays production claims out of the bank after a dice roll.
// If the bank cannot cover everyone owed a resource, nobody gets that resource. The exception is a single
// player owed it: they get whatever is left. Claims with an amount of 0 or less are ignored.
namespace ResourceDistribution
{
// Works out who gets what without changing anything. Players that receive nothing are not listed.
std::vector<Payout> Plan(const Bank& bank, const std::vector<ResourceClaim>& claims);

// Plans, then moves the cards from the bank to the players. Returns what was paid out.
// A claim for an id that is not among `players` is skipped and the bank keeps those cards.
std::vector<Payout> Distribute(Bank& bank, std::span<Player> players, const std::vector<ResourceClaim>& claims);
} // namespace ResourceDistribution
} // namespace CatanGame
