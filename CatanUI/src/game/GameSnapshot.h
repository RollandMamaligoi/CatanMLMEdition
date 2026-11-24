#pragma once

#include "api/IDice.h"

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
    RollDice,
    MoveRobber,
    Build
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
    std::array<int, kResourceCount> resources{};
    int remainingRoads = 0;
    int remainingSettlements = 0;
    int remainingCities = 0;
    int knights = 0;
    int longestRoadLength = 0;

    int GetTotalResources() const
    {
        return std::accumulate(resources.begin(), resources.end(), 0);
    }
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
    std::optional<TurnStep> turnStep;
    std::optional<DiceRoll> lastRoll;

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
