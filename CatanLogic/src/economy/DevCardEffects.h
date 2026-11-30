#pragma once
#include "api/enums/ActionResult.h"
#include "api/enums/ResourceType.h"
#include "api/structs/EdgeId.h"
#include "api/structs/PlayerId.h"
#include "board/Board.h"
#include "economy/Bank.h"
#include "players/Player.h"

#include <optional>
#include <span>

// What the development cards do to cards and roads. Game calls the effect first and, only if it worked, marks the
// card as played with Player::PlayDevCard, so a refused effect never wastes the card.
// Knight is not here: it moves the robber and steals, which Game drives; Player::PlayDevCard already counts it.
namespace CatanGame::DevCardEffects
{
// Year of Plenty (printed "Invention"): the player takes two resource cards of their choice from the bank,
// the same resource twice is allowed. Returns false and changes nothing if the bank cannot pay both cards.
bool ApplyYearOfPlenty(Player& player, Bank& bank, ResourceType first, ResourceType second);

// Monopoly: every other player gives the beneficiary all their cards of `type`.
// Returns how many cards moved. Returns 0 and changes nothing if no player has the beneficiary's id.
int ApplyMonopoly(std::span<Player> players, PlayerId beneficiary, ResourceType type);
// Road Building: the player places two roads for free, as if they had just built them, so the second road may
// connect through the first. Nothing is paid, only the road pieces are used.
// With a single road piece left the player places only that one: pass no `second`.
// Everything or nothing: on any answer other than OK neither the board nor the player changed.
// OK, or the first problem found: NO_PIECES_LEFT (no road piece for what was asked),
// INVALID_POSITION (`second` missing while two roads can be placed), or the board's own answer for an edge
// (INVALID_POSITION, POSITION_OCCUPIED, NOT_CONNECTED).
ActionResult ApplyRoadBuilding(Player& player, Board& board, EdgeId first, std::optional<EdgeId> second);
} // namespace CatanGame::DevCardEffects
