#pragma once

#include "core/Vec2.h"
#include "game/GameSnapshot.h"

#include <array>
#include <span>
#include <vector>

namespace catan::ui
{

struct Segment
{
    Vec2 from;
    Vec2 to;

    Vec2 Midpoint() const
    {
        return Lerp(from, to, 0.5f);
    }
};

class BoardGeometry
{
  public:
    using HexCorners = std::array<Vec2, kHexSideCount>;
    using HexElementIds = std::array<int, kHexSideCount>;

    explicit BoardGeometry(std::span<const TileSnapshot> tiles);

    static Vec2 GetHexCenter(HexCoord coord);
    static HexCorners GetHexCorners(Vec2 center, float radius = 1.0f);
    static bool IsInsideHex(Vec2 point, Vec2 center);

    int GetTileCount() const;
    int GetVertexCount() const;
    int GetEdgeCount() const;

    Vec2 GetTileCenter(int tileIndex) const;
    int GetTileCorner(int tileIndex, int corner) const;
    int GetTileSide(int tileIndex, int side) const;
    Vec2 GetSideOutwardDirection(int tileIndex, int side) const;

    Vec2 GetVertexPosition(int vertexId) const;
    const Segment& GetEdgeSegment(int edgeId) const;

    const std::vector<HexCoord>& GetSeaHexes() const;
    const Rect& GetBounds() const;

  private:
    std::vector<Vec2> m_tileCenters;
    std::vector<HexElementIds> m_tileCorners;
    std::vector<HexElementIds> m_tileSides;
    std::vector<Vec2> m_vertexPositions;
    std::vector<Segment> m_edgeSegments;
    std::vector<HexCoord> m_seaHexes;
    Rect m_bounds;
};

} // namespace catan::ui
