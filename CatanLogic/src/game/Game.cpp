#include "Game.h"
#include "api/observers/IGameObserver.h"
#include "economy/ResourceOps.h"

#include <algorithm>
#include <array>
#include <random>
#include <stdexcept>
#include <utility>

#include "economy/DevCardEffects.h"
#include "economy/DiscardRules.h"
#include "economy/ResourceDistribution.h"

namespace CatanGame {
    Game::Game(std::vector<std::string> playerNames, std::unique_ptr<IDice> dice, std::uint32_t seed)
        : m_playerNames(std::move(playerNames)), m_board(seed), m_devCardDeck(seed), m_dice(std::move(dice)), m_random(seed+1) {
        if (m_playerNames.size() < 3 || m_playerNames.size() > 4)
            throw std::invalid_argument("Game: needs 3 or 4 players");
        if (!m_dice)
            throw std::invalid_argument("Game: dice must not be null");

        // Ids start at 1, so 0 can mean "nobody".
        for (std::size_t i = 0; i < m_playerNames.size(); ++i) {
            m_players.emplace_back(PlayerId{static_cast<int>(i) + 1});
        }
        m_phase = GamePhase::SETUP;
        m_setupStep = 0;
        SetCurrentPlayer(0);
    }

    void Game::NextPlayer() {
        SetCurrentPlayer((m_currentPlayerIndex + 1) % m_players.size());
    }

    void Game::SetCurrentPlayer(std::size_t index) {
        m_currentPlayerIndex = index;
        m_currentPlayerId = m_players[index].Id();
    }

    bool Game::IsPlayer(PlayerId player) const {
        return std::any_of(m_players.begin(), m_players.end(),
                   [player](const Player& p) { return p.Id() == player; });
    }

    ActionResult Game::ValidatePlayerTurn(PlayerId player) const {
        if (!IsPlayer(player)) return ActionResult::INVALID_PLAYER;
        if (player != m_currentPlayerId) return ActionResult::NOT_YOUR_TURN;
        return ActionResult::OK;
    }

    ActionResult Game::ValidateTurnAction(PlayerId player, GamePhase requiredPhase) const {
        if (auto result = ValidatePlayerTurn(player); result != ActionResult::OK) return result;
        if (m_phase != requiredPhase) return ActionResult::WRONG_PHASE;
        return ActionResult::OK;
    }

    ActionResult Game::ValidateTradeAnswer(PlayerId player) const {
        if (m_phase != GamePhase::MAIN) return ActionResult::WRONG_PHASE;
        if (!m_pendingTradeOffer.has_value()) return ActionResult::TRADE_NOT_FOUND;
        if (std::ranges::find(m_remainingTradingPlayers, player) == m_remainingTradingPlayers.end())
            return ActionResult::TRADE_NOT_FOR_YOU;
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
            for (const Player& p : m_players) {
                if (DiscardRules::MustDiscard(p)) {
                    m_playersToDiscard.push_back(p.Id());
                }
            }
            if (!m_playersToDiscard.empty()) ChangePhase(GamePhase::DISCARD_CARDS);
            else ChangePhase(GamePhase::MOVE_ROBBER);
        } else {
            DistributeResources(roll.Total());
            ChangePhase(GamePhase::MAIN);
        }

        return ActionResult::OK;
    }

    ActionResult Game::EndTurn(PlayerId player) {
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;

        m_pendingTradeOffer.reset();   // an offer never outlives the turn it was made in
        m_freeRoadsLeft = 0;
        NextPlayer();
        GetPlayerById(m_currentPlayerId).StartTurn();
        m_remainingTradingPlayers.clear();
        m_observers.Notify(&IGameObserver::OnTurnChanged, m_currentPlayerId);
        ChangePhase(GamePhase::ROLL_DICE);
        CheckVictory();
        return ActionResult::OK;
    }

    ActionResult Game::BuildCity(PlayerId player, const VertexId &vertex) {
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;

        Player& builder = GetPlayerById(player);
        if (builder.CitiesLeft() == 0) return ActionResult::NO_PIECES_LEFT;
        if (!builder.CanAfford(Costs::CITY)) return ActionResult::NOT_ENOUGH_RESOURCES;
        if (auto result = m_board.CanUpgradeToCity(player, vertex); result != ActionResult::OK)
            return result;

        builder.Pay(m_bank, Costs::CITY);
        builder.UpgradeToCity();
        m_board.UpgradeToCity(player, vertex);
        m_observers.Notify(&IGameObserver::OnBuildingBuilt, player, BuildingType::CITY, vertex);
        CheckVictory();
        return ActionResult::OK;
    }

    ActionResult Game::BuildRoad(PlayerId player, const EdgeId &edge) {
        if (m_phase == GamePhase::SETUP) return BuildRoadInSetup(player, edge);
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;

        Player& builder = GetPlayerById(player);
        const bool isFree = m_freeRoadsLeft > 0;
        if (builder.RoadsLeft() == 0) return ActionResult::NO_PIECES_LEFT;
        if (!isFree && !builder.CanAfford(Costs::ROAD)) return ActionResult::NOT_ENOUGH_RESOURCES;
        if (auto result = m_board.CanPlaceRoad(player, edge); result != ActionResult::OK)
            return result;

        if (isFree)
            --m_freeRoadsLeft;
        else
            builder.Pay(m_bank, Costs::ROAD);
        builder.TakeRoad();
        m_board.PlaceRoad(player, edge);
        m_observers.Notify(&IGameObserver::OnRoadBuilt, player, edge);
        UpdateLongestRoad();
        CheckVictory();
        return ActionResult::OK;
    }

    ActionResult Game::BuildSettlement(PlayerId player, const VertexId &vertex) {
        if (m_phase == GamePhase::SETUP) return BuildSettlementInSetup(player, vertex);
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;

        Player& builder = GetPlayerById(player);
        if (builder.SettlementsLeft() == 0) return ActionResult::NO_PIECES_LEFT;
        if (!builder.CanAfford(Costs::SETTLEMENT)) return ActionResult::NOT_ENOUGH_RESOURCES;
        if (auto result = m_board.CanPlaceSettlement(player, vertex, true); result != ActionResult::OK)
            return result;

        builder.Pay(m_bank, Costs::SETTLEMENT);
        builder.TakeSettlement();
        m_board.PlaceSettlement(player, vertex, true);
        m_observers.Notify(&IGameObserver::OnBuildingBuilt, player, BuildingType::SETTLEMENT, vertex);
        UpdateLongestRoad();
        CheckVictory();
        return ActionResult::OK;
    }

    ActionResult Game::MoveRobber(PlayerId player, const HexId &hex) {
        ActionResult result = ValidateTurnAction(player, GamePhase::MOVE_ROBBER);
        if (result != ActionResult::OK) return result;

        result = m_board.MoveRobber(hex);
        if (result != ActionResult::OK) return result;
        m_observers.Notify(&IGameObserver::OnRobberMoved, player, hex);

        auto candidates = GetStealCandidates(hex);
        if (candidates.empty()) {
            ChangePhase(m_phaseAfterRobber);
            return ActionResult::OK;
        }
        ChangePhase(GamePhase::STEAL);
        return result;
    }

    ActionResult Game::StealFrom(PlayerId stealer, PlayerId from) {
        ActionResult result = ValidateTurnAction(stealer, GamePhase::STEAL);
        if (result != ActionResult::OK) return result;

        auto candidates = GetStealCandidates(m_board.GetRobberHex());
        if (std::ranges::find(candidates, from) == candidates.end()) return ActionResult::INVALID_PLAYER;
        ResourceType stolenType = PickRandomCard(GetPlayerById(from).Hand());
        GetPlayerById(from).RemoveResources(ResourceOps::Single(stolenType));
        GetPlayerById(stealer).AddResources(ResourceOps::Single(stolenType));
        m_observers.Notify(&IGameObserver::OnStolenFrom, stealer, from, stolenType);
        ChangePhase(m_phaseAfterRobber);
        return ActionResult::OK;
    }

    ActionResult Game::DiscardCards(PlayerId player, const ResourceBundle &cards) {
        // Not ValidateTurnAction: on a 7 every player over the hand limit discards, not only the current one.
        if (!IsPlayer(player)) return ActionResult::INVALID_PLAYER;
        if (m_phase != GamePhase::DISCARD_CARDS) return ActionResult::WRONG_PHASE;
        if (std::ranges::find(m_playersToDiscard, player) == m_playersToDiscard.end()) return ActionResult::INVALID_PLAYER;
        if (!DiscardRules::Discard(GetPlayerById(player), m_bank, cards)) return ActionResult::INVALID_DISCARD;

        std::erase(m_playersToDiscard, player);
        m_observers.Notify(&IGameObserver::OnCardsDiscarded, player, cards);
        if (m_playersToDiscard.empty()) ChangePhase(GamePhase::MOVE_ROBBER);
        return ActionResult::OK;
    }

    ActionResult Game::BuyDevCard(PlayerId player) {
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;

        Player& buyer = GetPlayerById(player);
        if (m_devCardDeck.Remaining() == 0) return ActionResult::NO_DEV_CARDS_LEFT;
        if (!buyer.CanAfford(Costs::DEVELOPMENT_CARD)) return ActionResult::NOT_ENOUGH_RESOURCES;

        buyer.Pay(m_bank, Costs::DEVELOPMENT_CARD);
        const DevCardType type = *m_devCardDeck.Draw();
        buyer.AddDevCard(type);
        m_observers.Notify(&IGameObserver::OnDevCardDrawn, player, type);
        CheckVictory();
        return ActionResult::OK;
    }

    ActionResult Game::ValidateDevCardPlay(PlayerId player, DevCardType type, bool playableBeforeRoll) const {
        if (auto result = ValidatePlayerTurn(player); result != ActionResult::OK) return result;
        const bool rightPhase = m_phase == GamePhase::MAIN || (playableBeforeRoll && m_phase == GamePhase::ROLL_DICE);
        if (!rightPhase) return ActionResult::WRONG_PHASE;
        if (!GetPlayerById(player).CanPlayDevCard(type)) return ActionResult::CARD_NOT_PLAYABLE;
        return ActionResult::OK;
    }

    void Game::UseDevCard(PlayerId player, DevCardType type) {
        GetPlayerById(player).PlayDevCard(type);
        m_observers.Notify(&IGameObserver::OnDevCardPlayed, player, type);
    }

    ActionResult Game::PlayKnight(PlayerId player) {
        if (auto result = ValidateDevCardPlay(player, DevCardType::KNIGHT, true); result != ActionResult::OK)
            return result;

        UseDevCard(player, DevCardType::KNIGHT);
        UpdateLargestArmy();
        if (CheckVictory()) return ActionResult::OK;
        // ROLL_DICE if played before rolling
        m_phaseAfterRobber = m_phase;
        ChangePhase(GamePhase::MOVE_ROBBER);
        return ActionResult::OK;
    }

    ActionResult Game::PlayRoadBuilding(PlayerId player) {
        if (auto result = ValidateDevCardPlay(player, DevCardType::ROAD_BUILDING, false); result != ActionResult::OK)
            return result;

        UseDevCard(player, DevCardType::ROAD_BUILDING);
        m_freeRoadsLeft = std::min(2, GetPlayerById(player).RoadsLeft());
        return ActionResult::OK;
    }

    ActionResult Game::PlayYearOfPlenty(PlayerId player, ResourceType first, ResourceType second) {
        if (auto result = ValidateDevCardPlay(player, DevCardType::YEAR_OF_PLENTY, false); result != ActionResult::OK)
            return result;
        const ResourceBundle wanted = ResourceOps::Add(ResourceOps::Single(first), ResourceOps::Single(second));
        if (!m_bank.CanPay(wanted)) return ActionResult::BANK_CANNOT_PAY;

        UseDevCard(player, DevCardType::YEAR_OF_PLENTY);
        DevCardEffects::ApplyYearOfPlenty(GetPlayerById(player), m_bank, first, second);
        return ActionResult::OK;
    }

    ActionResult Game::PlayMonopoly(PlayerId player, ResourceType resource) {
        if (auto result = ValidateDevCardPlay(player, DevCardType::MONOPOLY, false); result != ActionResult::OK)
            return result;

        UseDevCard(player, DevCardType::MONOPOLY);
        DevCardEffects::ApplyMonopoly(m_players, player, resource);
        return ActionResult::OK;
    }

    void Game::UpdateLargestArmy() {
        std::vector<Standing> standings;
        for (const Player& p : m_players)
            standings.push_back(Standing{p.Id(), p.KnightsPlayed()});

        if (!m_tracker.UpdateLargestArmy(standings)) return;
        if (const std::optional<PlayerId> holder = m_tracker.LargestArmyHolder())
            m_observers.Notify(&IGameObserver::OnLargestArmyChanged, *holder);
    }

    ActionResult Game::TradeWithBank(PlayerId player) {
        ActionResult result = ValidateTurnAction(player, GamePhase::MAIN);
        if (result != ActionResult::OK) return result;


        return ActionResult::NOT_IMPLEMENTED;
    }

    ActionResult Game::ProposeTrade(PlayerId player, const TradeOffer &offer) {
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;
        if (offer.proposer != player) return ActionResult::INVALID_PLAYER;
        if (m_pendingTradeOffer.has_value()) return ActionResult::TRADE_ALREADY_PENDING;

        if (!GetPlayerById(player).CanAfford(offer.fromProposer)) return ActionResult::NOT_ENOUGH_RESOURCES;

        m_pendingTradeOffer = offer;
        for (const auto & p : m_players) {
            if (p.Id() != player) m_remainingTradingPlayers.push_back(p.Id());
        }
        m_observers.Notify(&IGameObserver::OnTradeProposed, offer);
        return ActionResult::OK;
    }

    ActionResult Game::AcceptTrade(PlayerId player) {
        if (auto result = ValidateTradeAnswer(player); result != ActionResult::OK)
            return result;
        const TradeOffer offer = *m_pendingTradeOffer;
        if (!GetPlayerById(player).CanAfford(offer.fromTarget)) return ActionResult::NOT_ENOUGH_RESOURCES;
        if (!GetPlayerById(offer.proposer).CanAfford(offer.fromProposer)) return ActionResult::NOT_ENOUGH_RESOURCES;

        GetPlayerById(offer.proposer).AddResources(offer.fromTarget);
        GetPlayerById(offer.proposer).RemoveResources(offer.fromProposer);
        GetPlayerById(player).AddResources(offer.fromProposer);
        GetPlayerById(player).RemoveResources(offer.fromTarget);

        m_pendingTradeOffer.reset();
        m_remainingTradingPlayers.clear();
        m_observers.Notify(&IGameObserver::OnTradeCompleted, offer);
        return ActionResult::OK;
    }

    ActionResult Game::RejectTrade(PlayerId player) {
        if (auto result = ValidateTradeAnswer(player); result != ActionResult::OK)
            return result;

        const TradeOffer offer = *m_pendingTradeOffer;
        std::erase(m_remainingTradingPlayers, player);

        if (m_remainingTradingPlayers.empty()) m_pendingTradeOffer.reset();
        m_observers.Notify(&IGameObserver::OnTradeRejected, offer, m_remainingTradingPlayers);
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
        return m_board;
    }

    Player& Game::GetPlayerById(PlayerId playerId) {
        for (Player& player : m_players) {
            if (player.Id() == playerId) return player;
        }
        throw std::out_of_range("Game: no player with this id");
    }

    const Player& Game::GetPlayerById(PlayerId playerId) const {
        for (const Player& player : m_players) {
            if (player.Id() == playerId) return player;
        }
        throw std::out_of_range("Game: no player with this id");
    }

    ActionResult Game::BuildRoadInSetup(PlayerId playerId, const EdgeId &edge) {
        ActionResult result = ValidateTurnAction(playerId, GamePhase::SETUP);
        if (result != ActionResult::OK) return result;
        if (!m_lastSettlementVertex.has_value()) return ActionResult::SETTLEMENT_EXPECTED;

        result = m_board.CanPlaceRoad(playerId, edge);
        if (result != ActionResult::OK) return result;

        const std::array<VertexId, 2> ends = m_board.GetEndpoints(edge);
        if (ends[0] != *m_lastSettlementVertex && ends[1] != *m_lastSettlementVertex)
            return ActionResult::NOT_CONNECTED;

        result = m_board.PlaceRoad(playerId, edge);
        if (result != ActionResult::OK) return result;
        GetPlayerById(playerId).TakeRoad();
        m_lastSettlementVertex.reset();
        m_observers.Notify(&IGameObserver::OnRoadBuilt, playerId, edge);
        AdvanceSetupStep();
        return ActionResult::OK;
    }

    ActionResult Game::BuildSettlementInSetup(PlayerId playerId, const VertexId &vertex) {
        if (auto result = ValidateTurnAction(playerId, GamePhase::SETUP); result != ActionResult::OK)
            return result;
        if (m_lastSettlementVertex.has_value()) return ActionResult::ROAD_EXPECTED;

        if (auto result = m_board.PlaceSettlement(playerId, vertex, false); result != ActionResult::OK)
            return result;
        GetPlayerById(playerId).TakeSettlement();
        m_lastSettlementVertex = vertex;
        m_observers.Notify(&IGameObserver::OnBuildingBuilt, playerId, BuildingType::SETTLEMENT, vertex);

        const bool secondRound = m_setupStep >= m_players.size();
        if (secondRound)
            GiveStartingResources(playerId, vertex);
        return ActionResult::OK;
    }

    void Game::GiveStartingResources(PlayerId playerId, VertexId vertex) {
        ResourceBundle cards;
        for (HexId hex : m_board.GetHexesOfVertex(vertex)) {
            if (const std::optional<ResourceType> resource = ProducedResource(m_board.GetTerrain(hex)))
                cards = ResourceOps::Add(cards, ResourceOps::Single(*resource));
        }
        if (ResourceOps::IsEmpty(cards)) return;

        // The bank starts with 19 of each resource, so it always covers these few starting cards.
        if (!m_bank.Withdraw(cards)) return;
        GetPlayerById(playerId).AddResources(cards);
        m_observers.Notify(&IGameObserver::OnResourceDistributed, playerId, cards);
    }

    void Game::AdvanceSetupStep() {
        const std::size_t playerCount = m_players.size();
        ++m_setupStep;

        if (m_setupStep == 2 * playerCount) {
            ChangePhase(GamePhase::ROLL_DICE);
            return;
        }

        const std::size_t next = m_setupStep < playerCount ? m_setupStep : 2 * playerCount - 1 - m_setupStep;
        if (next != m_currentPlayerIndex) {
            SetCurrentPlayer(next);
            m_observers.Notify(&IGameObserver::OnTurnChanged, m_currentPlayerId);
        }
    }

    void Game::UpdateLongestRoad() {
        std::vector<Standing> standings;
        for (const auto& player : m_players) {
            auto standing = Standing{.player = player.Id(), .value = m_board.GetLongestRoadLength(player.Id())};
            standings.push_back(standing);
        }
        if (!m_tracker.UpdateLongestRoad(standings)) return;
        if (const std::optional<PlayerId> holder = m_tracker.LongestRoadHolder()) m_observers.Notify(&IGameObserver::OnLongestRoadChanged, holder.value());
    }

    void Game::DistributeResources(int rolledNumber) {
        std::vector<ResourceClaim> claims;

        for (int h = 0; h < IBoard::HEX_COUNT; ++h) {
            const HexId hex{h};
            if (hex == m_board.GetRobberHex()) continue;
            if (m_board.GetNumberToken(hex) != rolledNumber) continue;
            const std::optional<ResourceType> resource = ProducedResource(m_board.GetTerrain(hex));
            if (!resource) continue;

            for (VertexId vertex : m_board.GetVerticesOfHex(hex)) {
                const std::optional<PlayerId> owner = m_board.GetBuildingOwner(vertex);
                if (!owner) continue;
                const int amount = m_board.GetBuildingType(vertex) == BuildingType::CITY ? 2 : 1;
                claims.push_back(ResourceClaim{*owner, *resource, amount});
            }
        }

        for (const Payout& payout : ResourceDistribution::Distribute(m_bank, m_players, claims))
            m_observers.Notify(&IGameObserver::OnResourceDistributed, payout.player, payout.cards);
    }

    std::vector<PlayerId> Game::GetStealCandidates(const HexId& hex) const {
        auto candidates = m_board.GetPlayersAdjacentToHex(hex);
        std::erase_if(candidates, [this](const PlayerId& playerId) {
            return playerId == m_currentPlayerId || GetPlayerById(playerId).HandSize() == 0;
        });
        return candidates;
    }

    ResourceType Game::PickRandomCard(const ResourceBundle &hand) {
        std::uniform_int_distribution<int> pick(0, ResourceOps::Total(hand) - 1);
        int card = pick(m_random);
        for (ResourceType type : ALL_RESOURCE_TYPES) {
            card -= ResourceOps::Get(hand, type);
            if (card < 0) return type;
        }
        throw std::logic_error("PickRandomCard: empty Hand");
    }

    bool Game::CheckVictory() {
        const Player& current = GetPlayerById(m_currentPlayerId);
        if (!m_tracker.HasWon(current)) return false;
        ChangePhase(GamePhase::FINISHED);
        m_observers.Notify(&IGameObserver::OnGameWon, current.Id());
        return true;
    }
} // CatanGame
