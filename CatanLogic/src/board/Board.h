#pragma once
#include "api/IBoard.h"
#include "board/BoardGenerator.h"
#include "board/BoardTopology.h"

#include <cstdint>

namespace CatanGame
{
// The standard board: 19 hexes, 54 vertices, 72 edges, with the terrains, number tokens and ports given by
// the seed. After construction it works only with ids and tables, never with coordinates.
class Board : public IBoard
{
  public:
    // The same seed always builds the same board.
    explicit Board(std::uint32_t seed);

    std::array<VertexId, SIDES_PER_HEX> GetVerticesOfHex(HexId hex) const override;
    std::array<EdgeId, SIDES_PER_HEX> GetEdgesOfHex(HexId hex) const override;
    std::optional<HexId> GetNeighborHex(HexId hex, int side) const override;
    std::vector<HexId> GetHexesOfVertex(VertexId vertex) const override;
    std::vector<VertexId> GetNeighborVertices(VertexId vertex) const override;
    std::vector<EdgeId> GetEdgesOfVertex(VertexId vertex) const override;
    std::array<VertexId, 2> GetEndpoints(EdgeId edge) const override;

    TerrainType GetTerrain(HexId hex) const override;
    std::optional<int> GetNumberToken(HexId hex) const override;
    HexId GetRobberHex() const override;
    std::vector<PlayerId> GetPlayersAdjacentToHex(HexId hex) const override;

    std::optional<PortType> GetPortAtVertex(VertexId vertex) const override;
    std::vector<PortType> GetPortsOfPlayer(PlayerId player) const override;

    std::optional<PlayerId> GetBuildingOwner(VertexId vertex) const override;
    std::optional<BuildingType> GetBuildingType(VertexId vertex) const override;
    std::optional<PlayerId> GetRoadOwner(EdgeId edge) const override;

    ActionResult CanPlaceSettlement(PlayerId player, VertexId vertex, bool requireConnectedRoad) const override;
    ActionResult CanPlaceRoad(PlayerId player, EdgeId edge) const override;
    ActionResult CanUpgradeToCity(PlayerId player, VertexId vertex) const override;

    std::vector<VertexId> GetLegalSettlementVertices(PlayerId player, bool requireConnectedRoad) const override;
    std::vector<EdgeId> GetLegalRoadEdges(PlayerId player) const override;
    int GetLongestRoadLength(PlayerId player) const override;

    // ---- Changing the board: only Game does this, through the concrete Board, not through IBoard ----
    // Each checks the matching CanPlace.../CanUpgradeToCity rule first and returns its answer: the board changes
    // only when the answer is OK. The board does not know about costs or piece supplies, Game checks those.
    ActionResult PlaceSettlement(PlayerId player, VertexId vertex, bool requireConnectedRoad);
    ActionResult PlaceRoad(PlayerId player, EdgeId edge);
    ActionResult UpgradeToCity(PlayerId player, VertexId vertex);

    // INVALID_POSITION for an id outside the board, ROBBER_ALREADY_THERE if the robber is on that hex already.
    ActionResult MoveRobber(HexId hex);

  private:
    struct Building
    {
        PlayerId owner;
        BuildingType type;
    };

    BoardTopology m_topology;
    BoardLayout m_layout;
    HexId m_robberHex;
    std::array<std::optional<Building>, VERTEX_COUNT> m_buildings;
    std::array<std::optional<PlayerId>, EDGE_COUNT> m_roads;

    bool HasBuildingOf(PlayerId player, VertexId vertex) const;
    bool HasBuildingOfAnother(PlayerId player, VertexId vertex) const;
    bool HasRoadAt(PlayerId player, VertexId vertex) const;
    // A building of the player stands on the vertex, or a road of the player reaches it. An opponent's building
    // on the vertex cuts the road, so a vertex held by an opponent never connects.
    bool ConnectsAt(PlayerId player, VertexId vertex) const;
};
} // namespace CatanGame
