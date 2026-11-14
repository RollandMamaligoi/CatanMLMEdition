#pragma once
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "api/IDice.h"
#include "api/IGame.h"
#include "helpers/ObserverNotifier.h"

namespace CatanGame {
    class Game : public IGame{
    public:
        // Throws std::invalid_argument for anything other than 3-4 players or a null dice.
        Game(std::vector<std::string> playerNames, std::unique_ptr<IDice> dice);

        void AddObserver(IGameObserver *observer) override;
        void RemoveObserver(IGameObserver *observer) override;

        ActionResult RollDice(PlayerId player) override;
        ActionResult EndTurn(PlayerId player) override;
        ActionResult BuildRoad(PlayerId player, const EdgeCoord &edge) override;
        ActionResult BuildSettlement(PlayerId player, const VertexCoord &vertex) override;
        ActionResult BuildCity(PlayerId player, const VertexCoord &vertex) override;
        ActionResult MoveRobber(PlayerId player, const HexCoord &hex) override;
        ActionResult StealFrom(PlayerId stealer, PlayerId from) override;
        ActionResult DiscardCards(PlayerId player, const ResourceBundle &cards) override;

        ActionResult BuyDevCard(PlayerId player) override;
        ActionResult PlayDevCard(PlayerId player) override;
        ActionResult TradeWithBank(PlayerId player) override;
        ActionResult ProposeTrade(PlayerId player, const TradeOffer &offer) override;
        ActionResult AcceptTrade(PlayerId player) override;
        ActionResult RejectTrade(PlayerId player) override;

        GamePhase GetPhase() override;
        PlayerId GetCurrentPlayer() override;
        std::optional<DiceRoll> GetLastRoll() override;

        const IBoard &GetBoard() const override;
    private:
        ObserverNotifier m_observers;
        std::vector<std::string> m_playerNames;
        std::vector<PlayerId> m_players;
        std::size_t m_currentPlayerIndex = 0;
        PlayerId m_currentPlayerId{};
        std::optional<PlayerId> m_longestRoadHolder;
        std::optional<PlayerId> m_largestArmyHolder;
        std::optional<DiceRoll> m_lastDiceRoll;
        std::unique_ptr<IDice> m_dice;
        std::optional<TradeOffer> m_pendingTradeOffer;
        GamePhase m_phase = GamePhase::ROLL_DICE;
        // Where the robber flow returns to: MAIN after a 7, ROLL_DICE after a knight played before rolling.
        GamePhase m_phaseAfterRobber = GamePhase::MAIN;

        void NextPlayer();
        bool IsPlayer(PlayerId player) const;
        // Shared checks for actions only the current player can do, in a fixed order.
        ActionResult ValidateTurnAction(PlayerId player, GamePhase requiredPhase) const;
        // Shared checks for answering the pending trade offer.
        ActionResult ValidateTradeAnswer(PlayerId player) const;
        // Sets the phase and notifies observers, so the two never get out of sync.
        void ChangePhase(GamePhase phase);
    };
} // CatanGame
