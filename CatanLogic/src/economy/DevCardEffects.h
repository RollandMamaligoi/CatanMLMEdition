#pragma once
#include "api/enums/ResourceType.h"
#include "api/structs/PlayerId.h"
#include "economy/Bank.h"
#include "players/Player.h"

#include <span>

// What the resource-moving development cards do. Knight and Road Building also need the board
// (robber, roads), so Game handles those; a played knight is already counted by Player::PlayDevCard.
namespace CatanGame::DevCardEffects
{
// Year of Plenty (printed "Invention"): the player takes two resource cards of their choice from the bank,
// the same resource twice is allowed. Returns false and changes nothing if the bank cannot pay both cards.
bool ApplyYearOfPlenty(Player& player, Bank& bank, ResourceType first, ResourceType second);

// Monopoly: every other player gives the beneficiary all their cards of `type`.
// Returns how many cards moved. Returns 0 and changes nothing if no player has the beneficiary's id.
int ApplyMonopoly(std::span<Player> players, PlayerId beneficiary, ResourceType type);
} // namespace CatanGame::DevCardEffects
