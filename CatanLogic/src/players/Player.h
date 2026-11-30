#pragma once
#include "api/IPlayer.h"
#include "api/enums/DevCardType.h"
#include "api/structs/PlayerId.h"
#include "api/structs/ResourceBundle.h"
#include "economy/Bank.h"

#include <map>

namespace CatanGame
{
// Everything one player owns: resource cards, pieces still in their supply and development cards.
// It knows nothing about the board or the turn order, so Game decides when each call is allowed.
class Player : public IPlayer
{
  public:
    static constexpr int ROADS_PER_PLAYER = 15;
    static constexpr int SETTLEMENTS_PER_PLAYER = 5;
    static constexpr int CITIES_PER_PLAYER = 4;

    explicit Player(PlayerId id);

    PlayerId Id() const override;

#pragma region Resource cards
    const ResourceBundle& Hand() const override;
    int HandSize() const override;
    bool CanAfford(const ResourceBundle& cost) const;

    // Both return false and change nothing if `cards` has a negative entry. RemoveResources also returns false
    // if the hand does not hold every card (partial removals never happen).
    bool AddResources(const ResourceBundle& cards);
    bool RemoveResources(const ResourceBundle& cards);

    // Pays a cost: the cards leave the hand and go back to the bank, in one step.
    // Returns false and changes nothing if the player cannot afford it, or if `cost` has a negative entry.
    bool Pay(Bank& bank, const ResourceBundle& cost);
#pragma endregion

#pragma region Pieces
    int RoadsLeft() const override;
    int SettlementsLeft() const override;
    int CitiesLeft() const override;

    // Each returns false and changes nothing if the supply of that piece is empty.
    bool TakeRoad();
    bool TakeSettlement();

    // A city replaces a settlement: the city comes from the supply and the settlement goes back to it.
    // Returns false if there is no city left or no settlement of this player on the board.
    bool UpgradeToCity();

    // 1 point per settlement and 2 per city on the board. Titles and victory point cards are counted elsewhere.
    int BuildingVictoryPoints() const;
#pragma endregion

#pragma region Development cards
    // A card bought this turn cannot be played until the player's next StartTurn.
    void AddDevCard(DevCardType type);

    // All cards of that type, including the ones bought this turn.
    int DevCardCount(DevCardType type) const override;

    // False for victory point cards (they are never played), for cards bought this turn, and after
    // another card was already played this turn.
    bool CanPlayDevCard(DevCardType type) const;

    // Discards the card and counts a played knight. Returns false and changes nothing if !CanPlayDevCard(type).
    bool PlayDevCard(DevCardType type);

    int KnightsPlayed() const override;

    // Call when this player's turn begins: cards bought earlier become playable and the one-card limit resets.
    void StartTurn();
#pragma endregion

  private:
    PlayerId m_id;
    ResourceBundle m_hand;
    int m_roadsLeft = ROADS_PER_PLAYER;
    int m_settlementsLeft = SETTLEMENTS_PER_PLAYER;
    int m_citiesLeft = CITIES_PER_PLAYER;
    std::map<DevCardType, int> m_devCards;
    std::map<DevCardType, int> m_devCardsBoughtThisTurn;
    int m_knightsPlayed = 0;
    bool m_playedDevCardThisTurn = false;
};
} // namespace CatanGame
