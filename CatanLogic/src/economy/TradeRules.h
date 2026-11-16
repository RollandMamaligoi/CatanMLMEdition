#pragma once
#include "api/enums/PortType.h"
#include "api/enums/ResourceType.h"
#include "api/structs/ResourceBundle.h"
#include "economy/Bank.h"
#include "players/Player.h"

#include <span>

namespace CatanGame
{
// Trading, from the cards' point of view only: who can pay what, and the move of the cards.
// Whose turn it is, which phase the game is in and whether the other player agreed is Game's business.
namespace TradeRules
{
inline constexpr int BANK_RATE = 4;          // no harbor: 4 cards for 1
inline constexpr int GENERIC_PORT_RATE = 3;  // 3:1 harbor
inline constexpr int SPECIFIC_PORT_RATE = 2; // 2:1 harbor of the resource being given

// The best rate a player gets for giving `give`, from the harbors their buildings touch
// (IBoard::GetPortsOfPlayer gives exactly this list).
int BankRate(std::span<const PortType> ports, ResourceType give);

// The player gives `rate` cards of `give` and takes 1 card of `receive` from the bank.
// Returns false and changes nothing if the two resources are the same, the rate is not positive,
// the player does not hold the cards or the bank has no card of `receive` left.
bool TradeWithBank(Player& player, Bank& bank, ResourceType give, ResourceType receive, int rate);

// Two players swap cards: `fromFirst` goes to the second player, `fromSecond` to the first.
// Returns false and changes nothing if it is the same player, either side is empty (no gifts), either bundle has
// a negative entry, or either player does not hold what they offer.
bool TradeBetweenPlayers(Player& first, Player& second, const ResourceBundle& fromFirst,
                         const ResourceBundle& fromSecond);
} // namespace TradeRules
} // namespace CatanGame
