#pragma once
#include "api/structs/ResourceBundle.h"
#include "api/IDice.h"
#include "api/structs/EdgeId.h"
#include "api/structs/HexId.h"
#include "api/structs/PlayerId.h"
#include "api/structs/VertexId.h"
#include "api/enums/BuildingType.h"
#include "api/enums/DevCardType.h"
#include "api/enums/GamePhase.h"
#include "api/enums/ResourceType.h"
#include "api/structs/TradeOffer.h"

namespace CatanGame {
    class IGameObserver {
    public:
        virtual ~IGameObserver() = default;
        virtual void OnBuildingBuilt(PlayerId playerId, BuildingType type, const VertexId& vertex) = 0;
        virtual void OnRoadBuilt(PlayerId playerId, const EdgeId& edge) = 0;
        virtual void OnRobberMoved(PlayerId playerId, const HexId& hex) = 0;
        virtual void OnStolenFrom(PlayerId playerId, PlayerId stealFrom, ResourceType resource) = 0;
        virtual void OnCardsDiscarded(PlayerId playerId, const ResourceBundle& discarded) = 0;
        virtual void OnDiceRolled(PlayerId playerId, DiceRoll rolled) = 0;
        virtual void OnTurnChanged(PlayerId newPlayerId) = 0;
        virtual void OnDevCardDrawn(PlayerId playerId, DevCardType type) = 0;
        virtual void OnDevCardPlayed(PlayerId playerId, DevCardType type) = 0;
        virtual void OnResourceDistributed(PlayerId playerId, const ResourceBundle& received) = 0;
        virtual void OnTradeProposed(const TradeOffer& offer) = 0;
        virtual void OnTradeCompleted(const TradeOffer& offer) = 0;
        virtual void OnTradeRejected(const TradeOffer& offer, const std::vector<PlayerId>& remainingPlayers) = 0;
        virtual void OnLongestRoadChanged(PlayerId playerId) = 0;
        virtual void OnLargestArmyChanged(PlayerId playerId) = 0;
        virtual void OnGameWon(PlayerId playerId) = 0;
        virtual void OnPhaseChanged(GamePhase phase) = 0;
    };
}
