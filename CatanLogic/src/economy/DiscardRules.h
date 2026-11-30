#pragma once
#include "api/structs/ResourceBundle.h"
#include "economy/Bank.h"
#include "players/Player.h"

// What happens to a hand when a 7 is rolled: whoever holds more than 7 resource cards gives half of them
// (rounded down) back to the bank. Development cards are not part of the hand.
namespace CatanGame::DiscardRules
{
inline constexpr int HAND_LIMIT = 7;

// 0 up to the limit, otherwise half of the hand rounded down (8 -> 4, 9 -> 4, 10 -> 5).
constexpr int CardsToDiscard(int handSize)
{
    return handSize > HAND_LIMIT ? handSize / 2 : 0;
}

bool MustDiscard(const Player& player);

// True if the player must discard and `cards` is exactly the right number of cards, all of them in the hand.
bool IsValidDiscard(const Player& player, const ResourceBundle& cards);

// Moves the cards from the player's hand to the bank. Returns false and changes nothing if !IsValidDiscard.
bool Discard(Player& player, Bank& bank, const ResourceBundle& cards);
} // namespace CatanGame::DiscardRules
