#include "Game.h"
#include "api/observers/IGameObserver.h"
#include "economy/ResourceOps.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

#include "economy/DevCardEffects.h"
#include "economy/DiscardRules.h"
#include "economy/ResourceDistribution.h"
#include "economy/ResourceProduction.h"
#include "economy/Stealing.h"
#include "economy/TradeRules.h"

namespace CatanGame {
    Game::Game(std::vector<std::string> playerNames, std::unique_ptr<IDice> dice, std::uint32_t seed,
               std::vector<DevCardType> devCardsInDrawOrder)
        : m_playerNames(std::move(playerNames)), m_board(seed),
          m_devCardDeck(devCardsInDrawOrder.empty() ? DevCardDeck(seed) : DevCardDeck(std::move(devCardsInDrawOrder))),
          m_dice(std::move(dice)), m_random(seed+1) {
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
        NextPlayer();
        GetPlayerById(m_currentPlayerId).StartTurn();
        m_remainingTradingPlayers.clear();
        m_observers.Notify(&IGameObserver::OnTurnChanged, m_currentPlayerId);
        ChangePhase(GamePhase::ROLL_DICE);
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
        const std::optional<ResourceType> stolen = Stealing::Steal(GetPlayerById(stealer), GetPlayerById(from), m_random);
        if (!stolen) return ActionResult::INVALID_PLAYER;
        m_observers.Notify(&IGameObserver::OnStolenFrom, stealer, from, *stolen);
        ChangePhase(m_phaseAfterRobber);
        return ActionResult::OK;
    }

    ActionResult Game::DiscardCards(PlayerId player, const ResourceBundle &cards) {
        if (!IsPlayer(player)) return ActionResult::INVALID_PLAYER;
        if (m_phase != GamePhase::DISCARD_CARDS) return ActionResult::WRONG_PHASE;
        if (std::ranges::find(m_playersToDiscard, player) == m_playersToDiscard.end()) return ActionResult::INVALID_PLAYER;
        if (!DiscardRules::Discard(GetPlayerById(player), m_bank, cards)) return ActionResult::INVALID_DISCARD;

        std::erase(m_playersToDiscard, player);
        m_observers.Notify(&IGameObserver::OnCardsDiscarded, player, cards);
        if (m_playersToDiscard.empty()) ChangePhase(GamePhase::MOVE_ROBBER);
        return ActionResult::OK;
    }

    void Game::DistributeResources(int rolledNumber) {
        const std::vector<ResourceClaim> claims = ResourceProduction::ClaimsForRoll(m_board, rolledNumber);
        for (const Payout& payout : ResourceDistribution::Distribute(m_bank, m_players, claims))
            m_observers.Notify(&IGameObserver::OnResourceDistributed, payout.player, payout.cards);
    }

    bool Game::CheckVictory() {
        const Player& current = GetPlayerById(m_currentPlayerId);
        if (!m_tracker.HasWon(current)) return false;
        ChangePhase(GamePhase::FINISHED);
        m_observers.Notify(&IGameObserver::OnGameWon, current.Id());
        return true;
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

    void Game::ChangePhase(GamePhase phase) {
        m_phase = phase;
        m_observers.Notify(&IGameObserver::OnPhaseChanged, m_phase);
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

#pragma region Setup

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

    void Game::GiveStartingResources(PlayerId playerId, VertexId vertex) {
        ResourceBundle cards;
        for (HexId hex : m_board.GetHexesOfVertex(vertex)) {
            if (const std::optional<ResourceType> resource = ResourceProduction::ResourceOf(m_board.GetTerrain(hex)))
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

#pragma endregion

#pragma region Builds

    ActionResult Game::BuildRoad(PlayerId player, const EdgeId &edge) {
        if (m_phase == GamePhase::SETUP) return BuildRoadInSetup(player, edge);
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;

        Player& builder = GetPlayerById(player);
        if (builder.RoadsLeft() == 0) return ActionResult::NO_PIECES_LEFT;
        if (!builder.CanAfford(Costs::ROAD)) return ActionResult::NOT_ENOUGH_RESOURCES;
        if (auto result = m_board.CanPlaceRoad(player, edge); result != ActionResult::OK)
            return result;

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

    void Game::UpdateLongestRoad() {
        std::vector<TitleTracker::Standing> standings;
        for (const auto& player : m_players) {
            auto standing = TitleTracker::Standing{.player = player.Id(), .value = m_board.GetLongestRoadLength(player.Id())};
            standings.push_back(standing);
        }
        if (!m_tracker.UpdateLongestRoad(standings)) return;
        if (const std::optional<PlayerId> holder = m_tracker.LongestRoadHolder()) m_observers.Notify(&IGameObserver::OnLongestRoadChanged, holder.value());
    }

#pragma endregion

#pragma region Cards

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

    ActionResult Game::PlayRoadBuilding(PlayerId player, EdgeId first, std::optional<EdgeId> second) {
        if (auto result = ValidateDevCardPlay(player, DevCardType::ROAD_BUILDING, false); result != ActionResult::OK)
            return result;
        if (auto result = DevCardEffects::ApplyRoadBuilding(GetPlayerById(player), m_board, first, second); result != ActionResult::OK) return result;
        UseDevCard(player, DevCardType::ROAD_BUILDING);
        m_observers.Notify(&IGameObserver::OnRoadBuilt, player, first);
        if (second) m_observers.Notify(&IGameObserver::OnRoadBuilt, player, *second);
        UpdateLongestRoad();
        CheckVictory();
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

    void Game::UpdateLargestArmy() {
        std::vector<TitleTracker::Standing> standings;
        for (const Player& p : m_players)
            standings.push_back(TitleTracker::Standing{p.Id(), p.KnightsPlayed()});

        if (!m_tracker.UpdateLargestArmy(standings)) return;
        if (const std::optional<PlayerId> holder = m_tracker.LargestArmyHolder())
            m_observers.Notify(&IGameObserver::OnLargestArmyChanged, *holder);
    }

#pragma endregion

#pragma region Trades

    ActionResult Game::TradeWithBank(PlayerId player, ResourceType give, ResourceType receive) {
        if (auto result = ValidateTurnAction(player, GamePhase::MAIN); result != ActionResult::OK)
            return result;
        if (give == receive) return ActionResult::INVALID_TRADE;

        Player& trader = GetPlayerById(player);
        const std::vector<PortType> ports = m_board.GetPortsOfPlayer(player);
        const int rate = TradeRules::BankRate(ports, give);
        if (ResourceOps::Get(trader.Hand(), give) < rate) return ActionResult::NOT_ENOUGH_RESOURCES;
        if (m_bank.Available(receive) == 0) return ActionResult::BANK_CANNOT_PAY;

        TradeRules::TradeWithBank(trader, m_bank, give, receive, rate);
        // Reported as a trade where the player gave `rate` cards and received 1 from the bank.
        const TradeOffer done{player, ResourceOps::Single(give, rate), ResourceOps::Single(receive)};
        m_observers.Notify(&IGameObserver::OnTradeCompleted, done);
        return ActionResult::OK;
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

        if (!TradeRules::TradeBetweenPlayers(GetPlayerById(offer.proposer), GetPlayerById(player),
                                             offer.fromProposer, offer.fromTarget))
            return ActionResult::INVALID_TRADE;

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

    ActionResult Game::ValidateTradeAnswer(PlayerId player) const {
        if (m_phase != GamePhase::MAIN) return ActionResult::WRONG_PHASE;
        if (!m_pendingTradeOffer.has_value()) return ActionResult::TRADE_NOT_FOUND;
        if (std::ranges::find(m_remainingTradingPlayers, player) == m_remainingTradingPlayers.end())
            return ActionResult::TRADE_NOT_FOR_YOU;
        return ActionResult::OK;
    }

#pragma endregion

#pragma region Queries

    GamePhase Game::GetPhase() const {
        return m_phase;
    }

    PlayerId Game::GetCurrentPlayer() const {
        return m_currentPlayerId;
    }

    std::optional<DiceRoll> Game::GetLastRoll() const {
        return m_lastDiceRoll;
    }

    const IBoard& Game::GetBoard() const {
        return m_board;
    }

    std::vector<PlayerId> Game::GetPlayers() const {
        std::vector<PlayerId> ids;
        for (const Player& p : m_players)
            ids.push_back(p.Id());
        return ids;
    }

    std::string Game::GetPlayerName(PlayerId player) const {
        for (std::size_t i = 0; i < m_players.size(); ++i)
            if (m_players[i].Id() == player) return m_playerNames[i];
        throw std::out_of_range("Game: no player with this id");
    }

    const IPlayer& Game::GetPlayer(PlayerId player) const {
        return GetPlayerById(player);
    }

    int Game::GetVisiblePoints(PlayerId player) const {
        return m_tracker.VisibleVictoryPoints(GetPlayerById(player));
    }

    std::optional<PlayerId> Game::GetLongestRoadHolder() const {
        return m_tracker.LongestRoadHolder();
    }

    std::optional<PlayerId> Game::GetLargestArmyHolder() const {
        return m_tracker.LargestArmyHolder();
    }

    std::optional<PlayerId> Game::GetWinner() const {
        if (m_phase != GamePhase::FINISHED) return std::nullopt;
        return m_currentPlayerId;
    }

    std::vector<PlayerId> Game::GetPlayersToDiscard() const {
        return m_playersToDiscard;
    }

    int Game::GetCardsToDiscard(PlayerId player) const {
        if (std::ranges::find(m_playersToDiscard, player) == m_playersToDiscard.end()) return 0;
        return DiscardRules::CardsToDiscard(GetPlayerById(player).HandSize());
    }

    std::vector<PlayerId> Game::GetStealCandidates(const HexId& hex) const {
        auto candidates = m_board.GetPlayersAdjacentToHex(hex);
        std::erase_if(candidates, [this](const PlayerId& playerId) {
            return playerId == m_currentPlayerId || GetPlayerById(playerId).HandSize() == 0;
        });
        return candidates;
    }

    std::optional<TradeOffer> Game::GetPendingTrade() const {
        return m_pendingTradeOffer;
    }

    std::vector<PlayerId> Game::GetPlayersWhoCanAnswerTrade() const {
        return m_remainingTradingPlayers;
    }

    bool Game::IsActionAvailable(PlayerId player, GameAction action) const {
        if (ValidatePlayerTurn(player) != ActionResult::OK) return false;
        const Player& actor = GetPlayerById(player);
        const bool main = m_phase == GamePhase::MAIN;
        switch (action) {
            case GameAction::ROLL_DICE:
                return m_phase == GamePhase::ROLL_DICE;
            case GameAction::END_TURN:
            case GameAction::TRADE:
                return main;
            case GameAction::MOVE_ROBBER:
                return m_phase == GamePhase::MOVE_ROBBER;
            case GameAction::BUY_DEV_CARD:
                return main && m_devCardDeck.Remaining() > 0 && actor.CanAfford(Costs::DEVELOPMENT_CARD);
            case GameAction::BUILD_ROAD:
                return (m_phase == GamePhase::SETUP || (main && actor.RoadsLeft() > 0 && actor.CanAfford(Costs::ROAD)))
                       && !GetValidRoadEdges(player).empty();
            case GameAction::BUILD_SETTLEMENT:
                return (m_phase == GamePhase::SETUP ||
                        (main && actor.SettlementsLeft() > 0 && actor.CanAfford(Costs::SETTLEMENT)))
                       && !GetValidSettlementVertices(player).empty();
            case GameAction::BUILD_CITY:
                return main && actor.CitiesLeft() > 0 && actor.CanAfford(Costs::CITY)
                       && !GetValidCityVertices(player).empty();
            case GameAction::PLAY_KNIGHT:
                return ValidateDevCardPlay(player, DevCardType::KNIGHT, true) == ActionResult::OK;
            case GameAction::PLAY_ROAD_BUILDING:
                return ValidateDevCardPlay(player, DevCardType::ROAD_BUILDING, false) == ActionResult::OK
                       && actor.RoadsLeft() > 0 && !m_board.GetLegalRoadEdges(player).empty();
            case GameAction::PLAY_YEAR_OF_PLENTY:
                return ValidateDevCardPlay(player, DevCardType::YEAR_OF_PLENTY, false) == ActionResult::OK;
            case GameAction::PLAY_MONOPOLY:
                return ValidateDevCardPlay(player, DevCardType::MONOPOLY, false) == ActionResult::OK;
        }
        return false;
    }

    std::vector<EdgeId> Game::GetValidRoadEdges(PlayerId player) const {
        if (ValidatePlayerTurn(player) != ActionResult::OK) return {};
        if (m_phase == GamePhase::MAIN) return m_board.GetLegalRoadEdges(player);
        if (m_phase != GamePhase::SETUP || !m_lastSettlementVertex) return {};

        std::vector<EdgeId> edges;
        for (EdgeId edge : m_board.GetEdgesOfVertex(*m_lastSettlementVertex))
            if (m_board.CanPlaceRoad(player, edge) == ActionResult::OK)
                edges.push_back(edge);
        return edges;
    }

    std::vector<VertexId> Game::GetValidSettlementVertices(PlayerId player) const {
        if (ValidatePlayerTurn(player) != ActionResult::OK) return {};
        if (m_phase == GamePhase::MAIN) return m_board.GetLegalSettlementVertices(player, true);
        if (m_phase == GamePhase::SETUP && !m_lastSettlementVertex)
            return m_board.GetLegalSettlementVertices(player, false);
        return {};
    }

    std::vector<VertexId> Game::GetValidCityVertices(PlayerId player) const {
        if (ValidatePlayerTurn(player) != ActionResult::OK || m_phase != GamePhase::MAIN) return {};
        std::vector<VertexId> vertices;
        for (int index = 0; index < IBoard::VERTEX_COUNT; ++index)
            if (m_board.CanUpgradeToCity(player, VertexId{index}) == ActionResult::OK)
                vertices.push_back(VertexId{index});
        return vertices;
    }

    std::vector<HexId> Game::GetValidRobberHexes(PlayerId player) const {
        if (ValidatePlayerTurn(player) != ActionResult::OK || m_phase != GamePhase::MOVE_ROBBER) return {};
        std::vector<HexId> hexes;
        for (int index = 0; index < IBoard::HEX_COUNT; ++index)
            if (HexId{index} != m_board.GetRobberHex())
                hexes.push_back(HexId{index});
        return hexes;
    }

    std::vector<Harbor> Game::GetHarbors() const {
        // A harbor is a coastal side whose two corners have the same port.
        std::vector<Harbor> harbors;
        for (int index = 0; index < IBoard::HEX_COUNT; ++index) {
            const HexId hex{index};
            for (int side = 0; side < IBoard::SIDES_PER_HEX; ++side) {
                if (m_board.GetNeighborHex(hex, side)) continue;
                const auto [first, second] = m_board.GetEndpoints(m_board.GetEdgesOfHex(hex)[side]);
                const std::optional<PortType> port = m_board.GetPortAtVertex(first);
                if (port && port == m_board.GetPortAtVertex(second))
                    harbors.push_back(Harbor{hex, side, *port});
            }
        }
        return harbors;
    }

#pragma endregion
} // CatanGame
