#include "game/DefaultBoard.h"

#include <algorithm>

namespace catan::ui
{

namespace
{

constexpr int kNeSide = 0;
constexpr int kEastSide = 1;
constexpr int kSeSide = 2;
constexpr int kSwSide = 3;
constexpr int kWestSide = 4;
constexpr int kNwSide = 5;

const std::vector<TileSnapshot> kDefaultTiles{
    {{0, -2}, Terrain::Fields, 10},   {{1, -2}, Terrain::Desert, 0},   {{2, -2}, Terrain::Hills, 11},
    {{-1, -1}, Terrain::Forest, 8},   {{0, -1}, Terrain::Mountains, 9}, {{1, -1}, Terrain::Pasture, 5},
    {{2, -1}, Terrain::Fields, 4},    {{-2, 0}, Terrain::Forest, 2},   {{-1, 0}, Terrain::Hills, 9},
    {{0, 0}, Terrain::Pasture, 8},    {{1, 0}, Terrain::Mountains, 12}, {{2, 0}, Terrain::Hills, 6},
    {{-2, 1}, Terrain::Pasture, 6},   {{-1, 1}, Terrain::Forest, 4},   {{0, 1}, Terrain::Mountains, 11},
    {{1, 1}, Terrain::Fields, 10},    {{-2, 2}, Terrain::Fields, 3},   {{-1, 2}, Terrain::Pasture, 3},
    {{0, 2}, Terrain::Forest, 5},
};

const std::vector<HarborSnapshot> kDefaultHarbors{
    {0, kNwSide, HarborKind::Generic},  {1, kNeSide, HarborKind::Wool},    {2, kEastSide, HarborKind::Generic},
    {6, kEastSide, HarborKind::Ore},    {11, kSeSide, HarborKind::Generic}, {15, kSeSide, HarborKind::Grain},
    {17, kSwSide, HarborKind::Generic}, {12, kWestSide, HarborKind::Brick}, {3, kWestSide, HarborKind::Lumber},
};

} // namespace

GameSnapshot CreateDefaultBoard()
{
    GameSnapshot snapshot;
    snapshot.tiles = kDefaultTiles;
    snapshot.harbors = kDefaultHarbors;
    const auto desert = std::ranges::find(kDefaultTiles, Terrain::Desert, &TileSnapshot::terrain);
    if (desert != kDefaultTiles.end())
    {
        snapshot.robberTileIndex = static_cast<int>(desert - kDefaultTiles.begin());
    }
    return snapshot;
}

} // namespace catan::ui
