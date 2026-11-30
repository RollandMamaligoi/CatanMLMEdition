#include "board/Board.h"

#include "board/LongestRoad.h"

#include <cstddef>
#include <set>

namespace CatanGame
{
Board::Board(std::uint32_t seed)
    : m_topology(), m_layout(BoardGenerator::Generate(seed, m_topology)), m_robberHex(m_layout.desertHex)
{
}

#pragma region Structure
std::array<VertexId, IBoard::SIDES_PER_HEX> Board::GetVerticesOfHex(HexId hex) const
{
    return m_topology.VerticesOfHex(hex);
}

std::array<EdgeId, IBoard::SIDES_PER_HEX> Board::GetEdgesOfHex(HexId hex) const
{
    return m_topology.EdgesOfHex(hex);
}

std::optional<HexId> Board::GetNeighborHex(HexId hex, int side) const
{
    return m_topology.NeighborHex(hex, side);
}

std::vector<HexId> Board::GetHexesOfVertex(VertexId vertex) const
{
    return m_topology.HexesOfVertex(vertex);
}

std::vector<VertexId> Board::GetNeighborVertices(VertexId vertex) const
{
    return m_topology.NeighborVertices(vertex);
}

std::vector<EdgeId> Board::GetEdgesOfVertex(VertexId vertex) const
{
    return m_topology.EdgesOfVertex(vertex);
}

std::array<VertexId, 2> Board::GetEndpoints(EdgeId edge) const
{
    return m_topology.Endpoints(edge);
}
#pragma endregion

#pragma region Hexes, robber and ports
TerrainType Board::GetTerrain(HexId hex) const
{
    return m_layout.terrains.at(static_cast<std::size_t>(hex.id));
}

std::optional<int> Board::GetNumberToken(HexId hex) const
{
    return m_layout.numberTokens.at(static_cast<std::size_t>(hex.id));
}

HexId Board::GetRobberHex() const
{
    return m_robberHex;
}

std::optional<PortType> Board::GetPortAtVertex(VertexId vertex) const
{
    return m_layout.portAtVertex.at(static_cast<std::size_t>(vertex.id));
}
#pragma endregion

#pragma region What stands on the board
namespace
{
std::size_t IndexOf(int id)
{
    return static_cast<std::size_t>(id);
}

bool IsOnBoard(VertexId vertex)
{
    return vertex.id >= 0 && vertex.id < IBoard::VERTEX_COUNT;
}

bool IsOnBoard(EdgeId edge)
{
    return edge.id >= 0 && edge.id < IBoard::EDGE_COUNT;
}

bool IsOnBoard(HexId hex)
{
    return hex.id >= 0 && hex.id < IBoard::HEX_COUNT;
}
} // namespace

std::optional<PlayerId> Board::GetBuildingOwner(VertexId vertex) const
{
    const std::optional<Building>& building = m_buildings.at(IndexOf(vertex.id));
    return building ? std::optional<PlayerId>(building->owner) : std::nullopt;
}

std::optional<BuildingType> Board::GetBuildingType(VertexId vertex) const
{
    const std::optional<Building>& building = m_buildings.at(IndexOf(vertex.id));
    return building ? std::optional<BuildingType>(building->type) : std::nullopt;
}

std::optional<PlayerId> Board::GetRoadOwner(EdgeId edge) const
{
    return m_roads.at(IndexOf(edge.id));
}

std::vector<PlayerId> Board::GetPlayersAdjacentToHex(HexId hex) const
{
    std::set<PlayerId> owners;
    for (const VertexId vertex : m_topology.VerticesOfHex(hex))
        if (const std::optional<PlayerId> owner = GetBuildingOwner(vertex))
            owners.insert(*owner);
    return std::vector<PlayerId>(owners.begin(), owners.end());
}

std::vector<PortType> Board::GetPortsOfPlayer(PlayerId player) const
{
    std::set<PortType> ports;
    for (int vertex = 0; vertex < VERTEX_COUNT; ++vertex)
        if (HasBuildingOf(player, VertexId{vertex}))
            if (const std::optional<PortType> port = GetPortAtVertex(VertexId{vertex}))
                ports.insert(*port);
    return std::vector<PortType>(ports.begin(), ports.end());
}

bool Board::HasBuildingOf(PlayerId player, VertexId vertex) const
{
    return GetBuildingOwner(vertex) == player;
}

bool Board::HasBuildingOfAnother(PlayerId player, VertexId vertex) const
{
    const std::optional<PlayerId> owner = GetBuildingOwner(vertex);
    return owner && *owner != player;
}

bool Board::HasRoadAt(PlayerId player, VertexId vertex) const
{
    for (const EdgeId edge : m_topology.EdgesOfVertex(vertex))
        if (GetRoadOwner(edge) == player)
            return true;
    return false;
}

bool Board::ConnectsAt(PlayerId player, VertexId vertex) const
{
    if (HasBuildingOf(player, vertex))
        return true;
    return !HasBuildingOfAnother(player, vertex) && HasRoadAt(player, vertex);
}
#pragma endregion

#pragma region Placement rules
ActionResult Board::CanPlaceSettlement(PlayerId player, VertexId vertex, bool requireConnectedRoad) const
{
    if (!IsOnBoard(vertex))
        return ActionResult::INVALID_POSITION;
    if (GetBuildingOwner(vertex))
        return ActionResult::POSITION_OCCUPIED;
    for (const VertexId neighbor : m_topology.NeighborVertices(vertex))
        if (GetBuildingOwner(neighbor))
            return ActionResult::TOO_CLOSE_TO_SETTLEMENT;
    if (requireConnectedRoad && !HasRoadAt(player, vertex))
        return ActionResult::NOT_CONNECTED;
    return ActionResult::OK;
}

ActionResult Board::CanPlaceRoad(PlayerId player, EdgeId edge) const
{
    if (!IsOnBoard(edge))
        return ActionResult::INVALID_POSITION;
    if (GetRoadOwner(edge))
        return ActionResult::POSITION_OCCUPIED;
    const std::array<VertexId, 2> ends = m_topology.Endpoints(edge);
    if (!ConnectsAt(player, ends[0]) && !ConnectsAt(player, ends[1]))
        return ActionResult::NOT_CONNECTED;
    return ActionResult::OK;
}

ActionResult Board::CanUpgradeToCity(PlayerId player, VertexId vertex) const
{
    if (!IsOnBoard(vertex))
        return ActionResult::INVALID_POSITION;
    if (!HasBuildingOf(player, vertex) || GetBuildingType(vertex) != BuildingType::SETTLEMENT)
        return ActionResult::NO_SETTLEMENT_TO_UPGRADE;
    return ActionResult::OK;
}

std::vector<VertexId> Board::GetLegalSettlementVertices(PlayerId player, bool requireConnectedRoad) const
{
    std::vector<VertexId> legal;
    for (int vertex = 0; vertex < VERTEX_COUNT; ++vertex)
        if (CanPlaceSettlement(player, VertexId{vertex}, requireConnectedRoad) == ActionResult::OK)
            legal.push_back(VertexId{vertex});
    return legal;
}

std::vector<EdgeId> Board::GetLegalRoadEdges(PlayerId player) const
{
    std::vector<EdgeId> legal;
    for (int edge = 0; edge < EDGE_COUNT; ++edge)
        if (CanPlaceRoad(player, EdgeId{edge}) == ActionResult::OK)
            legal.push_back(EdgeId{edge});
    return legal;
}

int Board::GetLongestRoadLength(PlayerId player) const
{
    return LongestRoad::LengthOf(*this, player);
}
#pragma endregion

#pragma region Changing the board
ActionResult Board::PlaceSettlement(PlayerId player, VertexId vertex, bool requireConnectedRoad)
{
    const ActionResult result = CanPlaceSettlement(player, vertex, requireConnectedRoad);
    if (result == ActionResult::OK)
        m_buildings[IndexOf(vertex.id)] = Building{player, BuildingType::SETTLEMENT};
    return result;
}

ActionResult Board::PlaceRoad(PlayerId player, EdgeId edge)
{
    const ActionResult result = CanPlaceRoad(player, edge);
    if (result == ActionResult::OK)
        m_roads[IndexOf(edge.id)] = player;
    return result;
}

ActionResult Board::UpgradeToCity(PlayerId player, VertexId vertex)
{
    const ActionResult result = CanUpgradeToCity(player, vertex);
    if (result == ActionResult::OK)
        m_buildings[IndexOf(vertex.id)]->type = BuildingType::CITY;
    return result;
}

ActionResult Board::MoveRobber(HexId hex)
{
    if (!IsOnBoard(hex))
        return ActionResult::INVALID_POSITION;
    if (hex == m_robberHex)
        return ActionResult::ROBBER_ALREADY_THERE;
    m_robberHex = hex;
    return ActionResult::OK;
}
#pragma endregion
} // namespace CatanGame
