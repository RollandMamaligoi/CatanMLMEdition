#pragma once

#include "api/observers/IGameObserver.h"

#include <gmock/gmock.h>

#include <vector>

namespace CatanGame
{

class MockGameObserver : public IGameObserver
{
  public:
    MOCK_METHOD(void, OnBuildingBuilt, (PlayerId playerId, BuildingType type, const VertexId& vertex), (override));
    MOCK_METHOD(void, OnRoadBuilt, (PlayerId playerId, const EdgeId& edge), (override));
    MOCK_METHOD(void, OnRobberMoved, (PlayerId playerId, const HexId& hex), (override));
    MOCK_METHOD(void, OnStolenFrom, (PlayerId playerId, PlayerId stealFrom, ResourceType resource), (override));
    MOCK_METHOD(void, OnCardsDiscarded, (PlayerId playerId, const ResourceBundle& discarded), (override));
    MOCK_METHOD(void, OnDiceRolled, (PlayerId playerId, DiceRoll rolled), (override));
    MOCK_METHOD(void, OnTurnChanged, (PlayerId newPlayerId), (override));
    MOCK_METHOD(void, OnDevCardDrawn, (PlayerId playerId, DevCardType type), (override));
    MOCK_METHOD(void, OnDevCardPlayed, (PlayerId playerId, DevCardType type), (override));
    MOCK_METHOD(void, OnResourceDistributed, (PlayerId playerId, const ResourceBundle& received), (override));
    MOCK_METHOD(void, OnTradeProposed, (const TradeOffer& offer), (override));
    MOCK_METHOD(void, OnTradeCompleted, (const TradeOffer& offer), (override));
    MOCK_METHOD(void, OnTradeRejected, (const TradeOffer& offer, const std::vector<PlayerId>& remainingPlayers),
                (override));
    MOCK_METHOD(void, OnLongestRoadChanged, (PlayerId playerId), (override));
    MOCK_METHOD(void, OnLargestArmyChanged, (PlayerId playerId), (override));
    MOCK_METHOD(void, OnGameWon, (PlayerId playerId), (override));
    MOCK_METHOD(void, OnPhaseChanged, (GamePhase phase), (override));
};

} // namespace CatanGame
