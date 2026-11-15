#pragma once
#include "api/enums/ActionResult.h"
#include "api/enums/BuildingType.h"
#include "api/enums/PortType.h"
#include "api/enums/TerrainType.h"
#include "api/structs/EdgeId.h"
#include "api/structs/HexId.h"
#include "api/structs/PlayerId.h"
#include "api/structs/VertexId.h"

#include <array>
#include <optional>
#include <vector>

namespace CatanGame
{
// Read-only view of the board, for the UI and for anyone else outside the logic.
// Changing the board (placing pieces, moving the robber) is done only by Game, through the concrete Board.
//
// Ids: HexId 0..18, VertexId 0..53, EdgeId 0..71. Nobody outside Board sees coordinates.
// Queries with an id outside these ranges are a programming error. Only the CanPlace... rules accept
// any id and answer INVALID_POSITION, because the ids they receive come straight from player input.
//
// ---- Contract with the UI (fixed by tests) ----
//
// Hexes are numbered row by row, left to right, in rows of 3-4-5-4-3:
//   row 0: 0..2   row 1: 3..6   row 2: 7..11   row 3: 12..15   row 4: 16..18
// Hexes are drawn with a corner pointing up.
//
// The six corners of a hex, in the order GetVerticesOfHex returns them (clockwise, starting at the top):
//   0 top, 1 upper right, 2 lower right, 3 bottom, 4 lower left, 5 upper left.
// The six sides, in the order GetEdgesOfHex returns them: side i joins corners i and (i + 1) % 6, so
//   0 upper right, 1 right, 2 lower right, 3 lower left, 4 left, 5 upper left.
// GetNeighborHex(hex, side) uses the same side numbers: it is the hex across that side.
class IBoard
{
  public:
    static constexpr int HEX_COUNT = 19;
    static constexpr int VERTEX_COUNT = 54;
    static constexpr int EDGE_COUNT = 72;
    static constexpr int SIDES_PER_HEX = 6;

    virtual ~IBoard() = default;

    // ---- Structure ----
    virtual std::array<VertexId, SIDES_PER_HEX> GetVerticesOfHex(HexId hex) const = 0;
    virtual std::array<EdgeId, SIDES_PER_HEX> GetEdgesOfHex(HexId hex) const = 0;

    // The hex across `side` (0..5), or nothing at the border of the board.
    virtual std::optional<HexId> GetNeighborHex(HexId hex, int side) const = 0;

    // The 1 to 3 hexes a vertex touches, in increasing id order.
    virtual std::vector<HexId> GetHexesOfVertex(VertexId vertex) const = 0;

    // The 2 or 3 vertices one edge away, and the 2 or 3 edges that end here, in increasing id order.
    virtual std::vector<VertexId> GetNeighborVertices(VertexId vertex) const = 0;
    virtual std::vector<EdgeId> GetEdgesOfVertex(VertexId vertex) const = 0;

    // The two ends of an edge: the first has the smaller id.
    virtual std::array<VertexId, 2> GetEndpoints(EdgeId edge) const = 0;

    // ---- Hexes and robber ----
    virtual TerrainType GetTerrain(HexId hex) const = 0;

    // The number token (2..12 without 7), or nothing for the desert.
    virtual std::optional<int> GetNumberToken(HexId hex) const = 0;
    virtual HexId GetRobberHex() const = 0;

    // The players with a building on a corner of the hex, each once, in increasing id order.
    virtual std::vector<PlayerId> GetPlayersAdjacentToHex(HexId hex) const = 0;

    // ---- Ports ----
    virtual std::optional<PortType> GetPortAtVertex(VertexId vertex) const = 0;

    // The ports a player's buildings touch, each type once.
    virtual std::vector<PortType> GetPortsOfPlayer(PlayerId player) const = 0;

    // ---- What stands on the board ----
    virtual std::optional<PlayerId> GetBuildingOwner(VertexId vertex) const = 0;
    virtual std::optional<BuildingType> GetBuildingType(VertexId vertex) const = 0;
    virtual std::optional<PlayerId> GetRoadOwner(EdgeId edge) const = 0;

    // ---- Placement rules (nothing is placed, only checked) ----
    // `requireConnectedRoad` is false in the setup phase, when a settlement needs no road.
    // OK, INVALID_POSITION, POSITION_OCCUPIED, TOO_CLOSE_TO_SETTLEMENT or NOT_CONNECTED.
    virtual ActionResult CanPlaceSettlement(PlayerId player, VertexId vertex, bool requireConnectedRoad) const = 0;

    // OK, INVALID_POSITION, POSITION_OCCUPIED or NOT_CONNECTED (no own road or building at either end, or the
    // only link goes through a vertex held by an opponent).
    virtual ActionResult CanPlaceRoad(PlayerId player, EdgeId edge) const = 0;

    // OK, INVALID_POSITION or NO_SETTLEMENT_TO_UPGRADE (nothing there, an opponent's, or already a city).
    virtual ActionResult CanUpgradeToCity(PlayerId player, VertexId vertex) const = 0;

    // ---- Queries for the UI ----
    // Every position where the matching CanPlace... answers OK, in increasing id order.
    virtual std::vector<VertexId> GetLegalSettlementVertices(PlayerId player, bool requireConnectedRoad) const = 0;
    virtual std::vector<EdgeId> GetLegalRoadEdges(PlayerId player) const = 0;

    // Length of the player's longest continuous road. Roads broken by an opponent's building do not connect.
    virtual int GetLongestRoadLength(PlayerId player) const = 0;
};
} // namespace CatanGame
