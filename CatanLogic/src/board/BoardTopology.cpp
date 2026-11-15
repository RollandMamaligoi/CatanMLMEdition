#include "board/BoardTopology.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <set>

namespace CatanGame
{
namespace
{
using EndpointPair = std::array<VertexId, 2>;

std::size_t IndexOf(int id)
{
    // A negative id becomes a huge index, so `at` rejects it too.
    return static_cast<std::size_t>(id);
}

// The ends of side `side` of a hex, given the hex's six corners: the smaller id first.
EndpointPair EndpointsOfSide(const std::array<VertexId, IBoard::SIDES_PER_HEX>& corners, int side)
{
    const VertexId first = corners[IndexOf(side)];
    const VertexId second = corners[IndexOf((side + 1) % IBoard::SIDES_PER_HEX)];
    return EndpointPair{std::min(first, second), std::max(first, second)};
}
} // namespace

BoardTopology::BoardTopology()
{
    const std::vector<Coordinates::Axial> hexes = Coordinates::AllHexes();
    BuildHexVertices(hexes);
    BuildHexEdges();
    BuildHexNeighbors(hexes);
    BuildVertexTables();
}

void BoardTopology::BuildHexVertices(const std::vector<Coordinates::Axial>& hexes)
{
    std::set<Coordinates::Point> points;
    for (const Coordinates::Axial& hex : hexes)
        for (int corner = 0; corner < IBoard::SIDES_PER_HEX; ++corner)
            points.insert(Coordinates::Corner(hex, corner));

    std::map<Coordinates::Point, VertexId> vertexIds;
    for (const Coordinates::Point& point : points)
        vertexIds.emplace(point, VertexId{static_cast<int>(vertexIds.size())});

    for (std::size_t hexIndex = 0; hexIndex < hexes.size(); ++hexIndex)
        for (int corner = 0; corner < IBoard::SIDES_PER_HEX; ++corner)
        {
            const VertexId vertex = vertexIds.at(Coordinates::Corner(hexes[hexIndex], corner));
            m_hexVertices[hexIndex][IndexOf(corner)] = vertex;
            m_vertexHexes[IndexOf(vertex.id)].push_back(HexId{static_cast<int>(hexIndex)});
        }
}

void BoardTopology::BuildHexEdges()
{
    std::set<EndpointPair> pairs;
    for (const auto& corners : m_hexVertices)
        for (int side = 0; side < IBoard::SIDES_PER_HEX; ++side)
            pairs.insert(EndpointsOfSide(corners, side));

    std::map<EndpointPair, EdgeId> edgeIds;
    for (const EndpointPair& pair : pairs)
    {
        const EdgeId edge{static_cast<int>(edgeIds.size())};
        edgeIds.emplace(pair, edge);
        m_edgeEndpoints[IndexOf(edge.id)] = pair;
    }

    for (std::size_t hexIndex = 0; hexIndex < m_hexVertices.size(); ++hexIndex)
        for (int side = 0; side < IBoard::SIDES_PER_HEX; ++side)
            m_hexEdges[hexIndex][IndexOf(side)] = edgeIds.at(EndpointsOfSide(m_hexVertices[hexIndex], side));
}

void BoardTopology::BuildHexNeighbors(const std::vector<Coordinates::Axial>& hexes)
{
    std::map<Coordinates::Axial, HexId> hexIds;
    for (const Coordinates::Axial& hex : hexes)
        hexIds.emplace(hex, HexId{static_cast<int>(hexIds.size())});

    for (std::size_t hexIndex = 0; hexIndex < hexes.size(); ++hexIndex)
        for (int side = 0; side < IBoard::SIDES_PER_HEX; ++side)
        {
            const auto found = hexIds.find(Coordinates::Neighbor(hexes[hexIndex], side));
            if (found != hexIds.end())
                m_hexNeighbors[hexIndex][IndexOf(side)] = found->second;
        }
}

void BoardTopology::BuildVertexTables()
{
    // Edges come in increasing id order, so each vertex gets its edges already sorted.
    for (int edgeId = 0; edgeId < IBoard::EDGE_COUNT; ++edgeId)
    {
        const auto& [first, second] = m_edgeEndpoints[IndexOf(edgeId)];
        m_vertexEdges[IndexOf(first.id)].push_back(EdgeId{edgeId});
        m_vertexEdges[IndexOf(second.id)].push_back(EdgeId{edgeId});
        m_vertexNeighbors[IndexOf(first.id)].push_back(second);
        m_vertexNeighbors[IndexOf(second.id)].push_back(first);
    }
    for (std::vector<VertexId>& neighbors : m_vertexNeighbors)
        std::sort(neighbors.begin(), neighbors.end());
}

const std::array<VertexId, IBoard::SIDES_PER_HEX>& BoardTopology::VerticesOfHex(HexId hex) const
{
    return m_hexVertices.at(IndexOf(hex.id));
}

const std::array<EdgeId, IBoard::SIDES_PER_HEX>& BoardTopology::EdgesOfHex(HexId hex) const
{
    return m_hexEdges.at(IndexOf(hex.id));
}

std::optional<HexId> BoardTopology::NeighborHex(HexId hex, int side) const
{
    return m_hexNeighbors.at(IndexOf(hex.id)).at(IndexOf(side));
}

const std::vector<HexId>& BoardTopology::HexesOfVertex(VertexId vertex) const
{
    return m_vertexHexes.at(IndexOf(vertex.id));
}

const std::vector<VertexId>& BoardTopology::NeighborVertices(VertexId vertex) const
{
    return m_vertexNeighbors.at(IndexOf(vertex.id));
}

const std::vector<EdgeId>& BoardTopology::EdgesOfVertex(VertexId vertex) const
{
    return m_vertexEdges.at(IndexOf(vertex.id));
}

const std::array<VertexId, 2>& BoardTopology::Endpoints(EdgeId edge) const
{
    return m_edgeEndpoints.at(IndexOf(edge.id));
}
} // namespace CatanGame
