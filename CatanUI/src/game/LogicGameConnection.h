#pragma once

#include "game/IGameConnection.h"

#include "api/IGame.h"
#include "api/observers/IGameObserver.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace catan::ui
{

class LogicGameConnection final : public IGameConnection, public CatanGame::IGameObserver
{
  public:
    LogicGameConnection() = default;
    ~LogicGameConnection() override;

    LogicGameConnection(const LogicGameConnection&) = delete;
    LogicGameConnection& operator=(const LogicGameConnection&) = delete;

    void AddListener(IGameListener* listener) override;
    void RemoveListener(IGameListener* listener) override;
    const GameSnapshot& GetSnapshot() const override;

    void StartGame(const std::vector<std::string>& playerNames) override;
    bool IsIntentAvailable(PlayerIntent intent) const override;
    std::optional<std::vector<int>> GetValidTargets(PlayerIntent intent) const override;
    void SendIntent(PlayerIntent intent, std::optional<int> targetId) override;

    void PlayRoadBuilding(int firstEdgeId, std::optional<int> secondEdgeId) override;
    void PlayYearOfPlenty(Resource first, Resource second) override;
    void PlayMonopoly(Resource resource) override;
    void DiscardCards(int playerIndex, const ResourceCounts& cards) override;
    void StealFrom(int victimIndex) override;
    void TradeWithBank(Resource give, Resource receive) override;
    void ProposeTrade(const ResourceCounts& given, const ResourceCounts& asked) override;
    void AnswerTrade(int playerIndex, bool accepts) override;

    void OnBuildingBuilt(CatanGame::PlayerId playerId, CatanGame::BuildingType type,
                         const CatanGame::VertexId& vertex) override;
    void OnRoadBuilt(CatanGame::PlayerId playerId, const CatanGame::EdgeId& edge) override;
    void OnRobberMoved(CatanGame::PlayerId playerId, const CatanGame::HexId& hex) override;
    void OnStolenFrom(CatanGame::PlayerId playerId, CatanGame::PlayerId stealFrom,
                      CatanGame::ResourceType resource) override;
    void OnCardsDiscarded(CatanGame::PlayerId playerId, const CatanGame::ResourceBundle& discarded) override;
    void OnDiceRolled(CatanGame::PlayerId playerId, CatanGame::DiceRoll rolled) override;
    void OnTurnChanged(CatanGame::PlayerId newPlayerId) override;
    void OnDevCardDrawn(CatanGame::PlayerId playerId, CatanGame::DevCardType type) override;
    void OnDevCardPlayed(CatanGame::PlayerId playerId, CatanGame::DevCardType type) override;
    void OnResourceDistributed(CatanGame::PlayerId playerId, const CatanGame::ResourceBundle& received) override;
    void OnTradeProposed(const CatanGame::TradeOffer& offer) override;
    void OnTradeCompleted(const CatanGame::TradeOffer& offer) override;
    void OnTradeRejected(const CatanGame::TradeOffer& offer,
                         const std::vector<CatanGame::PlayerId>& remainingPlayers) override;
    void OnLongestRoadChanged(CatanGame::PlayerId playerId) override;
    void OnLargestArmyChanged(CatanGame::PlayerId playerId) override;
    void OnGameWon(CatanGame::PlayerId playerId) override;
    void OnPhaseChanged(CatanGame::GamePhase phase) override;

  private:
    void RefreshSnapshot();
    void PublishEvent(std::optional<CatanGame::PlayerId> player, const std::string& text);
    void ReportResult(const std::string& action, CatanGame::ActionResult result);
    void NotifyListeners(const std::function<void(IGameListener&)>& notify) const;

    CatanGame::PlayerId GetCurrentPlayerId() const;
    CatanGame::PlayerId ToPlayerId(int playerIndex) const;
    int ToPlayerIndex(CatanGame::PlayerId playerId) const;
    std::string GetName(CatanGame::PlayerId playerId) const;

    std::unique_ptr<CatanGame::IGame> m_game;
    std::vector<CatanGame::PlayerId> m_playerIds;
    GameSnapshot m_snapshot;
    std::vector<IGameListener*> m_listeners;
};

} // namespace catan::ui
