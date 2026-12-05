#include "TestPrinters.h"
#include "api/GameFactory.h"
#include "economy/Costs.h"
#include "economy/ResourceOps.h"
#include "mocks/MockDice.h"
#include "mocks/MockGameObserver.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace CatanGame;
using ::testing::_;
using ::testing::AnyNumber;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace
{
constexpr PlayerId P1{1};
constexpr PlayerId P2{2};
constexpr PlayerId P3{3};
constexpr PlayerId UNKNOWN{9};
constexpr std::uint32_t SEED = 42;
constexpr int PRODUCING_ROLLS[] = {2, 3, 4, 5, 6, 8, 9, 10, 11, 12};

DiceRoll RollOf(int total)
{
    const int first = total > 7 ? 6 : 1;
    return {first, total - first};
}

std::optional<ResourceType> ResourceOfTerrain(TerrainType terrain)
{
    switch (terrain)
    {
    case TerrainType::FOREST:
        return ResourceType::WOOD;
    case TerrainType::HILLS:
        return ResourceType::BRICK;
    case TerrainType::PASTURE:
        return ResourceType::SHEEP;
    case TerrainType::FIELDS:
        return ResourceType::WHEAT;
    case TerrainType::MOUNTAINS:
        return ResourceType::ORE;
    case TerrainType::DESERT:
        return std::nullopt;
    }
    return std::nullopt;
}

std::optional<ResourceType> ResourceOfPort(PortType port)
{
    switch (port)
    {
    case PortType::WOOD:
        return ResourceType::WOOD;
    case PortType::BRICK:
        return ResourceType::BRICK;
    case PortType::SHEEP:
        return ResourceType::SHEEP;
    case PortType::WHEAT:
        return ResourceType::WHEAT;
    case PortType::ORE:
        return ResourceType::ORE;
    case PortType::GENERIC:
        return std::nullopt;
    }
    return std::nullopt;
}

struct TestGame
{
    std::unique_ptr<IGame> game;
    NiceMock<MockDice>* dice;
};

TestGame MakeGame(std::vector<std::string> names = {"Ana", "Ion", "Maria"}, std::uint32_t seed = SEED,
                  std::vector<DevCardType> devCards = {})
{
    auto dice = std::make_unique<NiceMock<MockDice>>();
    NiceMock<MockDice>* raw = dice.get();
    return {GameFactory::CreateGame(std::move(names), seed, std::move(dice), std::move(devCards)), raw};
}

std::optional<EdgeId> FreeEdgeAt(const IGame& game, PlayerId player, VertexId vertex)
{
    for (EdgeId edge : game.GetBoard().GetEdgesOfVertex(vertex))
        if (game.GetBoard().CanPlaceRoad(player, edge) == ActionResult::OK)
            return edge;
    return std::nullopt;
}

VertexId PlaceSetupPair(IGame& game)
{
    const PlayerId player = game.GetCurrentPlayer();
    const VertexId vertex = game.GetBoard().GetLegalSettlementVertices(player, false).front();
    EXPECT_EQ(game.BuildSettlement(player, vertex), ActionResult::OK);
    const std::optional<EdgeId> edge = FreeEdgeAt(game, player, vertex);
    EXPECT_TRUE(edge.has_value());
    if (edge)
    {
        EXPECT_EQ(game.BuildRoad(player, *edge), ActionResult::OK);
    }
    return vertex;
}

void FinishSetup(IGame& game)
{
    for (int step = 0; step < 8 && game.GetPhase() == GamePhase::SETUP; ++step)
        PlaceSetupPair(game);
    ASSERT_EQ(game.GetPhase(), GamePhase::ROLL_DICE);
}

TestGame GameAfterSetup(std::vector<std::string> names = {"Ana", "Ion", "Maria"})
{
    TestGame t = MakeGame(std::move(names));
    FinishSetup(*t.game);
    return t;
}

void Roll(TestGame& t, int total)
{
    ON_CALL(*t.dice, Roll()).WillByDefault(Return(RollOf(total)));
    ASSERT_EQ(t.game->RollDice(t.game->GetCurrentPlayer()), ActionResult::OK);
}

ResourceBundle Hand(const IGame& game, PlayerId player)
{
    return game.GetPlayer(player).Hand();
}

int TotalCards(const IGame& game)
{
    int total = 0;
    for (PlayerId player : game.GetPlayers())
        total += game.GetPlayer(player).HandSize();
    return total;
}

ResourceBundle ExpectedProduction(const IBoard& board, PlayerId player, int roll)
{
    ResourceBundle expected;
    for (int index = 0; index < IBoard::HEX_COUNT; ++index)
    {
        const HexId hex{index};
        if (hex == board.GetRobberHex() || board.GetNumberToken(hex) != roll)
            continue;
        const std::optional<ResourceType> resource = ResourceOfTerrain(board.GetTerrain(hex));
        if (!resource)
            continue;
        for (VertexId vertex : board.GetVerticesOfHex(hex))
            if (board.GetBuildingOwner(vertex) == player)
            {
                const int amount = board.GetBuildingType(vertex) == BuildingType::CITY ? 2 : 1;
                expected = ResourceOps::Add(expected, ResourceOps::Single(*resource, amount));
            }
    }
    return expected;
}

std::vector<VertexId> BuildingsOf(const IBoard& board, PlayerId player)
{
    std::vector<VertexId> vertices;
    for (int index = 0; index < IBoard::VERTEX_COUNT; ++index)
        if (board.GetBuildingOwner(VertexId{index}) == player)
            vertices.push_back(VertexId{index});
    return vertices;
}

std::optional<ResourceType> AnyResourceIn(const ResourceBundle& hand)
{
    for (ResourceType type : ALL_RESOURCE_TYPES)
        if (ResourceOps::Get(hand, type) > 0)
            return type;
    return std::nullopt;
}

std::optional<ResourceType> AnyResourceMissingFrom(const ResourceBundle& hand)
{
    for (ResourceType type : ALL_RESOURCE_TYPES)
        if (ResourceOps::Get(hand, type) == 0)
            return type;
    return std::nullopt;
}

ResourceBundle FirstCards(const ResourceBundle& hand, int count)
{
    ResourceBundle picked;
    for (ResourceType type : ALL_RESOURCE_TYPES)
        while (count > 0 && ResourceOps::Get(picked, type) < ResourceOps::Get(hand, type))
        {
            picked = ResourceOps::Add(picked, ResourceOps::Single(type));
            --count;
        }
    return picked;
}

// Trades towards the cards `cost` needs, giving only cards it does not need: 4:1 with the bank, or else 1:1 with
// another player who has the card.
bool TradeTowards(IGame& game, PlayerId player, const ResourceBundle& cost)
{
    for (int guard = 0; guard < 20 && !ResourceOps::Contains(Hand(game, player), cost); ++guard)
    {
        const ResourceBundle hand = Hand(game, player);
        bool traded = false;
        for (ResourceType need : ALL_RESOURCE_TYPES)
        {
            if (traded || ResourceOps::Get(hand, need) >= ResourceOps::Get(cost, need))
                continue;
            for (ResourceType give : ALL_RESOURCE_TYPES)
                if (!traded && give != need && ResourceOps::Get(hand, give) - ResourceOps::Get(cost, give) >= 4)
                    traded = game.TradeWithBank(player, give, need) == ActionResult::OK;
            for (ResourceType give : ALL_RESOURCE_TYPES)
            {
                if (traded || give == need || ResourceOps::Get(hand, give) - ResourceOps::Get(cost, give) < 1)
                    continue;
                for (PlayerId other : game.GetPlayers())
                {
                    if (traded || other == player || ResourceOps::Get(Hand(game, other), need) == 0)
                        continue;
                    const TradeOffer offer{player, ResourceOps::Single(give), ResourceOps::Single(need)};
                    if (game.ProposeTrade(player, offer) != ActionResult::OK)
                        continue;
                    traded = game.AcceptTrade(other) == ActionResult::OK;
                    for (PlayerId answering : game.GetPlayersWhoCanAnswerTrade())
                        game.RejectTrade(answering);
                }
            }
        }
        if (!traded)
            return false;
    }
    return ResourceOps::Contains(Hand(game, player), cost);
}

// Plays whole turns with producing rolls (never a 7) until `player` is in MAIN and `ready` is true.
bool PlayUntil(TestGame& t, PlayerId player, const std::function<bool()>& ready, int maxTurns = 300)
{
    for (int turn = 0; turn < maxTurns; ++turn)
    {
        Roll(t, PRODUCING_ROLLS[turn % 10]);
        if (t.game->GetCurrentPlayer() == player && ready())
            return true;
        t.game->EndTurn(t.game->GetCurrentPlayer());
    }
    return false;
}

bool PlayUntilAffords(TestGame& t, PlayerId player, const ResourceBundle& cost)
{
    return PlayUntil(t, player, [&] { return TradeTowards(*t.game, player, cost); });
}

// Ends turns (rolling for the other players) until it is `player`'s turn, before the roll.
void PassTo(TestGame& t, PlayerId player)
{
    if (t.game->GetPhase() == GamePhase::MAIN)
        t.game->EndTurn(t.game->GetCurrentPlayer());
    for (int guard = 0; guard < 8 && t.game->GetCurrentPlayer() != player; ++guard)
    {
        Roll(t, 2);
        t.game->EndTurn(t.game->GetCurrentPlayer());
    }
    ASSERT_EQ(t.game->GetCurrentPlayer(), player);
    ASSERT_EQ(t.game->GetPhase(), GamePhase::ROLL_DICE);
}

std::optional<HexId> HexWith(const IGame& game, const std::function<bool(const std::vector<PlayerId>&)>& wanted)
{
    for (int index = 0; index < IBoard::HEX_COUNT; ++index)
    {
        const HexId hex{index};
        if (hex != game.GetBoard().GetRobberHex() && wanted(game.GetBoard().GetPlayersAdjacentToHex(hex)))
            return hex;
    }
    return std::nullopt;
}

bool Has(const std::vector<PlayerId>& players, PlayerId player)
{
    return std::ranges::find(players, player) != players.end();
}

// Buys development cards on P1's turns until P1 holds `count` knights.
bool BuyKnights(TestGame& t, int count, int maxTurns)
{
    return PlayUntil(t, P1, [&] {
        while (t.game->GetPlayer(P1).DevCardCount(DevCardType::KNIGHT) < count &&
               TradeTowards(*t.game, P1, Costs::DEVELOPMENT_CARD))
            t.game->BuyDevCard(P1);
        return t.game->GetPlayer(P1).DevCardCount(DevCardType::KNIGHT) >= count;
    }, maxTurns);
}

std::optional<HexId> EmptyHex(const IGame& game)
{
    return HexWith(game, [](const std::vector<PlayerId>& players) { return players.empty(); });
}

// Like PlayUntil, but every 33rd roll is a 7: players over the hand limit discard back to the bank, so it never
// runs dry. The robber goes to a hex without buildings whenever there is one.
bool PlayUntilWithSevens(TestGame& t, PlayerId player, const std::function<bool()>& ready, int maxTurns = 2000)
{
    for (int turn = 0; turn < maxTurns; ++turn)
    {
        if (t.game->GetPhase() == GamePhase::ROLL_DICE)
            Roll(t, turn % 33 == 32 ? 7 : PRODUCING_ROLLS[turn % 10]);
        const PlayerId current = t.game->GetCurrentPlayer();
        if (t.game->GetPhase() == GamePhase::DISCARD_CARDS)
        {
            for (PlayerId discarding : t.game->GetPlayersToDiscard())
                t.game->DiscardCards(discarding,
                                     FirstCards(Hand(*t.game, discarding), t.game->GetCardsToDiscard(discarding)));
        }
        if (t.game->GetPhase() == GamePhase::MOVE_ROBBER)
        {
            const std::optional<HexId> empty = HexWith(*t.game, [](const std::vector<PlayerId>& players) {
                return players.empty();
            });
            t.game->MoveRobber(current, empty ? *empty : t.game->GetValidRobberHexes(current).front());
        }
        if (t.game->GetPhase() == GamePhase::STEAL)
            t.game->StealFrom(current, t.game->GetStealCandidates(t.game->GetBoard().GetRobberHex()).front());
        if (current == player && ready())
            return true;
        t.game->EndTurn(current);
    }
    return false;
}

bool AffordWithSevens(TestGame& t, PlayerId player, const ResourceBundle& cost)
{
    return PlayUntilWithSevens(t, player, [&] { return TradeTowards(*t.game, player, cost); });
}

// Buys development cards on `player`'s turns until they hold one of `type`.
bool BuyCard(TestGame& t, PlayerId player, DevCardType type)
{
    return PlayUntilWithSevens(t, player, [&] {
        if (t.game->GetPlayer(player).DevCardCount(type) == 0 && TradeTowards(*t.game, player, Costs::DEVELOPMENT_CARD))
            t.game->BuyDevCard(player);
        return t.game->GetPlayer(player).DevCardCount(type) > 0;
    });
}


// A chain of `length` free edges starting at `start`, never through `avoid` or a vertex another player built on.
std::vector<EdgeId> PlanRoad(const IBoard& board, PlayerId player, VertexId start, int length,
                             std::vector<VertexId> avoid)
{
    std::vector<EdgeId> path;
    std::function<bool(VertexId)> extend = [&](VertexId at) {
        if (static_cast<int>(path.size()) == length)
            return true;
        for (EdgeId edge : board.GetEdgesOfVertex(at))
        {
            if (board.GetRoadOwner(edge))
                continue;
            const auto [first, second] = board.GetEndpoints(edge);
            const VertexId next = first == at ? second : first;
            const std::optional<PlayerId> owner = board.GetBuildingOwner(next);
            if (std::ranges::find(avoid, next) != avoid.end() || (owner && *owner != player))
                continue;
            path.push_back(edge);
            avoid.push_back(next);
            if (extend(next))
                return true;
            path.pop_back();
            avoid.pop_back();
        }
        return false;
    };
    avoid.push_back(start);
    return extend(start) ? path : std::vector<EdgeId>{};
}

// The vertex at the other end of `edge` from `from`.
VertexId OtherEnd(const IBoard& board, EdgeId edge, VertexId from)
{
    const auto [first, second] = board.GetEndpoints(edge);
    return first == from ? second : first;
}

// Shortest chain of free edges from `player`'s roads to `target`, avoiding `avoid` and other players' buildings.
std::vector<EdgeId> PathToVertex(const IBoard& board, PlayerId player, VertexId target, const std::vector<VertexId>& avoid)
{
    std::vector<std::optional<EdgeId>> cameBy(IBoard::VERTEX_COUNT);
    std::vector<bool> seen(IBoard::VERTEX_COUNT, false);
    std::vector<VertexId> queue;
    for (int index = 0; index < IBoard::EDGE_COUNT; ++index)
        if (board.GetRoadOwner(EdgeId{index}) == player)
            for (VertexId end : board.GetEndpoints(EdgeId{index}))
                if (!seen[static_cast<std::size_t>(end.id)])
                {
                    seen[static_cast<std::size_t>(end.id)] = true;
                    queue.push_back(end);
                }
    for (std::size_t head = 0; head < queue.size(); ++head)
    {
        const VertexId at = queue[head];
        if (at == target)
            break;
        for (EdgeId edge : board.GetEdgesOfVertex(at))
        {
            if (board.GetRoadOwner(edge))
                continue;
            const VertexId next = OtherEnd(board, edge, at);
            const std::optional<PlayerId> owner = board.GetBuildingOwner(next);
            const bool blocked = (owner && *owner != player) ||
                                 (next != target && std::ranges::find(avoid, next) != avoid.end());
            if (seen[static_cast<std::size_t>(next.id)] || blocked)
                continue;
            seen[static_cast<std::size_t>(next.id)] = true;
            cameBy[static_cast<std::size_t>(next.id)] = edge;
            queue.push_back(next);
        }
    }
    std::vector<EdgeId> path;
    for (VertexId at = target; cameBy[static_cast<std::size_t>(at.id)];)
    {
        const EdgeId edge = *cameBy[static_cast<std::size_t>(at.id)];
        path.insert(path.begin(), edge);
        at = OtherEnd(board, edge, at);
    }
    return path;
}

// One of `player`'s roads, `back` to `front`, plus `edges`: a free chain continuing from `front`.
struct RoadExtension
{
    VertexId back;
    VertexId front;
    std::vector<EdgeId> edges;
};

std::optional<RoadExtension> ExtendOwnRoad(const IBoard& board, PlayerId player, int length)
{
    for (int index = 0; index < IBoard::EDGE_COUNT; ++index)
    {
        if (board.GetRoadOwner(EdgeId{index}) != player)
            continue;
        const auto [first, second] = board.GetEndpoints(EdgeId{index});
        for (const auto& [back, front] : {std::pair{first, second}, std::pair{second, first}})
        {
            std::vector<EdgeId> edges = PlanRoad(board, player, front, length, {back});
            if (!edges.empty())
                return RoadExtension{back, front, edges};
        }
    }
    return std::nullopt;
}

void BuildRoadsAlong(TestGame& t, PlayerId player, const std::vector<EdgeId>& edges)
{
    for (EdgeId edge : edges)
    {
        ASSERT_TRUE(AffordWithSevens(t, player, Costs::ROAD));
        ASSERT_EQ(t.game->BuildRoad(player, edge), ActionResult::OK);
    }
}

std::optional<ResourceType> ResourceOthersHaveMostOf(const IGame& game, PlayerId player)
{
    std::optional<ResourceType> best;
    int bestCount = 0;
    for (ResourceType type : ALL_RESOURCE_TYPES)
    {
        int count = 0;
        for (PlayerId other : game.GetPlayers())
            if (other != player)
                count += ResourceOps::Get(Hand(game, other), type);
        if (count > bestCount)
        {
            best = type;
            bestCount = count;
        }
    }
    return best;
}

// Player 1's chain that an opponent can cut with one settlement: the chain stays at least as long as the opponent's
// roads until the cut (a tie keeps the title), and the cut leaves only pieces shorter than the opponent's road
// (or than 5, if that road is shorter than 5).
struct CutPlan
{
    RoadExtension chain;
    VertexId cut;
    PlayerId breaker;
    std::vector<EdgeId> path;
};

std::optional<CutPlan> FindCut(const IBoard& board)
{
    for (int length = 4; length <= 10; ++length)
    {
        const std::optional<RoadExtension> extension = ExtendOwnRoad(board, P1, length);
        if (!extension)
            continue;
        std::vector<VertexId> chain{extension->back, extension->front};
        for (EdgeId edge : extension->edges)
            chain.push_back(OtherEnd(board, edge, chain.back()));
        const int chainEdges = length + 1;
        for (PlayerId opponent : {P2, P3})
            for (int middle = 1; middle < chainEdges; ++middle)
            {
                const VertexId vertex = chain[static_cast<std::size_t>(middle)];
                if (board.CanPlaceSettlement(opponent, vertex, false) != ActionResult::OK)
                    continue;
                const std::vector<EdgeId> path = PathToVertex(board, opponent, vertex, chain);
                const int opponentLength = static_cast<int>(path.size()) + 1;
                const int longestPiece = std::max(middle, chainEdges - middle);
                if (!path.empty() && opponentLength <= chainEdges && longestPiece < std::max(opponentLength, 5))
                    return CutPlan{*extension, vertex, opponent, path};
            }
    }
    return std::nullopt;
}

int DevCardTotal(const IPlayer& player)
{
    int total = 0;
    for (DevCardType type : {DevCardType::KNIGHT, DevCardType::VICTORY_POINT, DevCardType::ROAD_BUILDING,
                             DevCardType::YEAR_OF_PLENTY, DevCardType::MONOPOLY})
        total += player.DevCardCount(type);
    return total;
}
} // namespace

#pragma region Creating a game

TEST(GameTests, NewGameStartsInSetupWithTheFirstPlayer)
{
    TestGame t = MakeGame();
    EXPECT_EQ(t.game->GetPhase(), GamePhase::SETUP);
    EXPECT_EQ(t.game->GetCurrentPlayer(), P1);
}

TEST(GameTests, NewGameHasNoRollTitlesOrWinner)
{
    TestGame t = MakeGame();
    EXPECT_FALSE(t.game->GetLastRoll().has_value());
    EXPECT_FALSE(t.game->GetLongestRoadHolder().has_value());
    EXPECT_FALSE(t.game->GetLargestArmyHolder().has_value());
    EXPECT_FALSE(t.game->GetWinner().has_value());
}

TEST(GameTests, FactoryRefusesTwoOrFivePlayers)
{
    EXPECT_THROW(GameFactory::CreateGame({"Ana", "Ion"}, SEED), std::invalid_argument);
    EXPECT_THROW(GameFactory::CreateGame({"A", "B", "C", "D", "E"}, SEED), std::invalid_argument);
}

TEST(GameTests, PlayersAndNamesKeepTheGivenOrder)
{
    TestGame t = MakeGame({"Ana", "Ion", "Maria", "Dan"});
    EXPECT_EQ(t.game->GetPlayers(), (std::vector<PlayerId>{P1, P2, P3, PlayerId{4}}));
    EXPECT_EQ(t.game->GetPlayerName(P1), "Ana");
    EXPECT_EQ(t.game->GetPlayerName(PlayerId{4}), "Dan");
}

TEST(GameTests, QueriesWithAnUnknownPlayerThrow)
{
    TestGame t = MakeGame();
    EXPECT_THROW(t.game->GetPlayerName(UNKNOWN), std::out_of_range);
    EXPECT_THROW(t.game->GetPlayer(UNKNOWN), std::out_of_range);
    EXPECT_THROW(t.game->GetVisiblePoints(UNKNOWN), std::out_of_range);
}

TEST(GameTests, SameSeedGivesTheSameBoard)
{
    TestGame a = MakeGame();
    TestGame b = MakeGame();
    for (int index = 0; index < IBoard::HEX_COUNT; ++index)
    {
        EXPECT_EQ(a.game->GetBoard().GetTerrain(HexId{index}), b.game->GetBoard().GetTerrain(HexId{index}));
        EXPECT_EQ(a.game->GetBoard().GetNumberToken(HexId{index}), b.game->GetBoard().GetNumberToken(HexId{index}));
    }
}

#pragma endregion

#pragma region Setup

TEST(GameTests, SetupFollowsTheSnakeOrderWithThreePlayers)
{
    TestGame t = MakeGame();
    std::vector<PlayerId> order;
    while (t.game->GetPhase() == GamePhase::SETUP && order.size() < 8)
    {
        order.push_back(t.game->GetCurrentPlayer());
        PlaceSetupPair(*t.game);
    }
    EXPECT_EQ(order, (std::vector<PlayerId>{P1, P2, P3, P3, P2, P1}));
}

TEST(GameTests, SetupFollowsTheSnakeOrderWithFourPlayers)
{
    TestGame t = MakeGame({"Ana", "Ion", "Maria", "Dan"});
    std::vector<PlayerId> order;
    while (t.game->GetPhase() == GamePhase::SETUP && order.size() < 10)
    {
        order.push_back(t.game->GetCurrentPlayer());
        PlaceSetupPair(*t.game);
    }
    const PlayerId P4{4};
    EXPECT_EQ(order, (std::vector<PlayerId>{P1, P2, P3, P4, P4, P3, P2, P1}));
}

TEST(GameTests, AfterSetupTheFirstPlayerRolls)
{
    TestGame t = GameAfterSetup();
    EXPECT_EQ(t.game->GetPhase(), GamePhase::ROLL_DICE);
    EXPECT_EQ(t.game->GetCurrentPlayer(), P1);
}

TEST(GameTests, SetupRoadBeforeTheSettlementIsRefused)
{
    TestGame t = MakeGame();
    const VertexId vertex = t.game->GetBoard().GetLegalSettlementVertices(P1, false).front();
    const EdgeId edge = t.game->GetBoard().GetEdgesOfVertex(vertex).front();
    EXPECT_EQ(t.game->BuildRoad(P1, edge), ActionResult::SETTLEMENT_EXPECTED);
}

TEST(GameTests, SetupSecondSettlementBeforeTheRoadIsRefused)
{
    TestGame t = MakeGame();
    const std::vector<VertexId> legal = t.game->GetBoard().GetLegalSettlementVertices(P1, false);
    ASSERT_EQ(t.game->BuildSettlement(P1, legal.front()), ActionResult::OK);
    const std::vector<VertexId> stillLegal = t.game->GetBoard().GetLegalSettlementVertices(P1, false);
    EXPECT_EQ(t.game->BuildSettlement(P1, stillLegal.front()), ActionResult::ROAD_EXPECTED);
}

TEST(GameTests, SetupPlacementByTheWrongPlayerIsRefused)
{
    TestGame t = MakeGame();
    const VertexId vertex = t.game->GetBoard().GetLegalSettlementVertices(P2, false).front();
    EXPECT_EQ(t.game->BuildSettlement(P2, vertex), ActionResult::NOT_YOUR_TURN);
    EXPECT_EQ(t.game->BuildSettlement(UNKNOWN, vertex), ActionResult::INVALID_PLAYER);
    EXPECT_FALSE(t.game->GetBoard().GetBuildingOwner(vertex).has_value());
}

TEST(GameTests, SecondSetupRoadMustTouchTheSettlementJustPlaced)
{
    TestGame t = MakeGame();
    const VertexId first = PlaceSetupPair(*t.game);
    for (int step = 0; step < 4; ++step)
        PlaceSetupPair(*t.game);
    ASSERT_EQ(t.game->GetCurrentPlayer(), P1);
    const VertexId second = t.game->GetBoard().GetLegalSettlementVertices(P1, false).front();
    ASSERT_EQ(t.game->BuildSettlement(P1, second), ActionResult::OK);

    const std::optional<EdgeId> nearFirst = FreeEdgeAt(*t.game, P1, first);
    ASSERT_TRUE(nearFirst.has_value());
    EXPECT_EQ(t.game->BuildRoad(P1, *nearFirst), ActionResult::NOT_CONNECTED);
    EXPECT_FALSE(t.game->GetBoard().GetRoadOwner(*nearFirst).has_value());
}

TEST(GameTests, OnlyTheSecondSetupSettlementGivesResources)
{
    TestGame t = MakeGame();
    for (int step = 0; step < 3; ++step)
        PlaceSetupPair(*t.game);
    EXPECT_EQ(TotalCards(*t.game), 0);

    std::vector<std::pair<PlayerId, VertexId>> secondSettlements;
    while (t.game->GetPhase() == GamePhase::SETUP)
    {
        const PlayerId player = t.game->GetCurrentPlayer();
        secondSettlements.emplace_back(player, PlaceSetupPair(*t.game));
    }
    for (const auto& [player, vertex] : secondSettlements)
    {
        int producingHexes = 0;
        for (HexId hex : t.game->GetBoard().GetHexesOfVertex(vertex))
            if (ResourceOfTerrain(t.game->GetBoard().GetTerrain(hex)))
                ++producingHexes;
        EXPECT_EQ(t.game->GetPlayer(player).HandSize(), producingHexes);
    }
}

TEST(GameTests, AfterSetupEveryPlayerHasTwoPointsAndUsedTheirPieces)
{
    TestGame t = GameAfterSetup();
    for (PlayerId player : t.game->GetPlayers())
    {
        EXPECT_EQ(t.game->GetVisiblePoints(player), 2);
        EXPECT_EQ(t.game->GetPlayer(player).SettlementsLeft(), 3);
        EXPECT_EQ(t.game->GetPlayer(player).RoadsLeft(), 13);
    }
}

TEST(GameTests, OtherActionsAreRefusedDuringSetup)
{
    TestGame t = MakeGame();
    EXPECT_EQ(t.game->RollDice(P1), ActionResult::WRONG_PHASE);
    EXPECT_EQ(t.game->EndTurn(P1), ActionResult::WRONG_PHASE);
    EXPECT_EQ(t.game->BuyDevCard(P1), ActionResult::WRONG_PHASE);
    EXPECT_EQ(t.game->TradeWithBank(P1, ResourceType::WOOD, ResourceType::ORE), ActionResult::WRONG_PHASE);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::SETUP);
}

#pragma endregion

#pragma region Turns

TEST(GameTests, RollingMovesToMainAndKeepsTheRoll)
{
    TestGame t = GameAfterSetup();
    Roll(t, 8);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::MAIN);
    ASSERT_TRUE(t.game->GetLastRoll().has_value());
    EXPECT_EQ(t.game->GetLastRoll()->Total(), 8);
}

TEST(GameTests, RollingByAnotherPlayerIsRefused)
{
    TestGame t = GameAfterSetup();
    EXPECT_EQ(t.game->RollDice(P2), ActionResult::NOT_YOUR_TURN);
    EXPECT_EQ(t.game->RollDice(UNKNOWN), ActionResult::INVALID_PLAYER);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::ROLL_DICE);
}

TEST(GameTests, RollingTwiceInATurnIsRefused)
{
    TestGame t = GameAfterSetup();
    Roll(t, 8);
    EXPECT_EQ(t.game->RollDice(P1), ActionResult::WRONG_PHASE);
}

TEST(GameTests, EndingTheTurnBeforeRollingIsRefused)
{
    TestGame t = GameAfterSetup();
    EXPECT_EQ(t.game->EndTurn(P1), ActionResult::WRONG_PHASE);
    EXPECT_EQ(t.game->GetCurrentPlayer(), P1);
}

TEST(GameTests, EndingTheTurnPassesToTheNextPlayerAndWrapsAround)
{
    TestGame t = GameAfterSetup();
    std::vector<PlayerId> order;
    for (int turn = 0; turn < 4; ++turn)
    {
        order.push_back(t.game->GetCurrentPlayer());
        Roll(t, 2);
        ASSERT_EQ(t.game->EndTurn(t.game->GetCurrentPlayer()), ActionResult::OK);
        EXPECT_EQ(t.game->GetPhase(), GamePhase::ROLL_DICE);
    }
    EXPECT_EQ(order, (std::vector<PlayerId>{P1, P2, P3, P1}));
}

#pragma endregion

#pragma region Production

TEST(GameTests, EveryProducingRollPaysExactlyTheBuildingsOnMatchingHexes)
{
    TestGame t = GameAfterSetup();
    for (int roll : PRODUCING_ROLLS)
    {
        std::vector<ResourceBundle> expected;
        for (PlayerId player : t.game->GetPlayers())
            expected.push_back(ResourceOps::Add(Hand(*t.game, player),
                                                ExpectedProduction(t.game->GetBoard(), player, roll)));
        Roll(t, roll);
        for (std::size_t index = 0; index < expected.size(); ++index)
            EXPECT_EQ(Hand(*t.game, t.game->GetPlayers()[index]), expected[index]) << "roll " << roll;
        t.game->EndTurn(t.game->GetCurrentPlayer());
    }
}

TEST(GameTests, TheRobbersHexProducesNothing)
{
    TestGame t = GameAfterSetup();
    const std::optional<HexId> target = HexWith(*t.game, [](const std::vector<PlayerId>& players) {
        return Has(players, P2) && !Has(players, P1);
    });
    ASSERT_TRUE(target.has_value());
    const std::optional<int> token = t.game->GetBoard().GetNumberToken(*target);
    ASSERT_TRUE(token.has_value());

    Roll(t, 7);
    ASSERT_EQ(t.game->MoveRobber(P1, *target), ActionResult::OK);
    if (t.game->GetPhase() == GamePhase::STEAL)
    {
        ASSERT_EQ(t.game->StealFrom(P1, P2), ActionResult::OK);
    }
    ASSERT_EQ(t.game->EndTurn(P1), ActionResult::OK);

    const ResourceBundle expected =
        ResourceOps::Add(Hand(*t.game, P2), ExpectedProduction(t.game->GetBoard(), P2, *token));
    Roll(t, *token);
    EXPECT_EQ(Hand(*t.game, P2), expected);
}

#pragma endregion

#pragma region Seven and robber

TEST(GameTests, SevenWithSmallHandsGoesStraightToTheRobber)
{
    TestGame t = GameAfterSetup();
    Roll(t, 7);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::MOVE_ROBBER);
    EXPECT_TRUE(t.game->GetPlayersToDiscard().empty());
}

TEST(GameTests, TheRobberCannotStayOnItsHex)
{
    TestGame t = GameAfterSetup();
    Roll(t, 7);
    EXPECT_EQ(t.game->MoveRobber(P1, t.game->GetBoard().GetRobberHex()), ActionResult::ROBBER_ALREADY_THERE);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::MOVE_ROBBER);
}

TEST(GameTests, OnlyTheCurrentPlayerMovesTheRobber)
{
    TestGame t = GameAfterSetup();
    Roll(t, 7);
    const std::optional<HexId> hex = HexWith(*t.game, [](const std::vector<PlayerId>&) { return true; });
    ASSERT_TRUE(hex.has_value());
    EXPECT_EQ(t.game->MoveRobber(P2, *hex), ActionResult::NOT_YOUR_TURN);
}

TEST(GameTests, RobberNextToAnOpponentWithCardsLetsTheCurrentPlayerSteal)
{
    TestGame t = GameAfterSetup();
    ASSERT_GT(t.game->GetPlayer(P2).HandSize(), 0);
    const std::optional<HexId> target = HexWith(*t.game, [](const std::vector<PlayerId>& players) {
        return Has(players, P2);
    });
    ASSERT_TRUE(target.has_value());

    Roll(t, 7);
    ASSERT_EQ(t.game->MoveRobber(P1, *target), ActionResult::OK);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::STEAL);
    const std::vector<PlayerId> candidates = t.game->GetStealCandidates(*target);
    EXPECT_TRUE(Has(candidates, P2));
    EXPECT_FALSE(Has(candidates, P1));
}

TEST(GameTests, StealingMovesExactlyOneCardAndReturnsToMain)
{
    TestGame t = GameAfterSetup();
    const std::optional<HexId> target = HexWith(*t.game, [](const std::vector<PlayerId>& players) {
        return Has(players, P2);
    });
    ASSERT_TRUE(target.has_value());
    Roll(t, 7);
    ASSERT_EQ(t.game->MoveRobber(P1, *target), ActionResult::OK);
    const int thiefBefore = t.game->GetPlayer(P1).HandSize();
    const int victimBefore = t.game->GetPlayer(P2).HandSize();
    const int totalBefore = TotalCards(*t.game);

    ASSERT_EQ(t.game->StealFrom(P1, P2), ActionResult::OK);

    EXPECT_EQ(t.game->GetPlayer(P1).HandSize(), thiefBefore + 1);
    EXPECT_EQ(t.game->GetPlayer(P2).HandSize(), victimBefore - 1);
    EXPECT_EQ(TotalCards(*t.game), totalBefore);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::MAIN);
}

TEST(GameTests, StealingFromSomeoneWhoCannotBeRobbedIsRefused)
{
    TestGame t = GameAfterSetup();
    const std::optional<HexId> target = HexWith(*t.game, [](const std::vector<PlayerId>& players) {
        return Has(players, P2) && !Has(players, P3);
    });
    ASSERT_TRUE(target.has_value());
    Roll(t, 7);
    ASSERT_EQ(t.game->MoveRobber(P1, *target), ActionResult::OK);
    const int totalBefore = TotalCards(*t.game);

    EXPECT_EQ(t.game->StealFrom(P1, P1), ActionResult::INVALID_PLAYER);
    EXPECT_EQ(t.game->StealFrom(P1, P3), ActionResult::INVALID_PLAYER);
    EXPECT_EQ(t.game->StealFrom(P1, UNKNOWN), ActionResult::INVALID_PLAYER);
    EXPECT_EQ(TotalCards(*t.game), totalBefore);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::STEAL);
}

TEST(GameTests, RobberWhereNobodyCanBeRobbedSkipsStealing)
{
    TestGame t = GameAfterSetup();
    const std::optional<HexId> empty = HexWith(*t.game, [](const std::vector<PlayerId>& players) {
        return players.empty();
    });
    ASSERT_TRUE(empty.has_value());
    Roll(t, 7);
    ASSERT_EQ(t.game->MoveRobber(P1, *empty), ActionResult::OK);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::MAIN);
}

TEST(GameTests, SevenMakesEveryPlayerOverTheLimitDiscardHalf)
{
    TestGame t = GameAfterSetup();
    bool someoneOverLimit = false;
    for (int turn = 0; turn < 60 && !someoneOverLimit; ++turn)
    {
        Roll(t, PRODUCING_ROLLS[turn % 10]);
        for (PlayerId player : t.game->GetPlayers())
            someoneOverLimit = someoneOverLimit || t.game->GetPlayer(player).HandSize() > 7;
        t.game->EndTurn(t.game->GetCurrentPlayer());
    }
    ASSERT_TRUE(someoneOverLimit);

    std::vector<PlayerId> overLimit;
    for (PlayerId player : t.game->GetPlayers())
        if (t.game->GetPlayer(player).HandSize() > 7)
            overLimit.push_back(player);

    Roll(t, 7);
    ASSERT_EQ(t.game->GetPhase(), GamePhase::DISCARD_CARDS);
    EXPECT_EQ(t.game->GetPlayersToDiscard(), overLimit);

    for (PlayerId player : overLimit)
    {
        const ResourceBundle hand = Hand(*t.game, player);
        const int toDiscard = t.game->GetCardsToDiscard(player);
        EXPECT_EQ(toDiscard, t.game->GetPlayer(player).HandSize() / 2);

        EXPECT_EQ(t.game->DiscardCards(player, FirstCards(hand, toDiscard - 1)), ActionResult::INVALID_DISCARD);
        EXPECT_EQ(Hand(*t.game, player), hand);

        ASSERT_EQ(t.game->DiscardCards(player, FirstCards(hand, toDiscard)), ActionResult::OK);
        EXPECT_EQ(Hand(*t.game, player), ResourceOps::Subtract(hand, FirstCards(hand, toDiscard)));
        EXPECT_EQ(t.game->DiscardCards(player, FirstCards(Hand(*t.game, player), 1)), overLimit.back() == player
                                                                                           ? ActionResult::WRONG_PHASE
                                                                                           : ActionResult::INVALID_PLAYER);
    }
    EXPECT_EQ(t.game->GetPhase(), GamePhase::MOVE_ROBBER);
}

#pragma endregion

#pragma region Building

TEST(GameTests, BuildingARoadPaysTheCostAndUsesAPiece)
{
    TestGame t = GameAfterSetup();
    ASSERT_TRUE(PlayUntilAffords(t, P1, Costs::ROAD));
    const ResourceBundle hand = Hand(*t.game, P1);
    const EdgeId edge = t.game->GetBoard().GetLegalRoadEdges(P1).front();

    ASSERT_EQ(t.game->BuildRoad(P1, edge), ActionResult::OK);

    EXPECT_EQ(t.game->GetBoard().GetRoadOwner(edge), P1);
    EXPECT_EQ(Hand(*t.game, P1), ResourceOps::Subtract(hand, Costs::ROAD));
    EXPECT_EQ(t.game->GetPlayer(P1).RoadsLeft(), 12);
}

TEST(GameTests, BuildingARoadWithoutTheCardsIsRefusedAndCostsNothing)
{
    TestGame t = GameAfterSetup();
    Roll(t, 2);
    for (int guard = 0; guard < 10 && ResourceOps::Contains(Hand(*t.game, P1), Costs::ROAD); ++guard)
        ASSERT_EQ(t.game->BuildRoad(P1, t.game->GetBoard().GetLegalRoadEdges(P1).front()), ActionResult::OK);
    const ResourceBundle hand = Hand(*t.game, P1);
    const int roadsLeft = t.game->GetPlayer(P1).RoadsLeft();
    const EdgeId edge = t.game->GetBoard().GetLegalRoadEdges(P1).front();

    EXPECT_EQ(t.game->BuildRoad(P1, edge), ActionResult::NOT_ENOUGH_RESOURCES);

    EXPECT_FALSE(t.game->GetBoard().GetRoadOwner(edge).has_value());
    EXPECT_EQ(Hand(*t.game, P1), hand);
    EXPECT_EQ(t.game->GetPlayer(P1).RoadsLeft(), roadsLeft);
}

TEST(GameTests, BuildingAnUnconnectedRoadIsRefusedAndCostsNothing)
{
    TestGame t = GameAfterSetup();
    ASSERT_TRUE(PlayUntilAffords(t, P1, Costs::ROAD));
    std::optional<EdgeId> unconnected;
    for (int index = 0; index < IBoard::EDGE_COUNT && !unconnected; ++index)
        if (t.game->GetBoard().CanPlaceRoad(P1, EdgeId{index}) == ActionResult::NOT_CONNECTED)
            unconnected = EdgeId{index};
    ASSERT_TRUE(unconnected.has_value());
    const ResourceBundle hand = Hand(*t.game, P1);

    EXPECT_EQ(t.game->BuildRoad(P1, *unconnected), ActionResult::NOT_CONNECTED);
    EXPECT_EQ(Hand(*t.game, P1), hand);
}

TEST(GameTests, ASettlementAwayFromTheOwnRoadsIsRefused)
{
    TestGame t = GameAfterSetup();
    ASSERT_TRUE(PlayUntilAffords(t, P1, Costs::SETTLEMENT));
    const std::vector<VertexId> connected = t.game->GetBoard().GetLegalSettlementVertices(P1, true);
    std::optional<VertexId> unconnected;
    for (VertexId vertex : t.game->GetBoard().GetLegalSettlementVertices(P1, false))
        if (std::ranges::find(connected, vertex) == connected.end())
        {
            unconnected = vertex;
            break;
        }
    ASSERT_TRUE(unconnected.has_value());
    const ResourceBundle hand = Hand(*t.game, P1);

    EXPECT_EQ(t.game->BuildSettlement(P1, *unconnected), ActionResult::NOT_CONNECTED);
    EXPECT_EQ(Hand(*t.game, P1), hand);
    EXPECT_EQ(t.game->GetVisiblePoints(P1), 2);
}

TEST(GameTests, BuildingASettlementAtTheEndOfOwnRoadsAddsAPoint)
{
    TestGame t = GameAfterSetup();
    const bool built = PlayUntil(t, P1, [&] {
        if (!t.game->GetBoard().GetLegalSettlementVertices(P1, true).empty())
            return TradeTowards(*t.game, P1, Costs::SETTLEMENT);
        if (TradeTowards(*t.game, P1, Costs::ROAD))
            t.game->BuildRoad(P1, t.game->GetBoard().GetLegalRoadEdges(P1).back());
        return false;
    });
    ASSERT_TRUE(built);
    const ResourceBundle hand = Hand(*t.game, P1);
    const VertexId vertex = t.game->GetBoard().GetLegalSettlementVertices(P1, true).front();

    ASSERT_EQ(t.game->BuildSettlement(P1, vertex), ActionResult::OK);

    EXPECT_EQ(t.game->GetBoard().GetBuildingOwner(vertex), P1);
    EXPECT_EQ(Hand(*t.game, P1), ResourceOps::Subtract(hand, Costs::SETTLEMENT));
    EXPECT_EQ(t.game->GetPlayer(P1).SettlementsLeft(), 2);
    EXPECT_EQ(t.game->GetVisiblePoints(P1), 3);
}

TEST(GameTests, ACityReplacesASettlementAndCountsTwoPoints)
{
    TestGame t = GameAfterSetup();
    ASSERT_TRUE(PlayUntilAffords(t, P1, Costs::CITY));
    const ResourceBundle hand = Hand(*t.game, P1);
    const VertexId vertex = BuildingsOf(t.game->GetBoard(), P1).front();

    ASSERT_EQ(t.game->BuildCity(P1, vertex), ActionResult::OK);

    EXPECT_EQ(t.game->GetBoard().GetBuildingType(vertex), BuildingType::CITY);
    EXPECT_EQ(Hand(*t.game, P1), ResourceOps::Subtract(hand, Costs::CITY));
    EXPECT_EQ(t.game->GetPlayer(P1).CitiesLeft(), 3);
    EXPECT_EQ(t.game->GetPlayer(P1).SettlementsLeft(), 4);
    EXPECT_EQ(t.game->GetVisiblePoints(P1), 3);
}

TEST(GameTests, ACityOnAnOpponentsSettlementIsRefused)
{
    TestGame t = GameAfterSetup();
    ASSERT_TRUE(PlayUntilAffords(t, P1, Costs::CITY));
    const VertexId opponents = BuildingsOf(t.game->GetBoard(), P2).front();
    const ResourceBundle hand = Hand(*t.game, P1);

    EXPECT_EQ(t.game->BuildCity(P1, opponents), ActionResult::NO_SETTLEMENT_TO_UPGRADE);
    EXPECT_EQ(Hand(*t.game, P1), hand);
    EXPECT_EQ(t.game->GetBoard().GetBuildingType(opponents), BuildingType::SETTLEMENT);
}

TEST(GameTests, BuildingIsRefusedBeforeRolling)
{
    TestGame t = GameAfterSetup();
    const EdgeId edge = t.game->GetBoard().GetLegalRoadEdges(P1).front();
    EXPECT_EQ(t.game->BuildRoad(P1, edge), ActionResult::WRONG_PHASE);
    EXPECT_EQ(t.game->BuildCity(P1, BuildingsOf(t.game->GetBoard(), P1).front()), ActionResult::WRONG_PHASE);
}

#pragma endregion

#pragma region Development cards

TEST(GameTests, BuyingADevelopmentCardPaysAndGivesOneCard)
{
    TestGame t = GameAfterSetup();
    ASSERT_TRUE(PlayUntilAffords(t, P1, Costs::DEVELOPMENT_CARD));
    const ResourceBundle hand = Hand(*t.game, P1);

    ASSERT_EQ(t.game->BuyDevCard(P1), ActionResult::OK);

    EXPECT_EQ(Hand(*t.game, P1), ResourceOps::Subtract(hand, Costs::DEVELOPMENT_CARD));
    EXPECT_EQ(DevCardTotal(t.game->GetPlayer(P1)), 1);
}

TEST(GameTests, ACardBoughtThisTurnCannotBePlayed)
{
    TestGame t = GameAfterSetup();
    ASSERT_TRUE(PlayUntilAffords(t, P1, Costs::DEVELOPMENT_CARD));
    ASSERT_EQ(t.game->BuyDevCard(P1), ActionResult::OK);
    const IPlayer& player = t.game->GetPlayer(P1);
    const EdgeId edge = t.game->GetBoard().GetLegalRoadEdges(P1).front();

    if (player.DevCardCount(DevCardType::KNIGHT) == 1)
    {
        EXPECT_EQ(t.game->PlayKnight(P1), ActionResult::CARD_NOT_PLAYABLE);
    }
    if (player.DevCardCount(DevCardType::ROAD_BUILDING) == 1)
    {
        EXPECT_EQ(t.game->PlayRoadBuilding(P1, edge, std::nullopt), ActionResult::CARD_NOT_PLAYABLE);
    }
    if (player.DevCardCount(DevCardType::YEAR_OF_PLENTY) == 1)
    {
        EXPECT_EQ(t.game->PlayYearOfPlenty(P1, ResourceType::ORE, ResourceType::ORE), ActionResult::CARD_NOT_PLAYABLE);
    }
    if (player.DevCardCount(DevCardType::MONOPOLY) == 1)
    {
        EXPECT_EQ(t.game->PlayMonopoly(P1, ResourceType::ORE), ActionResult::CARD_NOT_PLAYABLE);
    }
    EXPECT_EQ(DevCardTotal(player), 1);
}

TEST(GameTests, PlayingACardYouDoNotHaveIsRefused)
{
    TestGame t = GameAfterSetup();
    EXPECT_EQ(t.game->PlayKnight(P1), ActionResult::CARD_NOT_PLAYABLE);
    EXPECT_EQ(t.game->PlayMonopoly(P1, ResourceType::ORE), ActionResult::WRONG_PHASE);
    EXPECT_EQ(t.game->PlayKnight(P2), ActionResult::NOT_YOUR_TURN);
    Roll(t, 2);
    EXPECT_EQ(t.game->PlayMonopoly(P1, ResourceType::ORE), ActionResult::CARD_NOT_PLAYABLE);
    EXPECT_EQ(t.game->PlayYearOfPlenty(P1, ResourceType::ORE, ResourceType::WOOD), ActionResult::CARD_NOT_PLAYABLE);
}

TEST(GameTests, AKnightPlayedBeforeRollingMovesTheRobberThenTheTurnContinuesWithTheRoll)
{
    TestGame t = GameAfterSetup();
    const bool hasKnight = PlayUntil(t, P1, [&] {
        while (t.game->GetPlayer(P1).DevCardCount(DevCardType::KNIGHT) == 0 &&
               TradeTowards(*t.game, P1, Costs::DEVELOPMENT_CARD))
            t.game->BuyDevCard(P1);
        return t.game->GetPlayer(P1).DevCardCount(DevCardType::KNIGHT) > 0;
    }, 600);
    ASSERT_TRUE(hasKnight);
    PassTo(t, P1);
    const int knights = t.game->GetPlayer(P1).DevCardCount(DevCardType::KNIGHT);

    ASSERT_EQ(t.game->PlayKnight(P1), ActionResult::OK);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::MOVE_ROBBER);
    EXPECT_EQ(t.game->GetPlayer(P1).KnightsPlayed(), 1);
    EXPECT_EQ(t.game->GetPlayer(P1).DevCardCount(DevCardType::KNIGHT), knights - 1);

    const std::optional<HexId> empty = HexWith(*t.game, [](const std::vector<PlayerId>& players) {
        return players.empty();
    });
    ASSERT_TRUE(empty.has_value());
    ASSERT_EQ(t.game->MoveRobber(P1, *empty), ActionResult::OK);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::ROLL_DICE);
}

TEST(GameTests, AKnightPlayedAfterRollingLetsThePlayerStealThenReturnsToMain)
{
    TestGame t = GameAfterSetup();
    ASSERT_TRUE(BuyKnights(t, 1, 600));
    PassTo(t, P1);
    Roll(t, 2);
    const std::optional<HexId> target = HexWith(*t.game, [&](const std::vector<PlayerId>& players) {
        return Has(players, P2) && t.game->GetPlayer(P2).HandSize() > 0;
    });
    ASSERT_TRUE(target.has_value());

    ASSERT_EQ(t.game->PlayKnight(P1), ActionResult::OK);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::MOVE_ROBBER);
    EXPECT_EQ(t.game->EndTurn(P1), ActionResult::WRONG_PHASE);

    ASSERT_EQ(t.game->MoveRobber(P1, *target), ActionResult::OK);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::STEAL);
    const int thiefBefore = t.game->GetPlayer(P1).HandSize();
    ASSERT_EQ(t.game->StealFrom(P1, P2), ActionResult::OK);

    EXPECT_EQ(t.game->GetPlayer(P1).HandSize(), thiefBefore + 1);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::MAIN);
    EXPECT_EQ(t.game->EndTurn(P1), ActionResult::OK);
}

TEST(GameTests, AKnightAnnouncesTheCardThenTheRobberPhase)
{
    TestGame t = GameAfterSetup();
    ASSERT_TRUE(BuyKnights(t, 1, 600));
    PassTo(t, P1);
    StrictMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    {
        InSequence order;
        EXPECT_CALL(observer, OnDevCardPlayed(P1, DevCardType::KNIGHT)).Times(1);
        EXPECT_CALL(observer, OnPhaseChanged(GamePhase::MOVE_ROBBER)).Times(1);
    }
    ASSERT_EQ(t.game->PlayKnight(P1), ActionResult::OK);
}

TEST(GameTests, TheThirdKnightWinsLargestArmyAndTwoPoints)
{
    TestGame t = MakeGame({"Ana", "Ion", "Maria"}, SEED,
                          {DevCardType::KNIGHT, DevCardType::KNIGHT, DevCardType::KNIGHT});
    FinishSetup(*t.game);
    ASSERT_TRUE(BuyKnights(t, 3, 600));
    NiceMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    EXPECT_CALL(observer, OnLargestArmyChanged(P1)).Times(1);

    for (int played = 1; played <= 3; ++played)
    {
        PassTo(t, P1);
        const int pointsBefore = t.game->GetVisiblePoints(P1);
        ASSERT_EQ(t.game->PlayKnight(P1), ActionResult::OK);
        EXPECT_EQ(t.game->GetPlayer(P1).KnightsPlayed(), played);
        if (played < 3)
        {
            EXPECT_FALSE(t.game->GetLargestArmyHolder().has_value());
            EXPECT_EQ(t.game->GetVisiblePoints(P1), pointsBefore);
        }
        else
        {
            EXPECT_EQ(t.game->GetLargestArmyHolder(), P1);
            EXPECT_EQ(t.game->GetVisiblePoints(P1), pointsBefore + 2);
        }
        const std::optional<HexId> empty = EmptyHex(*t.game);
        ASSERT_TRUE(empty.has_value());
        ASSERT_EQ(t.game->MoveRobber(P1, *empty), ActionResult::OK);
        ASSERT_EQ(t.game->GetPhase(), GamePhase::ROLL_DICE);
        Roll(t, 2);
        ASSERT_EQ(t.game->EndTurn(P1), ActionResult::OK);
    }
}

#pragma endregion

#pragma region Development card effects

TEST(GameTests, YearOfPlentyGivesTheTwoChosenCardsAndUsesTheCard)
{
    TestGame t = MakeGame({"Ana", "Ion", "Maria"}, SEED, {DevCardType::YEAR_OF_PLENTY});
    FinishSetup(*t.game);
    ASSERT_TRUE(BuyCard(t, P1, DevCardType::YEAR_OF_PLENTY));
    PassTo(t, P1);
    EXPECT_EQ(t.game->PlayYearOfPlenty(P1, ResourceType::ORE, ResourceType::WHEAT), ActionResult::WRONG_PHASE);
    Roll(t, 2);
    const ResourceBundle hand = Hand(*t.game, P1);
    NiceMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    EXPECT_CALL(observer, OnDevCardPlayed(P1, DevCardType::YEAR_OF_PLENTY)).Times(1);

    ASSERT_EQ(t.game->PlayYearOfPlenty(P1, ResourceType::ORE, ResourceType::WHEAT), ActionResult::OK);

    EXPECT_EQ(Hand(*t.game, P1),
              ResourceOps::Add(hand, ResourceBundle{.wheat = 1, .ore = 1}));
    EXPECT_EQ(t.game->GetPlayer(P1).DevCardCount(DevCardType::YEAR_OF_PLENTY), 0);
    EXPECT_EQ(t.game->PlayYearOfPlenty(P1, ResourceType::ORE, ResourceType::ORE), ActionResult::CARD_NOT_PLAYABLE);
}

TEST(GameTests, MonopolyTakesEveryCardOfTheResourceFromTheOthersAndUsesTheCard)
{
    TestGame t = MakeGame({"Ana", "Ion", "Maria"}, SEED, {DevCardType::MONOPOLY});
    FinishSetup(*t.game);
    ASSERT_TRUE(BuyCard(t, P1, DevCardType::MONOPOLY));
    PassTo(t, P1);
    Roll(t, 2);
    const std::optional<ResourceType> resource = ResourceOthersHaveMostOf(*t.game, P1);
    ASSERT_TRUE(resource.has_value());
    int othersHad = 0;
    for (PlayerId other : {P2, P3})
        othersHad += ResourceOps::Get(Hand(*t.game, other), *resource);
    const int ownBefore = ResourceOps::Get(Hand(*t.game, P1), *resource);
    const int totalBefore = TotalCards(*t.game);
    NiceMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    EXPECT_CALL(observer, OnDevCardPlayed(P1, DevCardType::MONOPOLY)).Times(1);

    ASSERT_EQ(t.game->PlayMonopoly(P1, *resource), ActionResult::OK);

    EXPECT_EQ(ResourceOps::Get(Hand(*t.game, P1), *resource), ownBefore + othersHad);
    EXPECT_EQ(ResourceOps::Get(Hand(*t.game, P2), *resource), 0);
    EXPECT_EQ(ResourceOps::Get(Hand(*t.game, P3), *resource), 0);
    EXPECT_EQ(TotalCards(*t.game), totalBefore);
    EXPECT_EQ(t.game->GetPlayer(P1).DevCardCount(DevCardType::MONOPOLY), 0);
    EXPECT_EQ(t.game->PlayMonopoly(P1, *resource), ActionResult::CARD_NOT_PLAYABLE);
}

TEST(GameTests, RoadBuildingPlacesTwoFreeRoadsAndUsesTheCardOnlyWhenItWorks)
{
    TestGame t = MakeGame({"Ana", "Ion", "Maria"}, SEED, {DevCardType::ROAD_BUILDING});
    FinishSetup(*t.game);
    ASSERT_TRUE(BuyCard(t, P1, DevCardType::ROAD_BUILDING));
    PassTo(t, P1);
    Roll(t, 2);
    const IBoard& board = t.game->GetBoard();
    const std::vector<EdgeId> legal = board.GetLegalRoadEdges(P1);
    ASSERT_GE(legal.size(), 2u);
    std::optional<EdgeId> unconnected;
    for (int index = 0; index < IBoard::EDGE_COUNT && !unconnected; ++index)
        if (board.CanPlaceRoad(P1, EdgeId{index}) == ActionResult::NOT_CONNECTED)
            unconnected = EdgeId{index};
    ASSERT_TRUE(unconnected.has_value());
    const ResourceBundle hand = Hand(*t.game, P1);
    const int roadsLeft = t.game->GetPlayer(P1).RoadsLeft();

    EXPECT_EQ(t.game->PlayRoadBuilding(P1, legal[0], *unconnected), ActionResult::NOT_CONNECTED);
    EXPECT_FALSE(board.GetRoadOwner(legal[0]).has_value());
    EXPECT_EQ(t.game->GetPlayer(P1).DevCardCount(DevCardType::ROAD_BUILDING), 1);

    NiceMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    {
        InSequence order;
        EXPECT_CALL(observer, OnDevCardPlayed(P1, DevCardType::ROAD_BUILDING)).Times(1);
        EXPECT_CALL(observer, OnRoadBuilt(P1, legal[0])).Times(1);
        EXPECT_CALL(observer, OnRoadBuilt(P1, legal[1])).Times(1);
    }
    ASSERT_EQ(t.game->PlayRoadBuilding(P1, legal[0], legal[1]), ActionResult::OK);

    EXPECT_EQ(board.GetRoadOwner(legal[0]), P1);
    EXPECT_EQ(board.GetRoadOwner(legal[1]), P1);
    EXPECT_EQ(t.game->GetPlayer(P1).RoadsLeft(), roadsLeft - 2);
    EXPECT_EQ(Hand(*t.game, P1), hand);
    EXPECT_EQ(t.game->GetPlayer(P1).DevCardCount(DevCardType::ROAD_BUILDING), 0);
    EXPECT_EQ(t.game->PlayRoadBuilding(P1, legal[0], std::nullopt), ActionResult::CARD_NOT_PLAYABLE);
}

#pragma endregion

#pragma region Longest Road

TEST(GameTests, RoadBuildingCanCompleteTheLongestRoad)
{
    TestGame t = MakeGame({"Ana", "Ion", "Maria"}, SEED, {DevCardType::ROAD_BUILDING});
    FinishSetup(*t.game);
    const IBoard& board = t.game->GetBoard();
    const std::optional<RoadExtension> extension = ExtendOwnRoad(board, P1, 4);
    ASSERT_TRUE(extension.has_value());
    const std::vector<EdgeId>& plan = extension->edges;

    BuildRoadsAlong(t, P1, {plan[0], plan[1]});
    ASSERT_TRUE(BuyCard(t, P1, DevCardType::ROAD_BUILDING));
    PassTo(t, P1);
    Roll(t, 2);
    EXPECT_LT(board.GetLongestRoadLength(P1), 5);
    EXPECT_FALSE(t.game->GetLongestRoadHolder().has_value());
    const int points = t.game->GetVisiblePoints(P1);

    NiceMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    EXPECT_CALL(observer, OnLongestRoadChanged(P1)).Times(1);
    ASSERT_EQ(t.game->PlayRoadBuilding(P1, plan[2], plan[3]), ActionResult::OK);

    EXPECT_GE(board.GetLongestRoadLength(P1), 5);
    EXPECT_EQ(t.game->GetLongestRoadHolder(), P1);
    EXPECT_EQ(t.game->GetVisiblePoints(P1), points + 2);
}

TEST(GameTests, BuildingRoadsWinsTheLongestRoadAtFive)
{
    TestGame t = GameAfterSetup();
    const IBoard& board = t.game->GetBoard();
    const std::optional<RoadExtension> extension = ExtendOwnRoad(board, P1, 4);
    ASSERT_TRUE(extension.has_value());
    const std::vector<EdgeId>& plan = extension->edges;
    NiceMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    EXPECT_CALL(observer, OnLongestRoadChanged(P1)).Times(1);

    BuildRoadsAlong(t, P1, {plan[0], plan[1], plan[2]});
    EXPECT_FALSE(t.game->GetLongestRoadHolder().has_value());
    BuildRoadsAlong(t, P1, {plan[3]});

    EXPECT_EQ(t.game->GetLongestRoadHolder(), P1);
    EXPECT_EQ(t.game->GetVisiblePoints(P1), 4);
}

TEST(GameTests, AnOpponentsSettlementOnTheRoadTakesTheLongestRoadAway)
{
    std::optional<TestGame> found;
    std::optional<CutPlan> plan;
    for (std::uint32_t seed = 1; seed <= 100 && !plan; ++seed)
    {
        TestGame candidate = MakeGame({"Ana", "Ion", "Maria"}, seed);
        FinishSetup(*candidate.game);
        plan = FindCut(candidate.game->GetBoard());
        if (plan)
            found = std::move(candidate);
    }
    ASSERT_TRUE(plan.has_value());
    TestGame& t = *found;
    const IBoard& board = t.game->GetBoard();
    const PlayerId breaker = plan->breaker;

    BuildRoadsAlong(t, P1, plan->chain.edges);
    BuildRoadsAlong(t, breaker, plan->path);
    ASSERT_TRUE(AffordWithSevens(t, breaker, Costs::SETTLEMENT));
    ASSERT_EQ(t.game->GetLongestRoadHolder(), P1);
    ASSERT_EQ(t.game->GetVisiblePoints(P1), 4);
    const int breakerLength = board.GetLongestRoadLength(breaker);
    const int breakerPoints = t.game->GetVisiblePoints(breaker);

    NiceMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    EXPECT_CALL(observer, OnLongestRoadChanged(breaker)).Times(breakerLength >= 5 ? 1 : 0);
    ASSERT_EQ(t.game->BuildSettlement(breaker, plan->cut), ActionResult::OK);

    EXPECT_LT(board.GetLongestRoadLength(P1), std::max(breakerLength, 5));
    EXPECT_EQ(t.game->GetVisiblePoints(P1), 2);
    if (breakerLength >= 5)
    {
        EXPECT_EQ(t.game->GetLongestRoadHolder(), breaker);
        EXPECT_EQ(t.game->GetVisiblePoints(breaker), breakerPoints + 1 + 2);
    }
    else
    {
        EXPECT_FALSE(t.game->GetLongestRoadHolder().has_value());
        EXPECT_EQ(t.game->GetVisiblePoints(breaker), breakerPoints + 1);
    }
}

#pragma endregion

#pragma region Victory

TEST(GameTests, TheTenthPointWinsOnTheOwnTurnAndEndsTheGame)
{
    const std::vector<DevCardType> victoryCards(8, DevCardType::VICTORY_POINT);
    TestGame t = MakeGame({"Ana", "Ion", "Maria"}, SEED, victoryCards);
    FinishSetup(*t.game);
    NiceMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    EXPECT_CALL(observer, OnPhaseChanged(_)).Times(AnyNumber());
    {
        InSequence order;
        EXPECT_CALL(observer, OnPhaseChanged(GamePhase::FINISHED)).Times(1);
        EXPECT_CALL(observer, OnGameWon(P1)).Times(1);
    }

    const bool won = PlayUntilWithSevens(t, P1, [&] {
        while (!t.game->GetWinner() && TradeTowards(*t.game, P1, Costs::DEVELOPMENT_CARD))
            if (t.game->BuyDevCard(P1) != ActionResult::OK)
                return false;
        return t.game->GetWinner().has_value();
    }, 3000);
    ASSERT_TRUE(won);

    EXPECT_EQ(t.game->GetWinner(), P1);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::FINISHED);
    EXPECT_EQ(t.game->GetPlayer(P1).DevCardCount(DevCardType::VICTORY_POINT), 8);
    EXPECT_EQ(t.game->GetVisiblePoints(P1), 2);
    EXPECT_EQ(t.game->EndTurn(P1), ActionResult::WRONG_PHASE);
    EXPECT_EQ(t.game->BuyDevCard(P1), ActionResult::WRONG_PHASE);
    EXPECT_FALSE(t.game->IsActionAvailable(P1, GameAction::END_TURN));
}

TEST(GameTests, NineHiddenPointsAreNotAWin)
{
    const std::vector<DevCardType> victoryCards(7, DevCardType::VICTORY_POINT);
    TestGame t = MakeGame({"Ana", "Ion", "Maria"}, SEED, victoryCards);
    FinishSetup(*t.game);
    ASSERT_TRUE(PlayUntilWithSevens(t, P1, [&] {
        while (t.game->GetPlayer(P1).DevCardCount(DevCardType::VICTORY_POINT) < 7 &&
               TradeTowards(*t.game, P1, Costs::DEVELOPMENT_CARD))
            if (t.game->BuyDevCard(P1) != ActionResult::OK)
                return false;
        return t.game->GetPlayer(P1).DevCardCount(DevCardType::VICTORY_POINT) == 7;
    }, 3000));
    EXPECT_FALSE(t.game->GetWinner().has_value());
    EXPECT_EQ(t.game->GetPhase(), GamePhase::MAIN);
    EXPECT_EQ(t.game->EndTurn(P1), ActionResult::OK);
}

#pragma endregion

#pragma region Trades

TEST(GameTests, AnAcceptedOfferSwapsExactlyTheOfferedCards)
{
    TestGame t = GameAfterSetup();
    Roll(t, 2);
    const std::optional<ResourceType> give = AnyResourceIn(Hand(*t.game, P1));
    const std::optional<ResourceType> want = AnyResourceIn(Hand(*t.game, P2));
    ASSERT_TRUE(give && want);
    const TradeOffer offer{P1, ResourceOps::Single(*give), ResourceOps::Single(*want)};
    const ResourceBundle proposerHand = Hand(*t.game, P1);
    const ResourceBundle accepterHand = Hand(*t.game, P2);

    ASSERT_EQ(t.game->ProposeTrade(P1, offer), ActionResult::OK);
    EXPECT_EQ(t.game->GetPlayersWhoCanAnswerTrade(), (std::vector<PlayerId>{P2, P3}));
    ASSERT_EQ(t.game->AcceptTrade(P2), ActionResult::OK);

    EXPECT_EQ(Hand(*t.game, P1),
              ResourceOps::Add(ResourceOps::Subtract(proposerHand, offer.fromProposer), offer.fromTarget));
    EXPECT_EQ(Hand(*t.game, P2),
              ResourceOps::Add(ResourceOps::Subtract(accepterHand, offer.fromTarget), offer.fromProposer));
    EXPECT_FALSE(t.game->GetPendingTrade().has_value());
}

TEST(GameTests, AnOfferRejectedByEveryoneCloses)
{
    TestGame t = GameAfterSetup();
    Roll(t, 2);
    const std::optional<ResourceType> give = AnyResourceIn(Hand(*t.game, P1));
    ASSERT_TRUE(give.has_value());
    const TradeOffer offer{P1, ResourceOps::Single(*give), ResourceOps::Single(ResourceType::ORE)};
    ASSERT_EQ(t.game->ProposeTrade(P1, offer), ActionResult::OK);

    ASSERT_EQ(t.game->RejectTrade(P2), ActionResult::OK);
    EXPECT_TRUE(t.game->GetPendingTrade().has_value());
    EXPECT_EQ(t.game->GetPlayersWhoCanAnswerTrade(), (std::vector<PlayerId>{P3}));
    EXPECT_EQ(t.game->RejectTrade(P2), ActionResult::TRADE_NOT_FOR_YOU);

    ASSERT_EQ(t.game->RejectTrade(P3), ActionResult::OK);
    EXPECT_FALSE(t.game->GetPendingTrade().has_value());
}

TEST(GameTests, TheProposerCannotAnswerTheirOwnOffer)
{
    TestGame t = GameAfterSetup();
    Roll(t, 2);
    const std::optional<ResourceType> give = AnyResourceIn(Hand(*t.game, P1));
    ASSERT_TRUE(give.has_value());
    ASSERT_EQ(t.game->ProposeTrade(P1, TradeOffer{P1, ResourceOps::Single(*give), ResourceOps::Single(ResourceType::ORE)}),
              ActionResult::OK);
    EXPECT_EQ(t.game->AcceptTrade(P1), ActionResult::TRADE_NOT_FOR_YOU);
    EXPECT_EQ(t.game->AcceptTrade(UNKNOWN), ActionResult::TRADE_NOT_FOR_YOU);
}

TEST(GameTests, OnlyOneOfferCanBeOpen)
{
    TestGame t = GameAfterSetup();
    Roll(t, 2);
    const std::optional<ResourceType> give = AnyResourceIn(Hand(*t.game, P1));
    ASSERT_TRUE(give.has_value());
    const TradeOffer offer{P1, ResourceOps::Single(*give), ResourceOps::Single(ResourceType::ORE)};
    ASSERT_EQ(t.game->ProposeTrade(P1, offer), ActionResult::OK);
    EXPECT_EQ(t.game->ProposeTrade(P1, offer), ActionResult::TRADE_ALREADY_PENDING);
}

TEST(GameTests, EndingTheTurnWithdrawsTheOpenOffer)
{
    TestGame t = GameAfterSetup();
    Roll(t, 2);
    const std::optional<ResourceType> give = AnyResourceIn(Hand(*t.game, P1));
    ASSERT_TRUE(give.has_value());
    ASSERT_EQ(t.game->ProposeTrade(P1, TradeOffer{P1, ResourceOps::Single(*give), ResourceOps::Single(ResourceType::ORE)}),
              ActionResult::OK);
    ASSERT_EQ(t.game->EndTurn(P1), ActionResult::OK);
    EXPECT_FALSE(t.game->GetPendingTrade().has_value());
    EXPECT_TRUE(t.game->GetPlayersWhoCanAnswerTrade().empty());
}

TEST(GameTests, OfferingCardsYouDoNotHaveIsRefused)
{
    TestGame t = GameAfterSetup();
    Roll(t, 2);
    const std::optional<ResourceType> missing = AnyResourceMissingFrom(Hand(*t.game, P1));
    ASSERT_TRUE(missing.has_value());
    EXPECT_EQ(t.game->ProposeTrade(P1, TradeOffer{P1, ResourceOps::Single(*missing), ResourceOps::Single(ResourceType::ORE)}),
              ActionResult::NOT_ENOUGH_RESOURCES);
    EXPECT_FALSE(t.game->GetPendingTrade().has_value());
}

TEST(GameTests, BankTradesUseTheBestRateFromThePlayersPorts)
{
    TestGame t = GameAfterSetup();
    std::optional<ResourceType> give;
    ASSERT_TRUE(PlayUntil(t, P1, [&] {
        for (ResourceType type : ALL_RESOURCE_TYPES)
            if (ResourceOps::Get(Hand(*t.game, P1), type) >= 4)
                give = type;
        return give.has_value();
    }));
    const ResourceType receive = *give == ResourceType::ORE ? ResourceType::WOOD : ResourceType::ORE;
    int rate = 4;
    for (PortType port : t.game->GetBoard().GetPortsOfPlayer(P1))
    {
        if (port == PortType::GENERIC)
            rate = std::min(rate, 3);
        else if (ResourceOfPort(port) == *give)
            rate = 2;
    }
    const ResourceBundle hand = Hand(*t.game, P1);

    ASSERT_EQ(t.game->TradeWithBank(P1, *give, receive), ActionResult::OK);

    EXPECT_EQ(Hand(*t.game, P1),
              ResourceOps::Add(ResourceOps::Subtract(hand, ResourceOps::Single(*give, rate)), ResourceOps::Single(receive)));
}

TEST(GameTests, BankTradesOfTheSameResourceOrWithoutTheCardsAreRefused)
{
    TestGame t = GameAfterSetup();
    Roll(t, 2);
    const std::optional<ResourceType> missing = AnyResourceMissingFrom(Hand(*t.game, P1));
    ASSERT_TRUE(missing.has_value());
    const ResourceBundle hand = Hand(*t.game, P1);
    EXPECT_EQ(t.game->TradeWithBank(P1, ResourceType::WOOD, ResourceType::WOOD), ActionResult::INVALID_TRADE);
    const ResourceType other = *missing == ResourceType::ORE ? ResourceType::WOOD : ResourceType::ORE;
    EXPECT_EQ(t.game->TradeWithBank(P1, *missing, other), ActionResult::NOT_ENOUGH_RESOURCES);
    EXPECT_EQ(Hand(*t.game, P1), hand);
}

#pragma endregion

#pragma region Queries for the UI

TEST(GameTests, HarborsAreTheNinePortsOfTheBoard)
{
    TestGame t = MakeGame();
    const IBoard& board = t.game->GetBoard();
    const std::vector<Harbor> harbors = t.game->GetHarbors();
    ASSERT_EQ(harbors.size(), 9u);

    int generic = 0;
    std::vector<PortType> specific;
    for (const Harbor& harbor : harbors)
    {
        EXPECT_FALSE(board.GetNeighborHex(harbor.hex, harbor.side).has_value());
        const auto [first, second] = board.GetEndpoints(board.GetEdgesOfHex(harbor.hex)[harbor.side]);
        EXPECT_EQ(board.GetPortAtVertex(first), harbor.type);
        EXPECT_EQ(board.GetPortAtVertex(second), harbor.type);
        if (harbor.type == PortType::GENERIC)
            ++generic;
        else
            specific.push_back(harbor.type);
    }
    EXPECT_EQ(generic, 4);
    std::ranges::sort(specific);
    EXPECT_EQ(specific, (std::vector<PortType>{PortType::WOOD, PortType::BRICK, PortType::SHEEP, PortType::WHEAT,
                                               PortType::ORE}));
}

TEST(GameTests, ActionsAreAvailableOnlyInTheirPhaseAndForTheCurrentPlayer)
{
    TestGame t = MakeGame();
    EXPECT_TRUE(t.game->IsActionAvailable(P1, GameAction::BUILD_SETTLEMENT));
    EXPECT_FALSE(t.game->IsActionAvailable(P1, GameAction::BUILD_ROAD));
    EXPECT_FALSE(t.game->IsActionAvailable(P1, GameAction::ROLL_DICE));
    EXPECT_FALSE(t.game->IsActionAvailable(P2, GameAction::BUILD_SETTLEMENT));
    EXPECT_FALSE(t.game->IsActionAvailable(UNKNOWN, GameAction::BUILD_SETTLEMENT));

    const VertexId vertex = t.game->GetValidSettlementVertices(P1).front();
    ASSERT_EQ(t.game->BuildSettlement(P1, vertex), ActionResult::OK);
    EXPECT_TRUE(t.game->IsActionAvailable(P1, GameAction::BUILD_ROAD));
    EXPECT_FALSE(t.game->IsActionAvailable(P1, GameAction::BUILD_SETTLEMENT));
    ASSERT_EQ(t.game->BuildRoad(P1, t.game->GetValidRoadEdges(P1).front()), ActionResult::OK);

    FinishSetup(*t.game);
    EXPECT_TRUE(t.game->IsActionAvailable(P1, GameAction::ROLL_DICE));
    EXPECT_FALSE(t.game->IsActionAvailable(P1, GameAction::END_TURN));
    EXPECT_FALSE(t.game->IsActionAvailable(P1, GameAction::TRADE));

    Roll(t, 2);
    const ResourceBundle hand = Hand(*t.game, P1);
    EXPECT_FALSE(t.game->IsActionAvailable(P1, GameAction::ROLL_DICE));
    EXPECT_TRUE(t.game->IsActionAvailable(P1, GameAction::END_TURN));
    EXPECT_TRUE(t.game->IsActionAvailable(P1, GameAction::TRADE));
    EXPECT_FALSE(t.game->IsActionAvailable(P1, GameAction::MOVE_ROBBER));
    EXPECT_EQ(t.game->IsActionAvailable(P1, GameAction::BUILD_CITY), ResourceOps::Contains(hand, Costs::CITY));
    EXPECT_EQ(t.game->IsActionAvailable(P1, GameAction::BUY_DEV_CARD),
              ResourceOps::Contains(hand, Costs::DEVELOPMENT_CARD));
    EXPECT_FALSE(t.game->IsActionAvailable(P2, GameAction::END_TURN));
}

TEST(GameTests, AnAffordableBuildIsAvailableAndItsTargetsAreAccepted)
{
    TestGame t = GameAfterSetup();
    ASSERT_TRUE(PlayUntilAffords(t, P1, Costs::ROAD));
    EXPECT_TRUE(t.game->IsActionAvailable(P1, GameAction::BUILD_ROAD));
    const std::vector<EdgeId> targets = t.game->GetValidRoadEdges(P1);
    ASSERT_FALSE(targets.empty());
    EXPECT_EQ(t.game->BuildRoad(P1, targets.front()), ActionResult::OK);
}

TEST(GameTests, SecondSetupRoadTargetsOnlyTouchTheNewSettlement)
{
    TestGame t = MakeGame();
    for (int step = 0; step < 5; ++step)
        PlaceSetupPair(*t.game);
    ASSERT_EQ(t.game->GetCurrentPlayer(), P1);
    EXPECT_TRUE(t.game->GetValidRoadEdges(P1).empty());

    const VertexId second = t.game->GetValidSettlementVertices(P1).front();
    ASSERT_EQ(t.game->BuildSettlement(P1, second), ActionResult::OK);

    const std::vector<EdgeId> targets = t.game->GetValidRoadEdges(P1);
    ASSERT_FALSE(targets.empty());
    for (EdgeId edge : targets)
    {
        const auto [first, other] = t.game->GetBoard().GetEndpoints(edge);
        EXPECT_TRUE(first == second || other == second);
    }
    EXPECT_TRUE(t.game->GetValidRoadEdges(P2).empty());
    EXPECT_TRUE(t.game->GetValidSettlementVertices(P1).empty());
}

TEST(GameTests, CityTargetsAreThePlayersOwnSettlements)
{
    TestGame t = GameAfterSetup();
    EXPECT_TRUE(t.game->GetValidCityVertices(P1).empty());
    Roll(t, 2);
    EXPECT_EQ(t.game->GetValidCityVertices(P1), BuildingsOf(t.game->GetBoard(), P1));
    EXPECT_TRUE(t.game->GetValidCityVertices(P2).empty());
}

TEST(GameTests, NoDevelopmentCardMeansNothingToPlay)
{
    TestGame t = GameAfterSetup();
    for (GameAction play : {GameAction::PLAY_KNIGHT, GameAction::PLAY_ROAD_BUILDING, GameAction::PLAY_YEAR_OF_PLENTY,
                            GameAction::PLAY_MONOPOLY})
        EXPECT_FALSE(t.game->IsActionAvailable(P1, play)) << ToString(play);
}

TEST(GameTests, AKnightIsPlayableFromTheNextTurnOnceAndAlsoBeforeRolling)
{
    TestGame t = GameAfterSetup();
    const bool bought = PlayUntil(t, P1, [&] {
        while (t.game->GetPlayer(P1).DevCardCount(DevCardType::KNIGHT) == 0 &&
               TradeTowards(*t.game, P1, Costs::DEVELOPMENT_CARD))
            t.game->BuyDevCard(P1);
        return t.game->GetPlayer(P1).DevCardCount(DevCardType::KNIGHT) > 0;
    }, 600);
    ASSERT_TRUE(bought);
    EXPECT_FALSE(t.game->IsActionAvailable(P1, GameAction::PLAY_KNIGHT));

    PassTo(t, P1);
    EXPECT_TRUE(t.game->IsActionAvailable(P1, GameAction::PLAY_KNIGHT));
    EXPECT_FALSE(t.game->IsActionAvailable(P2, GameAction::PLAY_KNIGHT));

    ASSERT_EQ(t.game->PlayKnight(P1), ActionResult::OK);
    EXPECT_FALSE(t.game->IsActionAvailable(P1, GameAction::PLAY_KNIGHT));
    EXPECT_EQ(t.game->GetPlayer(P1).KnightsPlayed(), 1);
}

TEST(GameTests, RobberTargetsAreEveryOtherHexOnlyWhileMovingIt)
{
    TestGame t = GameAfterSetup();
    EXPECT_TRUE(t.game->GetValidRobberHexes(P1).empty());
    Roll(t, 7);
    const std::vector<HexId> targets = t.game->GetValidRobberHexes(P1);
    EXPECT_EQ(targets.size(), static_cast<std::size_t>(IBoard::HEX_COUNT - 1));
    EXPECT_EQ(std::ranges::find(targets, t.game->GetBoard().GetRobberHex()), targets.end());
    EXPECT_TRUE(t.game->GetValidRobberHexes(P2).empty());
    EXPECT_TRUE(t.game->IsActionAvailable(P1, GameAction::MOVE_ROBBER));
}

#pragma endregion

#pragma region Observers

TEST(GameTests, ANormalRollAnnouncesTheDiceThenTheResourcesThenTheNewPhaseOnce)
{
    TestGame t = GameAfterSetup();
    StrictMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    {
        InSequence order;
        EXPECT_CALL(observer, OnDiceRolled(P1, _)).Times(1);
        EXPECT_CALL(observer, OnResourceDistributed(_, _)).Times(AnyNumber());
        EXPECT_CALL(observer, OnPhaseChanged(GamePhase::MAIN)).Times(1);
    }
    Roll(t, 8);
}

TEST(GameTests, EndingTheTurnAnnouncesTheNextPlayerThenTheRollPhase)
{
    TestGame t = GameAfterSetup();
    Roll(t, 2);
    StrictMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    {
        InSequence order;
        EXPECT_CALL(observer, OnTurnChanged(P2)).Times(1);
        EXPECT_CALL(observer, OnPhaseChanged(GamePhase::ROLL_DICE)).Times(1);
    }
    ASSERT_EQ(t.game->EndTurn(P1), ActionResult::OK);
}

TEST(GameTests, SetupAnnouncesEachChangeOfPlayerAndTheEndOnce)
{
    TestGame t = MakeGame();
    NiceMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    {
        InSequence order;
        EXPECT_CALL(observer, OnTurnChanged(P2));
        EXPECT_CALL(observer, OnTurnChanged(P3));
        EXPECT_CALL(observer, OnTurnChanged(P2));
        EXPECT_CALL(observer, OnTurnChanged(P1));
        EXPECT_CALL(observer, OnPhaseChanged(GamePhase::ROLL_DICE)).Times(1);
    }
    EXPECT_CALL(observer, OnBuildingBuilt(_, BuildingType::SETTLEMENT, _)).Times(6);
    EXPECT_CALL(observer, OnRoadBuilt(_, _)).Times(6);
    FinishSetup(*t.game);
}

TEST(GameTests, ARefusedActionAnnouncesNothing)
{
    TestGame t = GameAfterSetup();
    StrictMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    EXPECT_EQ(t.game->RollDice(P2), ActionResult::NOT_YOUR_TURN);
    EXPECT_EQ(t.game->EndTurn(P1), ActionResult::WRONG_PHASE);
    EXPECT_EQ(t.game->BuyDevCard(P1), ActionResult::WRONG_PHASE);
}

TEST(GameTests, AnObserverAddedTwiceIsNotifiedOnce)
{
    TestGame t = GameAfterSetup();
    NiceMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    t.game->AddObserver(&observer);
    EXPECT_CALL(observer, OnDiceRolled(_, _)).Times(1);
    EXPECT_CALL(observer, OnPhaseChanged(_)).Times(1);
    Roll(t, 2);
}

TEST(GameTests, ANullObserverIsIgnored)
{
    TestGame t = GameAfterSetup();
    t.game->AddObserver(nullptr);
    Roll(t, 2);
    EXPECT_EQ(t.game->GetPhase(), GamePhase::MAIN);
}

TEST(GameTests, ARemovedObserverIsNotNotified)
{
    TestGame t = GameAfterSetup();
    StrictMock<MockGameObserver> observer;
    t.game->AddObserver(&observer);
    t.game->RemoveObserver(&observer);
    Roll(t, 2);
}

TEST(GameTests, AnObserverRemovingItselfDuringANotificationDoesNotDisturbTheOthers)
{
    TestGame t = GameAfterSetup();
    NiceMock<MockGameObserver> leaving;
    NiceMock<MockGameObserver> staying;
    t.game->AddObserver(&leaving);
    t.game->AddObserver(&staying);
    EXPECT_CALL(leaving, OnDiceRolled(_, _)).WillOnce([&](PlayerId, DiceRoll) { t.game->RemoveObserver(&leaving); });
    EXPECT_CALL(leaving, OnPhaseChanged(_)).Times(0);
    EXPECT_CALL(staying, OnDiceRolled(_, _)).Times(1);
    EXPECT_CALL(staying, OnPhaseChanged(GamePhase::MAIN)).Times(1);
    Roll(t, 2);
}

#pragma endregion
