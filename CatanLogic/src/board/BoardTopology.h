#pragma once
#include "api/IBoard.h"
#include "api/structs/EdgeId.h"
#include "api/structs/HexId.h"
#include "api/structs/VertexId.h"
#include "board/Coordinates.h"

#include <array>
#include <optional>
#include <vector>

namespace CatanGame
{
// Who touches whom on the board, as tables of ids. Built once from the axial coordinates in the constructor
// and never changed. Ids are given in a fixed order (see IBoard.h), so every run builds the same tables:
//   - hex ids follow Coordinates::AllHexes();
//   - vertex ids follow the position of the vertex, top to bottom, then left to right;
//   - edge ids follow the pair of vertex ids at its ends, in increasing order.
// Every query throws std::out_of_range for an id outside its range.
class BoardTopology
{
  public:
    BoardTopology();

    const std::array<VertexId, IBoard::SIDES_PER_HEX>& VerticesOfHex(HexId hex) const;
    const std::array<EdgeId, IBoard::SIDES_PER_HEX>& EdgesOfHex(HexId hex) const;
    std::optional<HexId> NeighborHex(HexId hex, int side) const;

    const std::vector<HexId>& HexesOfVertex(VertexId vertex) const;
    const std::vector<VertexId>& NeighborVertices(VertexId vertex) const;
    const std::vector<EdgeId>& EdgesOfVertex(VertexId vertex) const;

    // The ends of the edge, the smaller id first.
    const std::array<VertexId, 2>& Endpoints(EdgeId edge) const;

  private:
    std::array<std::array<VertexId, IBoard::SIDES_PER_HEX>, IBoard::HEX_COUNT> m_hexVertices;
    std::array<std::array<EdgeId, IBoard::SIDES_PER_HEX>, IBoard::HEX_COUNT> m_hexEdges;
    std::array<std::array<std::optional<HexId>, IBoard::SIDES_PER_HEX>, IBoard::HEX_COUNT> m_hexNeighbors;
    std::array<std::vector<HexId>, IBoard::VERTEX_COUNT> m_vertexHexes;
    std::array<std::vector<VertexId>, IBoard::VERTEX_COUNT> m_vertexNeighbors;
    std::array<std::vector<EdgeId>, IBoard::VERTEX_COUNT> m_vertexEdges;
    std::array<std::array<VertexId, 2>, IBoard::EDGE_COUNT> m_edgeEndpoints;

    void BuildHexVertices(const std::vector<Coordinates::Axial>& hexes);
    void BuildHexEdges();
    void BuildHexNeighbors(const std::vector<Coordinates::Axial>& hexes);
    void BuildVertexTables();
};
} // namespace CatanGame
