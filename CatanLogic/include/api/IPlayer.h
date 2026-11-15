#pragma once
#include "api/enums/DevCardType.h"
#include "api/structs/PlayerId.h"
#include "api/structs/ResourceBundle.h"

namespace CatanGame
{
// Read-only view of one player, for the UI and for anyone else outside the logic.
// Nothing here changes the game: only Game, through the rules, can change a player.
class IPlayer
{
  public:
    virtual ~IPlayer() = default;

    virtual PlayerId Id() const = 0;

    // The resource cards in the player's hand.
    virtual const ResourceBundle& Hand() const = 0;
    virtual int HandSize() const = 0;

    // Pieces still in the player's supply (not yet on the board).
    virtual int RoadsLeft() const = 0;
    virtual int SettlementsLeft() const = 0;
    virtual int CitiesLeft() const = 0;

    // All development cards of that type the player holds, including the ones bought this turn.
    virtual int DevCardCount(DevCardType type) const = 0;
    virtual int KnightsPlayed() const = 0;
};
} // namespace CatanGame
