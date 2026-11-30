#pragma once

#include "api/structs/DiceRoll.h"

#include <array>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

namespace catan::ui
{

enum class Terrain
{
    Hills,
    Forest,
    Pasture,
    Fields,
    Mountains,
    Desert
};

enum class Resource
{
    Brick,
    Lumber,
    Wool,
    Grain,
    Ore
};
inline constexpr int kResourceCount = 5;
using ResourceCounts = std::array<int, kResourceCount>;

inline int TotalOf(const ResourceCounts& counts)
{
    return std::accumulate(counts.begin(), counts.end(), 0);
}

enum class DevelopmentCard
{
    Knight,
    VictoryPoint,
    RoadBuilding,
    YearOfPlenty,
    Monopoly
};
inline constexpr int kDevelopmentCardTypeCount = 5;

enum class HarborKind
{
    Generic,
    Brick,
    Lumber,
    Wool,
    Grain,
    Ore
};

enum class BuildingKind
{
    Settlement,
    City
};

enum class PlayerColor
{
    Red,
    Blue,
    White,
    Orange
};
inline constexpr int kMinPlayerCount = 3;
inline constexpr int kMaxPlayerCount = 4;

enum class TurnStep
{
    Setup,
    RollDice,
    DiscardCards,
    MoveRobber,
    Steal,
    Build,
    Finished
};

inline constexpr int kHexSideCount = 6;

struct HexCoord
{
    int q = 0;
    int r = 0;

    bool operator==(const HexCoord&) const = default;
};

struct TileSnapshot
{
    HexCoord coord;
    Terrain terrain = Terrain::Desert;
    int numberToken = 0;
    std::array<int, kHexSideCount> cornerIds{};
    std::array<int, kHexSideCount> sideIds{};
};

struct HarborSnapshot
{
    int tileIndex = 0;
    int side = 0;
    HarborKind kind = HarborKind::Generic;
};

struct BuildingSnapshot
{
    int vertexId = 0;
    int ownerIndex = 0;
    BuildingKind kind = BuildingKind::Settlement;
};

struct RoadSnapshot
{
    int edgeId = 0;
    int ownerIndex = 0;
};

struct PlayerSnapshot
{
    std::string name;
    PlayerColor color = PlayerColor::Red;
    int victoryPoints = 0;
    ResourceCounts resources{};
    std::array<int, kDevelopmentCardTypeCount> developmentCards{};
    int remainingRoads = 0;
    int remainingSettlements = 0;
    int remainingCities = 0;
    int knights = 0;
    int longestRoadLength = 0;

    int GetTotalResources() const
    {
        return TotalOf(resources);
    }

    int GetTotalDevelopmentCards() const
    {
        return std::accumulate(developmentCards.begin(), developmentCards.end(), 0);
    }

    int GetHiddenVictoryPoints() const
    {
        return developmentCards[static_cast<std::size_t>(DevelopmentCard::VictoryPoint)];
    }

    int GetTotalVictoryPoints() const
    {
        return victoryPoints + GetHiddenVictoryPoints();
    }
};

struct DiscardRequest
{
    int playerIndex = 0;
    int cardCount = 0;
};

struct TradeSnapshot
{
    int proposerIndex = 0;
    ResourceCounts given{};
    ResourceCounts asked{};
    std::vector<int> answeringPlayers;
};

struct GameSnapshot
{
    std::vector<TileSnapshot> tiles;
    std::vector<HarborSnapshot> harbors;
    std::optional<int> robberTileIndex;
    std::vector<BuildingSnapshot> buildings;
    std::vector<RoadSnapshot> roads;
    std::vector<PlayerSnapshot> players;
    int currentPlayerIndex = 0;
    std::optional<int> longestRoadHolderIndex;
    std::optional<int> largestArmyHolderIndex;
    std::optional<int> winnerIndex;
    std::optional<TurnStep> turnStep;
    std::optional<CatanGame::DiceRoll> lastRoll;
    std::vector<DiscardRequest> discardRequests;
    std::vector<int> stealCandidates;
    std::optional<TradeSnapshot> pendingTrade;

    bool HasStarted() const
    {
        return !players.empty();
    }

    const PlayerSnapshot& GetCurrentPlayer() const
    {
        return players.at(static_cast<std::size_t>(currentPlayerIndex));
    }
};

} // namespace catan::ui
