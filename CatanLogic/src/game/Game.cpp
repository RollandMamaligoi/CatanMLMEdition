#include "Game.h"
#include "api/observers/IGameObserver.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace CatanGame {
    Game::Game(std::vector<std::string> playerNames, std::unique_ptr<IDice> dice)
        : m_playerNames(std::move(playerNames)), m_dice(std::move(dice)) {
        if (m_playerNames.size() < 3 || m_playerNames.size() > 4)
            throw std::invalid_argument("Game: needs 3 or 4 players");
        if (!m_dice)
            throw std::invalid_argument("Game: dice must not be null");

        // Ids start at 1, so 0 can mean "nobody".
        for (std::size_t i = 0; i < m_playerNames.size(); ++i)
            m_players.push_back(PlayerId{static_cast<int>(i) + 1});

        m_currentPlayerIndex = 0;
        m_currentPlayerId = m_players[m_currentPlayerIndex];
    }

    void Game::NextPlayer() {
        m_currentPlayerIndex = (m_currentPlayerIndex + 1) % m_players.size();
        m_currentPlayerId = m_players[m_currentPlayerIndex]; //will need to hold actual
        //players when the class gets created
    }

    bool Game::IsPlayer(PlayerId player) const {
        return std::find(m_players.begin(), m_players.end(), player) != m_players.end();
    }

    ActionResult Game::ValidateTurnAction(PlayerId player, GamePhase requiredPhase) const {
        if (!IsPlayer(player)) return ActionResult::INVALID_PLAYER;
        if (player != m_currentPlayerId) return ActionResult::NOT_YOUR_TURN;
        if (m_phase != requiredPhase) return ActionResult::WRONG_PHASE;
        return ActionResult::OK;
    }

    ActionResult Game::ValidateTradeAnswer(PlayerId player) const {
        if (m_phase != GamePhase::MAIN) return ActionResult::WRONG_PHASE;
        if (!m_pendingTradeOffer.has_value()) return ActionResult::TRADE_NOT_FOUND;
        if (m_pendingTradeOffer->target != player) return ActionResult::TRADE_NOT_FOR_YOU;
        return ActionResult::OK;
    }

    void Game::ChangePhase(GamePhase phase) {
        m_phase = phase;
        m_observers.Notify(&IGameObserver::OnPhaseChanged, m_phase);
    }

    void Game::AddObserver(IGameObserver* observer) {
        m_observers.AddObserver(observer);
    }

    void Game::RemoveObserver(IGameObserver* observer) {
        m_observers.RemoveObserver(observer);
    }

    ActionResult Game::RollDice(PlayerId player) {
        if (auto result = ValidateTurnAction(player, GamePhase::ROLL_DICE); result != ActionResult::OK)
            return result;

        const DiceRoll roll = m_dice->Roll();
        m_lastDiceRoll = roll;
        m_observers.Notify(&IGameObserver::OnDiceRolled, player, roll);

        if (roll.Total() == 7) {
            m_phaseAfterRobber = GamePhase::MAIN;
            // if anyone has more than 7 cards, go to DISCARD_CARDS instead
            ChangePhase(GamePhase::MOVE_ROBBER);
        } else {
            // distribute resources for this roll
            ChangePhase(GamePhase::MAIN);
        }
        return ActionResult::OK;
    }

    ActionResult Game::EndTurn(PlayerId player) {
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;

        m_pendingTradeOffer.reset();   // an offer never outlives the turn it was made in
        NextPlayer();
        m_observers.Notify(&IGameObserver::OnTurnChanged, m_currentPlayerId);
        ChangePhase(GamePhase::ROLL_DICE);
        return ActionResult::OK;
    }

    ActionResult Game::BuildCity(PlayerId player, const VertexCoord &vertex) {
        return ActionResult::NOT_IMPLEMENTED;
    }

    ActionResult Game::BuildRoad(PlayerId player, const EdgeCoord &edge) {
        return ActionResult::NOT_IMPLEMENTED;
    }

    ActionResult Game::BuildSettlement(PlayerId player, const VertexCoord &vertex) {
        return ActionResult::NOT_IMPLEMENTED;
    }

    ActionResult Game::MoveRobber(PlayerId player, const HexCoord &hex) {
        if (auto result = ValidateTurnAction(player, GamePhase::MOVE_ROBBER); result != ActionResult::OK)
            return result;

        // move robber
        m_observers.Notify(&IGameObserver::OnRobberMoved, player, hex);
        ChangePhase(GamePhase::STEAL);
        return ActionResult::OK;
    }

    ActionResult Game::StealFrom(PlayerId stealer, PlayerId from) {
        if (auto result = ValidateTurnAction(stealer, GamePhase::STEAL); result != ActionResult::OK)
            return result;

        // take a random card from from
        ChangePhase(m_phaseAfterRobber);
        return ActionResult::OK;
    }

    ActionResult Game::DiscardCards(PlayerId player, const ResourceBundle &cards) {
        if (m_phase != GamePhase::DISCARD_CARDS) return ActionResult::WRONG_PHASE;
        // discard selected cards
        return ActionResult::NOT_IMPLEMENTED;
    }

    ActionResult Game::BuyDevCard(PlayerId player) {
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;

        // pay, draw, notify
        return ActionResult::NOT_IMPLEMENTED;
    }

    ActionResult Game::PlayDevCard(PlayerId player) {
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;

        return ActionResult::NOT_IMPLEMENTED;
    }

    ActionResult Game::TradeWithBank(PlayerId player) {
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;

        return ActionResult::NOT_IMPLEMENTED;
    }

    ActionResult Game::ProposeTrade(PlayerId player, const TradeOffer &offer) {
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;
        if (offer.proposer != player) return ActionResult::INVALID_PLAYER;
        if (!IsPlayer(offer.target) || offer.target == player) return ActionResult::INVALID_PLAYER;
        if (m_pendingTradeOffer.has_value()) return ActionResult::TRADE_ALREADY_PENDING;

        m_pendingTradeOffer = offer;
        m_observers.Notify(&IGameObserver::OnTradeProposed, offer);
        return ActionResult::OK;
    }

    ActionResult Game::AcceptTrade(PlayerId player) {
        if (auto result = ValidateTradeAnswer(player); result != ActionResult::OK)
            return result;

        // transfer the resources
        const TradeOffer offer = *m_pendingTradeOffer;
        m_pendingTradeOffer.reset();
        m_observers.Notify(&IGameObserver::OnTradeCompleted, offer);
        return ActionResult::OK;
    }

    ActionResult Game::RejectTrade(PlayerId player) {
        if (auto result = ValidateTradeAnswer(player); result != ActionResult::OK)
            return result;

        const TradeOffer offer = *m_pendingTradeOffer;
        m_pendingTradeOffer.reset();
        m_observers.Notify(&IGameObserver::OnTradeRejected, offer);
        return ActionResult::OK;
    }

    GamePhase Game::GetPhase() {
        return m_phase;
    }

    PlayerId Game::GetCurrentPlayer() {
        return m_currentPlayerId;
    }

    std::optional<DiceRoll> Game::GetLastRoll() {
        return m_lastDiceRoll;
    }

    const IBoard& Game::GetBoard() const {
        throw std::logic_error("Game::GetBoard: board not implemented yet");
    }
} // CatanGame
