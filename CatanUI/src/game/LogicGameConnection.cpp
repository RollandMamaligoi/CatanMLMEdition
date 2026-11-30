#include "game/LogicGameConnection.h"

#include "ui/Labels.h"

#include "api/GameFactory.h"

#include <algorithm>
#include <format>
#include <random>
#include <stdexcept>

namespace catan::ui
{

namespace
{

using CatanGame::ActionResult;
using CatanGame::BuildingType;
using CatanGame::DevCardType;
using CatanGame::EdgeId;
using CatanGame::GameAction;
using CatanGame::GamePhase;
using CatanGame::HexId;
using CatanGame::IBoard;
using CatanGame::PlayerId;
using CatanGame::PortType;
using CatanGame::ResourceBundle;
using CatanGame::ResourceType;
using CatanGame::TerrainType;
using CatanGame::VertexId;

constexpr std::array<int, 5> kHexesPerRow{3, 4, 5, 4, 3};
constexpr int kBoardRadius = 2;

constexpr std::array<DevCardType, kDevelopmentCardTypeCount> kDevelopmentCardTypes{
    DevCardType::KNIGHT, DevCardType::VICTORY_POINT, DevCardType::ROAD_BUILDING, DevCardType::YEAR_OF_PLENTY,
    DevCardType::MONOPOLY};

HexCoord GetHexCoord(int hexIndex)
{
    int firstOfRow = 0;
    for (int row = 0; row < static_cast<int>(kHexesPerRow.size()); ++row)
    {
        const int rowLength = kHexesPerRow[static_cast<std::size_t>(row)];
        if (hexIndex < firstOfRow + rowLength)
        {
            const int r = row - kBoardRadius;
            const int firstQ = std::max(-kBoardRadius, -r - kBoardRadius);
            return {firstQ + hexIndex - firstOfRow, r};
        }
        firstOfRow += rowLength;
    }
    throw std::out_of_range("Hex index outside the board");
}

Terrain ToTerrain(TerrainType terrain)
{
    switch (terrain)
    {
    case TerrainType::FOREST:
        return Terrain::Forest;
    case TerrainType::HILLS:
        return Terrain::Hills;
    case TerrainType::PASTURE:
        return Terrain::Pasture;
    case TerrainType::FIELDS:
        return Terrain::Fields;
    case TerrainType::MOUNTAINS:
        return Terrain::Mountains;
    case TerrainType::DESERT:
        return Terrain::Desert;
    }
    return Terrain::Desert;
}

HarborKind ToHarborKind(PortType port)
{
    switch (port)
    {
    case PortType::GENERIC:
        return HarborKind::Generic;
    case PortType::WOOD:
        return HarborKind::Lumber;
    case PortType::BRICK:
        return HarborKind::Brick;
    case PortType::SHEEP:
        return HarborKind::Wool;
    case PortType::WHEAT:
        return HarborKind::Grain;
    case PortType::ORE:
        return HarborKind::Ore;
    }
    return HarborKind::Generic;
}

ResourceType ToResourceType(Resource resource)
{
    switch (resource)
    {
    case Resource::Brick:
        return ResourceType::BRICK;
    case Resource::Lumber:
        return ResourceType::WOOD;
    case Resource::Wool:
        return ResourceType::SHEEP;
    case Resource::Grain:
        return ResourceType::WHEAT;
    case Resource::Ore:
        return ResourceType::ORE;
    }
    return ResourceType::WOOD;
}

ResourceCounts ToResourceCounts(const ResourceBundle& bundle)
{
    ResourceCounts counts{};
    counts[static_cast<std::size_t>(Resource::Brick)] = bundle.brick;
    counts[static_cast<std::size_t>(Resource::Lumber)] = bundle.wood;
    counts[static_cast<std::size_t>(Resource::Wool)] = bundle.sheep;
    counts[static_cast<std::size_t>(Resource::Grain)] = bundle.wheat;
    counts[static_cast<std::size_t>(Resource::Ore)] = bundle.ore;
    return counts;
}

ResourceBundle ToResourceBundle(const ResourceCounts& counts)
{
    ResourceBundle bundle;
    bundle.brick = counts[static_cast<std::size_t>(Resource::Brick)];
    bundle.wood = counts[static_cast<std::size_t>(Resource::Lumber)];
    bundle.sheep = counts[static_cast<std::size_t>(Resource::Wool)];
    bundle.wheat = counts[static_cast<std::size_t>(Resource::Grain)];
    bundle.ore = counts[static_cast<std::size_t>(Resource::Ore)];
    return bundle;
}

DevelopmentCard ToDevelopmentCard(DevCardType type)
{
    const auto found = std::ranges::find(kDevelopmentCardTypes, type);
    return static_cast<DevelopmentCard>(found - kDevelopmentCardTypes.begin());
}

TurnStep ToTurnStep(GamePhase phase)
{
    switch (phase)
    {
    case GamePhase::SETUP:
        return TurnStep::Setup;
    case GamePhase::ROLL_DICE:
        return TurnStep::RollDice;
    case GamePhase::MAIN:
        return TurnStep::Build;
    case GamePhase::DISCARD_CARDS:
        return TurnStep::DiscardCards;
    case GamePhase::MOVE_ROBBER:
        return TurnStep::MoveRobber;
    case GamePhase::STEAL:
        return TurnStep::Steal;
    case GamePhase::FINISHED:
        return TurnStep::Finished;
    }
    return TurnStep::Build;
}

std::optional<GameAction> ToGameAction(PlayerIntent intent)
{
    switch (intent)
    {
    case PlayerIntent::RollDice:
        return GameAction::ROLL_DICE;
    case PlayerIntent::BuildRoad:
        return GameAction::BUILD_ROAD;
    case PlayerIntent::BuildSettlement:
        return GameAction::BUILD_SETTLEMENT;
    case PlayerIntent::BuildCity:
        return GameAction::BUILD_CITY;
    case PlayerIntent::BuyDevelopmentCard:
        return GameAction::BUY_DEV_CARD;
    case PlayerIntent::PlayKnight:
        return GameAction::PLAY_KNIGHT;
    case PlayerIntent::PlayRoadBuilding:
        return GameAction::PLAY_ROAD_BUILDING;
    case PlayerIntent::PlayYearOfPlenty:
        return GameAction::PLAY_YEAR_OF_PLENTY;
    case PlayerIntent::PlayMonopoly:
        return GameAction::PLAY_MONOPOLY;
    case PlayerIntent::Trade:
        return GameAction::TRADE;
    case PlayerIntent::MoveRobber:
        return GameAction::MOVE_ROBBER;
    case PlayerIntent::EndTurn:
        return GameAction::END_TURN;
    }
    return std::nullopt;
}

template <typename Id> std::vector<int> ToIds(const std::vector<Id>& ids)
{
    std::vector<int> values;
    values.reserve(ids.size());
    for (const Id& id : ids)
    {
        values.push_back(id.id);
    }
    return values;
}

const char* DescribeResult(ActionResult result)
{
    switch (result)
    {
    case ActionResult::OK:
        return "done.";
    case ActionResult::WRONG_PHASE:
        return "not allowed in this phase.";
    case ActionResult::NOT_YOUR_TURN:
        return "it is not your turn.";
    case ActionResult::NOT_ENOUGH_RESOURCES:
        return "not enough resources.";
    case ActionResult::INVALID_POSITION:
        return "that spot is not on the board.";
    case ActionResult::NOT_IMPLEMENTED:
        return "not implemented yet.";
    case ActionResult::TRADE_NOT_FOUND:
        return "there is no trade offer.";
    case ActionResult::TRADE_NOT_FOR_YOU:
        return "this offer is not for you.";
    case ActionResult::TRADE_ALREADY_PENDING:
        return "another offer is still waiting for answers.";
    case ActionResult::INVALID_PLAYER:
        return "that player cannot do this.";
    case ActionResult::POSITION_OCCUPIED:
        return "that spot is taken.";
    case ActionResult::TOO_CLOSE_TO_SETTLEMENT:
        return "too close to another settlement.";
    case ActionResult::NOT_CONNECTED:
        return "it must connect to your own roads.";
    case ActionResult::NO_SETTLEMENT_TO_UPGRADE:
        return "pick one of your settlements.";
    case ActionResult::NO_PIECES_LEFT:
        return "no pieces of that kind left.";
    case ActionResult::ROBBER_ALREADY_THERE:
        return "the robber is already there.";
    case ActionResult::ROAD_EXPECTED:
        return "place the road next to your new settlement first.";
    case ActionResult::SETTLEMENT_EXPECTED:
        return "place a settlement first.";
    case ActionResult::CARD_NOT_PLAYABLE:
        return "you cannot play that card now.";
    case ActionResult::NO_DEV_CARDS_LEFT:
        return "no development cards left.";
    case ActionResult::BANK_CANNOT_PAY:
        return "the bank has no cards of that resource.";
    case ActionResult::INVALID_DISCARD:
        return "discard exactly the required number of your cards.";
    case ActionResult::INVALID_TRADE:
        return "that trade is not valid.";
    }
    return "rejected.";
}

std::string DescribeBundle(const ResourceBundle& bundle)
{
    return labels::ForResourceCounts(ToResourceCounts(bundle));
}

int CountCards(const ResourceBundle& bundle)
{
    return TotalOf(ToResourceCounts(bundle));
}

} // namespace

LogicGameConnection::~LogicGameConnection()
{
    if (m_game)
    {
        m_game->RemoveObserver(this);
    }
}

void LogicGameConnection::AddListener(IGameListener* listener)
{
    if (listener != nullptr && std::ranges::find(m_listeners, listener) == m_listeners.end())
    {
        m_listeners.push_back(listener);
    }
}

void LogicGameConnection::RemoveListener(IGameListener* listener)
{
    std::erase(m_listeners, listener);
}

const GameSnapshot& LogicGameConnection::GetSnapshot() const
{
    return m_snapshot;
}

void LogicGameConnection::StartGame(const std::vector<std::string>& playerNames)
{
    if (m_game)
    {
        m_game->RemoveObserver(this);
    }
    std::random_device randomDevice;
    m_game = CatanGame::GameFactory::CreateGame(playerNames, randomDevice());
    m_game->AddObserver(this);
    m_playerIds = m_game->GetPlayers();
    RefreshSnapshot();
    NotifyListeners([](IGameListener& listener) { listener.OnGameStarted(); });
}

bool LogicGameConnection::IsIntentAvailable(PlayerIntent intent) const
{
    const std::optional<GameAction> action = ToGameAction(intent);
    return m_game && action && m_game->IsActionAvailable(GetCurrentPlayerId(), *action);
}

std::optional<std::vector<int>> LogicGameConnection::GetValidTargets(PlayerIntent intent) const
{
    if (!m_game)
    {
        return std::vector<int>{};
    }
    const PlayerId player = GetCurrentPlayerId();
    switch (intent)
    {
    case PlayerIntent::BuildRoad:
        return ToIds(m_game->GetValidRoadEdges(player));
    case PlayerIntent::BuildSettlement:
        return ToIds(m_game->GetValidSettlementVertices(player));
    case PlayerIntent::BuildCity:
        return ToIds(m_game->GetValidCityVertices(player));
    case PlayerIntent::MoveRobber:
        return ToIds(m_game->GetValidRobberHexes(player));
    case PlayerIntent::PlayRoadBuilding:
        return ToIds(m_game->GetBoard().GetLegalRoadEdges(player));
    default:
        return std::nullopt;
    }
}

void LogicGameConnection::SendIntent(PlayerIntent intent, std::optional<int> targetId)
{
    if (!m_game)
    {
        return;
    }
    const PlayerId player = GetCurrentPlayerId();
    const int target = targetId.value_or(0);
    ActionResult result = ActionResult::NOT_IMPLEMENTED;
    switch (intent)
    {
    case PlayerIntent::RollDice:
        result = m_game->RollDice(player);
        break;
    case PlayerIntent::BuildRoad:
        result = m_game->BuildRoad(player, EdgeId{target});
        break;
    case PlayerIntent::BuildSettlement:
        result = m_game->BuildSettlement(player, VertexId{target});
        break;
    case PlayerIntent::BuildCity:
        result = m_game->BuildCity(player, VertexId{target});
        break;
    case PlayerIntent::BuyDevelopmentCard:
        result = m_game->BuyDevCard(player);
        break;
    case PlayerIntent::PlayKnight:
        result = m_game->PlayKnight(player);
        break;
    case PlayerIntent::MoveRobber:
        result = m_game->MoveRobber(player, HexId{target});
        break;
    case PlayerIntent::EndTurn:
        result = m_game->EndTurn(player);
        break;
    case PlayerIntent::PlayRoadBuilding:
    case PlayerIntent::PlayYearOfPlenty:
    case PlayerIntent::PlayMonopoly:
    case PlayerIntent::Trade:
        break;
    }
    ReportResult(labels::ForIntent(intent), result);
}

void LogicGameConnection::PlayRoadBuilding(int firstEdgeId, std::optional<int> secondEdgeId)
{
    std::optional<EdgeId> second;
    if (secondEdgeId)
    {
        second = EdgeId{*secondEdgeId};
    }
    ReportResult(labels::ForIntent(PlayerIntent::PlayRoadBuilding),
                 m_game->PlayRoadBuilding(GetCurrentPlayerId(), EdgeId{firstEdgeId}, second));
}

void LogicGameConnection::PlayYearOfPlenty(Resource first, Resource second)
{
    ReportResult(labels::ForIntent(PlayerIntent::PlayYearOfPlenty),
                 m_game->PlayYearOfPlenty(GetCurrentPlayerId(), ToResourceType(first), ToResourceType(second)));
}

void LogicGameConnection::PlayMonopoly(Resource resource)
{
    ReportResult(labels::ForIntent(PlayerIntent::PlayMonopoly),
                 m_game->PlayMonopoly(GetCurrentPlayerId(), ToResourceType(resource)));
}

void LogicGameConnection::DiscardCards(int playerIndex, const ResourceCounts& cards)
{
    ReportResult("Discard", m_game->DiscardCards(ToPlayerId(playerIndex), ToResourceBundle(cards)));
}

void LogicGameConnection::StealFrom(int victimIndex)
{
    ReportResult("Steal", m_game->StealFrom(GetCurrentPlayerId(), ToPlayerId(victimIndex)));
}

void LogicGameConnection::TradeWithBank(Resource give, Resource receive)
{
    ReportResult("Bank trade",
                 m_game->TradeWithBank(GetCurrentPlayerId(), ToResourceType(give), ToResourceType(receive)));
}

void LogicGameConnection::ProposeTrade(const ResourceCounts& given, const ResourceCounts& asked)
{
    const CatanGame::TradeOffer offer{GetCurrentPlayerId(), ToResourceBundle(given), ToResourceBundle(asked)};
    ReportResult("Trade offer", m_game->ProposeTrade(GetCurrentPlayerId(), offer));
}

void LogicGameConnection::AnswerTrade(int playerIndex, bool accepts)
{
    const PlayerId player = ToPlayerId(playerIndex);
    if (!accepts)
    {
        PublishEvent(player, std::format("{} rejected the offer.", GetName(player)));
    }
    ReportResult(accepts ? "Accept trade" : "Reject trade",
                 accepts ? m_game->AcceptTrade(player) : m_game->RejectTrade(player));
}

void LogicGameConnection::OnBuildingBuilt(PlayerId playerId, BuildingType type, const VertexId&)
{
    const BuildingKind kind = type == BuildingType::CITY ? BuildingKind::City : BuildingKind::Settlement;
    PublishEvent(playerId, std::format("{} built a {}.", GetName(playerId), labels::ForBuilding(kind)));
}

void LogicGameConnection::OnRoadBuilt(PlayerId playerId, const EdgeId&)
{
    PublishEvent(playerId, std::format("{} built a road.", GetName(playerId)));
}

void LogicGameConnection::OnRobberMoved(PlayerId playerId, const HexId& hex)
{
    const Terrain terrain = ToTerrain(m_game->GetBoard().GetTerrain(hex));
    PublishEvent(playerId, std::format("{} moved the robber to the {}.", GetName(playerId), labels::ForTerrain(terrain)));
}

void LogicGameConnection::OnStolenFrom(PlayerId playerId, PlayerId stealFrom, ResourceType)
{
    PublishEvent(playerId, std::format("{} stole a card from {}.", GetName(playerId), GetName(stealFrom)));
}

void LogicGameConnection::OnCardsDiscarded(PlayerId playerId, const ResourceBundle& discarded)
{
    PublishEvent(playerId, std::format("{} discarded {} cards.", GetName(playerId), CountCards(discarded)));
}

void LogicGameConnection::OnDiceRolled(PlayerId playerId, CatanGame::DiceRoll rolled)
{
    PublishEvent(playerId, std::format("{} rolled {} + {} = {}.", GetName(playerId), rolled.first, rolled.second,
                                       rolled.Total()));
}

void LogicGameConnection::OnTurnChanged(PlayerId newPlayerId)
{
    RefreshSnapshot();
    const int playerIndex = ToPlayerIndex(newPlayerId);
    NotifyListeners([playerIndex](IGameListener& listener) { listener.OnTurnChanged(playerIndex); });
}

void LogicGameConnection::OnDevCardDrawn(PlayerId playerId, DevCardType)
{
    PublishEvent(playerId, std::format("{} bought a development card.", GetName(playerId)));
}

void LogicGameConnection::OnDevCardPlayed(PlayerId playerId, DevCardType type)
{
    PublishEvent(playerId, std::format("{} played {}.", GetName(playerId),
                                       labels::ForDevelopmentCard(ToDevelopmentCard(type))));
}

void LogicGameConnection::OnResourceDistributed(PlayerId playerId, const ResourceBundle& received)
{
    PublishEvent(playerId, std::format("{} received {}.", GetName(playerId), DescribeBundle(received)));
}

void LogicGameConnection::OnTradeProposed(const CatanGame::TradeOffer& offer)
{
    PublishEvent(offer.proposer, std::format("{} offers {} for {}.", GetName(offer.proposer),
                                             DescribeBundle(offer.fromProposer), DescribeBundle(offer.fromTarget)));
}

void LogicGameConnection::OnTradeCompleted(const CatanGame::TradeOffer& offer)
{
    PublishEvent(offer.proposer, std::format("{} traded {} for {}.", GetName(offer.proposer),
                                             DescribeBundle(offer.fromProposer), DescribeBundle(offer.fromTarget)));
}

void LogicGameConnection::OnTradeRejected(const CatanGame::TradeOffer& offer,
                                          const std::vector<PlayerId>& remainingPlayers)
{
    PublishEvent(offer.proposer, remainingPlayers.empty()
                                     ? std::format("Nobody accepted {}'s offer.", GetName(offer.proposer))
                                     : std::string());
}

void LogicGameConnection::OnLongestRoadChanged(PlayerId playerId)
{
    PublishEvent(playerId, std::format("{} now has the longest road.", GetName(playerId)));
}

void LogicGameConnection::OnLargestArmyChanged(PlayerId playerId)
{
    PublishEvent(playerId, std::format("{} now has the largest army.", GetName(playerId)));
}

void LogicGameConnection::OnGameWon(PlayerId playerId)
{
    PublishEvent(playerId, std::format("{} wins the game!", GetName(playerId)));
}

void LogicGameConnection::OnPhaseChanged(GamePhase)
{
    PublishEvent(std::nullopt, std::string());
}

void LogicGameConnection::RefreshSnapshot()
{
    GameSnapshot snapshot;
    const IBoard& board = m_game->GetBoard();

    for (int index = 0; index < IBoard::HEX_COUNT; ++index)
    {
        const HexId hex{index};
        TileSnapshot tile;
        tile.coord = GetHexCoord(index);
        tile.terrain = ToTerrain(board.GetTerrain(hex));
        tile.numberToken = board.GetNumberToken(hex).value_or(0);
        const auto corners = board.GetVerticesOfHex(hex);
        const auto sides = board.GetEdgesOfHex(hex);
        for (int i = 0; i < kHexSideCount; ++i)
        {
            tile.cornerIds[static_cast<std::size_t>(i)] = corners[static_cast<std::size_t>(i)].id;
            tile.sideIds[static_cast<std::size_t>(i)] = sides[static_cast<std::size_t>(i)].id;
        }
        snapshot.tiles.push_back(tile);
    }
    for (const CatanGame::Harbor& harbor : m_game->GetHarbors())
    {
        snapshot.harbors.push_back({harbor.hex.id, harbor.side, ToHarborKind(harbor.type)});
    }
    snapshot.robberTileIndex = board.GetRobberHex().id;

    for (int index = 0; index < IBoard::VERTEX_COUNT; ++index)
    {
        const VertexId vertex{index};
        const std::optional<PlayerId> owner = board.GetBuildingOwner(vertex);
        const std::optional<BuildingType> type = board.GetBuildingType(vertex);
        if (owner && type)
        {
            const BuildingKind kind = *type == BuildingType::CITY ? BuildingKind::City : BuildingKind::Settlement;
            snapshot.buildings.push_back({index, ToPlayerIndex(*owner), kind});
        }
    }
    for (int index = 0; index < IBoard::EDGE_COUNT; ++index)
    {
        if (const std::optional<PlayerId> owner = board.GetRoadOwner(EdgeId{index}))
        {
            snapshot.roads.push_back({index, ToPlayerIndex(*owner)});
        }
    }

    for (std::size_t index = 0; index < m_playerIds.size(); ++index)
    {
        const PlayerId id = m_playerIds[index];
        const CatanGame::IPlayer& logicPlayer = m_game->GetPlayer(id);
        PlayerSnapshot player;
        player.name = m_game->GetPlayerName(id);
        player.color = static_cast<PlayerColor>(index);
        player.victoryPoints = m_game->GetVisiblePoints(id);
        player.resources = ToResourceCounts(logicPlayer.Hand());
        for (int card = 0; card < kDevelopmentCardTypeCount; ++card)
        {
            player.developmentCards[static_cast<std::size_t>(card)] =
                logicPlayer.DevCardCount(kDevelopmentCardTypes[static_cast<std::size_t>(card)]);
        }
        player.remainingRoads = logicPlayer.RoadsLeft();
        player.remainingSettlements = logicPlayer.SettlementsLeft();
        player.remainingCities = logicPlayer.CitiesLeft();
        player.knights = logicPlayer.KnightsPlayed();
        player.longestRoadLength = board.GetLongestRoadLength(id);
        snapshot.players.push_back(player);
    }

    snapshot.currentPlayerIndex = ToPlayerIndex(m_game->GetCurrentPlayer());
    if (const auto holder = m_game->GetLongestRoadHolder())
    {
        snapshot.longestRoadHolderIndex = ToPlayerIndex(*holder);
    }
    if (const auto holder = m_game->GetLargestArmyHolder())
    {
        snapshot.largestArmyHolderIndex = ToPlayerIndex(*holder);
    }
    if (const auto winner = m_game->GetWinner())
    {
        snapshot.winnerIndex = ToPlayerIndex(*winner);
    }
    const GamePhase phase = m_game->GetPhase();
    snapshot.turnStep = ToTurnStep(phase);
    snapshot.lastRoll = m_game->GetLastRoll();

    for (const PlayerId id : m_game->GetPlayersToDiscard())
    {
        snapshot.discardRequests.push_back({ToPlayerIndex(id), m_game->GetCardsToDiscard(id)});
    }
    if (phase == GamePhase::STEAL)
    {
        for (const PlayerId id : m_game->GetStealCandidates(board.GetRobberHex()))
        {
            snapshot.stealCandidates.push_back(ToPlayerIndex(id));
        }
    }
    if (const auto offer = m_game->GetPendingTrade())
    {
        TradeSnapshot trade;
        trade.proposerIndex = ToPlayerIndex(offer->proposer);
        trade.given = ToResourceCounts(offer->fromProposer);
        trade.asked = ToResourceCounts(offer->fromTarget);
        for (const PlayerId id : m_game->GetPlayersWhoCanAnswerTrade())
        {
            trade.answeringPlayers.push_back(ToPlayerIndex(id));
        }
        snapshot.pendingTrade = trade;
    }
    m_snapshot = std::move(snapshot);
}

void LogicGameConnection::PublishEvent(std::optional<PlayerId> player, const std::string& text)
{
    RefreshSnapshot();
    if (!text.empty())
    {
        const std::optional<int> playerIndex =
            player ? std::optional<int>(ToPlayerIndex(*player)) : std::optional<int>();
        NotifyListeners([&](IGameListener& listener) { listener.OnGameEvent(playerIndex, text); });
    }
    NotifyListeners([](IGameListener& listener) { listener.OnGameChanged(); });
}

void LogicGameConnection::ReportResult(const std::string& action, ActionResult result)
{
    PublishEvent(std::nullopt, std::string());
    if (result != ActionResult::OK)
    {
        const std::string reason = DescribeResult(result);
        NotifyListeners([&](IGameListener& listener) { listener.OnActionRejected(action, reason); });
    }
}

void LogicGameConnection::NotifyListeners(const std::function<void(IGameListener&)>& notify) const
{
    const std::vector<IGameListener*> listeners = m_listeners;
    for (IGameListener* listener : listeners)
    {
        notify(*listener);
    }
}

PlayerId LogicGameConnection::GetCurrentPlayerId() const
{
    return m_game->GetCurrentPlayer();
}

PlayerId LogicGameConnection::ToPlayerId(int playerIndex) const
{
    return m_playerIds.at(static_cast<std::size_t>(playerIndex));
}

int LogicGameConnection::ToPlayerIndex(PlayerId playerId) const
{
    const auto found = std::ranges::find(m_playerIds, playerId);
    if (found == m_playerIds.end())
    {
        throw std::out_of_range("Unknown player id");
    }
    return static_cast<int>(found - m_playerIds.begin());
}

std::string LogicGameConnection::GetName(PlayerId playerId) const
{
    return m_game->GetPlayerName(playerId);
}

} // namespace catan::ui
