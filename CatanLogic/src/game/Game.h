#pragma once
#include <cstddef>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "api/IDice.h"
#include "api/IGame.h"
#include "api/structs/ResourceBundle.h"
#include "helpers/ObserverNotifier.h"
#include "players/Player.h"
#include "board/Board.h"
#include "economy/Bank.h"
#include "economy/DevCardDeck.h"
#include "players/TitleTracker.h"
#include "economy/Costs.h"
#include "structs/Standing.h"

namespace CatanGame {
    class Game : public IGame{
    public:
        // Throws std::invalid_argument for anything other than 3-4 players or a null dice.
        Game(std::vector<std::string> playerNames, std::unique_ptr<IDice> dice, std::uint32_t seed);

        void AddObserver(IGameObserver *observer) override;
        void RemoveObserver(IGameObserver *observer) override;

        ActionResult RollDice(PlayerId player) override;
        ActionResult EndTurn(PlayerId player) override;
        ActionResult BuildRoad(PlayerId player, const EdgeId &edge) override;
        ActionResult BuildSettlement(PlayerId player, const VertexId &vertex) override;
        ActionResult BuildCity(PlayerId player, const VertexId &vertex) override;
        ActionResult MoveRobber(PlayerId player, const HexId &hex) override;
        ActionResult StealFrom(PlayerId stealer, PlayerId from) override;
        ActionResult DiscardCards(PlayerId player, const ResourceBundle &cards) override;

        ActionResult BuyDevCard(PlayerId player) override;
        ActionResult PlayKnight(PlayerId player) override;
        ActionResult PlayRoadBuilding(PlayerId player) override;
        ActionResult PlayYearOfPlenty(PlayerId player, ResourceType first, ResourceType second) override;
        ActionResult PlayMonopoly(PlayerId player, ResourceType resource) override;
        ActionResult TradeWithBank(PlayerId player) override;
        ActionResult ProposeTrade(PlayerId player, const TradeOffer &offer) override;
        ActionResult AcceptTrade(PlayerId player) override;
        ActionResult RejectTrade(PlayerId player) override;

        std::vector<PlayerId> GetStealCandidates(const HexId& hex) const override;

        GamePhase GetPhase() override;
        PlayerId GetCurrentPlayer() override;
        std::optional<DiceRoll> GetLastRoll() override;

        const IBoard &GetBoard() const override;
    private:
        ObserverNotifier m_observers;
        std::vector<std::string> m_playerNames;
        std::vector<Player> m_players;
        std::vector<PlayerId> m_playersToDiscard;
        std::vector<PlayerId> m_remainingTradingPlayers;
        Board m_board;
        Bank m_bank;
        DevCardDeck m_devCardDeck;
        TitleTracker m_tracker;
        std::size_t m_setupStep = 0;
        std::optional<VertexId> m_lastSettlementVertex;
        std::size_t m_currentPlayerIndex = 0;
        PlayerId m_currentPlayerId{};
        std::optional<DiceRoll> m_lastDiceRoll;
        std::unique_ptr<IDice> m_dice;
        std::optional<TradeOffer> m_pendingTradeOffer;
        GamePhase m_phase = GamePhase::SETUP;
        GamePhase m_phaseAfterRobber = GamePhase::MAIN;
        std::mt19937 m_random;
        int m_freeRoadsLeft = 0;

        void NextPlayer();
        void SetCurrentPlayer(std::size_t index);
        bool IsPlayer(PlayerId player) const;
        ActionResult ValidatePlayerTurn(PlayerId player) const;
        ActionResult ValidateTurnAction(PlayerId player, GamePhase requiredPhase) const;
        ActionResult ValidateTradeAnswer(PlayerId player) const;
        ActionResult ValidateDevCardPlay(PlayerId player, DevCardType type, bool playableBeforeRoll) const;
        void UseDevCard(PlayerId player, DevCardType type);
        void ChangePhase(GamePhase phase);
        void UpdateLongestRoad();
        void UpdateLargestArmy();
        // Pays out what a roll produces (any number but 7): every hex with that number token, except the
        // robber's, gives its resource to the buildings on its corners (1 per settlement, 2 per city).
        void DistributeResources(int rolledNumber);
        Player& GetPlayerById(PlayerId playerId);
        const Player& GetPlayerById(PlayerId playerId) const;

        ActionResult BuildSettlementInSetup(PlayerId playerId, const VertexId &vertex);
        ActionResult BuildRoadInSetup(PlayerId playerId, const EdgeId &edge);
        void GiveStartingResources(PlayerId playerId, VertexId vertex);
        void AdvanceSetupStep();
        ResourceType PickRandomCard(const ResourceBundle &hand);
        bool CheckVictory();
    };
} // CatanGame
