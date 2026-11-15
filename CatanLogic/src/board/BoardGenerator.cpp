#include "board/BoardGenerator.h"

#include <algorithm>
#include <random>
#include <set>
#include <utility>

namespace CatanGame::BoardGenerator
{
namespace
{
constexpr std::array<TerrainType, 6> TERRAIN_KINDS = {TerrainType::FOREST, TerrainType::PASTURE,   TerrainType::FIELDS,
                                                      TerrainType::HILLS,  TerrainType::MOUNTAINS, TerrainType::DESERT};
constexpr std::array<int, 6> TERRAIN_COUNTS = {4, 4, 4, 3, 3, 1};

constexpr std::array<int, 18> NUMBER_TOKENS = {2, 3, 3, 4, 4, 5, 5, 6, 6, 8, 8, 9, 9, 10, 10, 11, 11, 12};

constexpr std::array<PortType, 9> PORT_TYPES = {PortType::GENERIC, PortType::GENERIC, PortType::GENERIC,
                                                PortType::GENERIC, PortType::WOOD,    PortType::BRICK,
                                                PortType::SHEEP,   PortType::WHEAT,   PortType::ORE};

// Positions of the harbors among the 30 coast edges, clockwise: gaps of 3, 3 and 4 edges, three times around.
constexpr std::array<std::size_t, 9> PORT_EDGE_POSITIONS = {0, 3, 6, 10, 13, 16, 20, 23, 26};

constexpr int FIRST_RED_NUMBER = 6;
constexpr int SECOND_RED_NUMBER = 8;

// Fisher-Yates driven by the raw engine output. The modulo bias is below one in 10^8 for these sizes.
template <typename T> void Shuffle(std::vector<T>& items, std::mt19937& engine)
{
    for (std::size_t last = items.size(); last > 1; --last)
        std::swap(items[last - 1], items[engine() % last]);
}

std::array<TerrainType, IBoard::HEX_COUNT> ShuffleTerrains(std::mt19937& engine)
{
    std::vector<TerrainType> terrains;
    for (std::size_t kind = 0; kind < TERRAIN_KINDS.size(); ++kind)
        terrains.insert(terrains.end(), static_cast<std::size_t>(TERRAIN_COUNTS[kind]), TERRAIN_KINDS[kind]);
    Shuffle(terrains, engine);

    std::array<TerrainType, IBoard::HEX_COUNT> result{};
    std::copy(terrains.begin(), terrains.end(), result.begin());
    return result;
}

bool IsRed(const std::optional<int>& token)
{
    return token == FIRST_RED_NUMBER || token == SECOND_RED_NUMBER;
}

bool HasAdjacentRedNumbers(const std::array<std::optional<int>, IBoard::HEX_COUNT>& tokens,
                           const BoardTopology& topology)
{
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
    {
        if (!IsRed(tokens[static_cast<std::size_t>(hex)]))
            continue;
        for (int side = 0; side < IBoard::SIDES_PER_HEX; ++side)
        {
            const std::optional<HexId> neighbor = topology.NeighborHex(HexId{hex}, side);
            if (neighbor && IsRed(tokens[static_cast<std::size_t>(neighbor->id)]))
                return true;
        }
    }
    return false;
}

std::array<std::optional<int>, IBoard::HEX_COUNT> PlaceNumberTokens(
    const std::array<TerrainType, IBoard::HEX_COUNT>& terrains, const BoardTopology& topology, std::mt19937& engine)
{
    std::vector<int> tokens(NUMBER_TOKENS.begin(), NUMBER_TOKENS.end());
    std::array<std::optional<int>, IBoard::HEX_COUNT> placed;
    do
    {
        Shuffle(tokens, engine);
        placed.fill(std::nullopt);
        std::size_t next = 0;
        for (std::size_t hex = 0; hex < placed.size(); ++hex)
            if (terrains[hex] != TerrainType::DESERT)
                placed[hex] = tokens[next++];
    } while (HasAdjacentRedNumbers(placed, topology));
    return placed;
}

// The coast edges are the sides of a hex that has no neighbor across them.
std::set<EdgeId> CoastEdgeSet(const BoardTopology& topology)
{
    std::set<EdgeId> coast;
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
        for (int side = 0; side < IBoard::SIDES_PER_HEX; ++side)
            if (!topology.NeighborHex(HexId{hex}, side))
                coast.insert(topology.EdgesOfHex(HexId{hex})[static_cast<std::size_t>(side)]);
    return coast;
}

// The coast edge at `vertex` other than `arrivedBy`.
EdgeId NextCoastEdge(const BoardTopology& topology, const std::set<EdgeId>& coast, VertexId vertex, EdgeId arrivedBy)
{
    for (const EdgeId edge : topology.EdgesOfVertex(vertex))
        if (edge != arrivedBy && coast.contains(edge))
            return edge;
    return arrivedBy;
}

VertexId OtherEnd(const BoardTopology& topology, EdgeId edge, VertexId vertex)
{
    const auto& ends = topology.Endpoints(edge);
    return ends[0] == vertex ? ends[1] : ends[0];
}

void PlacePorts(BoardLayout& layout, const BoardTopology& topology, std::mt19937& engine)
{
    std::vector<PortType> types(PORT_TYPES.begin(), PORT_TYPES.end());
    Shuffle(types, engine);

    const std::vector<EdgeId> coast = CoastEdgesClockwise(topology);
    for (std::size_t port = 0; port < PORT_EDGE_POSITIONS.size(); ++port)
        for (const VertexId end : topology.Endpoints(coast[PORT_EDGE_POSITIONS[port]]))
            layout.portAtVertex[static_cast<std::size_t>(end.id)] = types[port];
}
} // namespace

std::vector<EdgeId> CoastEdgesClockwise(const BoardTopology& topology)
{
    const std::set<EdgeId> coast = CoastEdgeSet(topology);

    // Hex 0 has no neighbor across side 0, so that edge is on the coast; going from its top corner onwards
    // is clockwise.
    EdgeId edge = topology.EdgesOfHex(HexId{0})[0];
    VertexId vertex = topology.VerticesOfHex(HexId{0})[1];

    std::vector<EdgeId> ordered;
    while (ordered.size() < coast.size())
    {
        ordered.push_back(edge);
        edge = NextCoastEdge(topology, coast, vertex, edge);
        vertex = OtherEnd(topology, edge, vertex);
    }
    return ordered;
}

BoardLayout Generate(std::uint32_t seed, const BoardTopology& topology)
{
    std::mt19937 engine(seed);

    BoardLayout layout;
    layout.terrains = ShuffleTerrains(engine);
    layout.numberTokens = PlaceNumberTokens(layout.terrains, topology, engine);
    const auto desert = std::find(layout.terrains.begin(), layout.terrains.end(), TerrainType::DESERT);
    layout.desertHex = HexId{static_cast<int>(desert - layout.terrains.begin())};
    PlacePorts(layout, topology, engine);
    return layout;
}
} // namespace CatanGame::BoardGenerator
