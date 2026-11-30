#include "board/BoardGeometry.h"

#include <algorithm>
#include <cfloat>
#include <numbers>

namespace catan::ui
{

namespace
{

constexpr float kSqrt3 = std::numbers::sqrt3_v<float>;

constexpr float kHarborMargin = 0.85f;

float CornerAngle(int corner)
{
    return std::numbers::pi_v<float> / 180.0f * (60.0f * static_cast<float>(corner) - 90.0f);
}

} // namespace

BoardGeometry::BoardGeometry(std::span<const TileSnapshot> tiles)
{
    for (const TileSnapshot& tile : tiles)
    {
        m_vertexCount = std::max(m_vertexCount, 1 + *std::ranges::max_element(tile.cornerIds));
        m_edgeCount = std::max(m_edgeCount, 1 + *std::ranges::max_element(tile.sideIds));
    }
    m_vertexPositions.resize(static_cast<std::size_t>(m_vertexCount));
    m_edgeSegments.resize(static_cast<std::size_t>(m_edgeCount));

    for (const TileSnapshot& tile : tiles)
    {
        const Vec2 center = GetHexCenter(tile.coord);
        const HexCorners corners = GetHexCorners(center);
        for (int corner = 0; corner < kHexSideCount; ++corner)
        {
            const auto index = static_cast<std::size_t>(corner);
            m_vertexPositions.at(static_cast<std::size_t>(tile.cornerIds[index])) = corners[index];
        }
        for (int side = 0; side < kHexSideCount; ++side)
        {
            const auto index = static_cast<std::size_t>(side);
            const auto next = static_cast<std::size_t>((side + 1) % kHexSideCount);
            m_edgeSegments.at(static_cast<std::size_t>(tile.sideIds[index])) = {corners[index], corners[next]};
        }
        m_tileCenters.push_back(center);
        m_tileCorners.push_back(tile.cornerIds);
        m_tileSides.push_back(tile.sideIds);
    }

    if (m_vertexPositions.empty())
    {
        return;
    }
    Vec2 min{FLT_MAX, FLT_MAX};
    Vec2 max{-FLT_MAX, -FLT_MAX};
    for (const Vec2 vertex : m_vertexPositions)
    {
        min = {std::min(min.x, vertex.x), std::min(min.y, vertex.y)};
        max = {std::max(max.x, vertex.x), std::max(max.y, vertex.y)};
    }
    m_bounds = {min.x - kHarborMargin, min.y - kHarborMargin, max.x - min.x + 2.0f * kHarborMargin,
                max.y - min.y + 2.0f * kHarborMargin};
}

Vec2 BoardGeometry::GetHexCenter(HexCoord coord)
{
    return {kSqrt3 * (static_cast<float>(coord.q) + static_cast<float>(coord.r) * 0.5f),
            1.5f * static_cast<float>(coord.r)};
}

BoardGeometry::HexCorners BoardGeometry::GetHexCorners(Vec2 center, float radius)
{
    HexCorners corners;
    for (int corner = 0; corner < kHexSideCount; ++corner)
    {
        corners[static_cast<std::size_t>(corner)] = center + DirectionFromAngle(CornerAngle(corner)) * radius;
    }
    return corners;
}

bool BoardGeometry::IsInsideHex(Vec2 point, Vec2 center)
{
    const float dx = std::abs(point.x - center.x);
    const float dy = std::abs(point.y - center.y);
    return dx <= kSqrt3 * 0.5f && dy + dx / kSqrt3 <= 1.0f;
}

int BoardGeometry::GetTileCount() const
{
    return static_cast<int>(m_tileCenters.size());
}

int BoardGeometry::GetVertexCount() const
{
    return m_vertexCount;
}

int BoardGeometry::GetEdgeCount() const
{
    return m_edgeCount;
}

Vec2 BoardGeometry::GetTileCenter(int tileIndex) const
{
    return m_tileCenters.at(static_cast<std::size_t>(tileIndex));
}

int BoardGeometry::GetTileCorner(int tileIndex, int corner) const
{
    return m_tileCorners.at(static_cast<std::size_t>(tileIndex)).at(static_cast<std::size_t>(corner));
}

int BoardGeometry::GetTileSide(int tileIndex, int side) const
{
    return m_tileSides.at(static_cast<std::size_t>(tileIndex)).at(static_cast<std::size_t>(side));
}

Vec2 BoardGeometry::GetSideOutwardDirection(int tileIndex, int side) const
{
    return Normalized(GetEdgeSegment(GetTileSide(tileIndex, side)).Midpoint() - GetTileCenter(tileIndex));
}

Vec2 BoardGeometry::GetVertexPosition(int vertexId) const
{
    return m_vertexPositions.at(static_cast<std::size_t>(vertexId));
}

const Segment& BoardGeometry::GetEdgeSegment(int edgeId) const
{
    return m_edgeSegments.at(static_cast<std::size_t>(edgeId));
}

const Rect& BoardGeometry::GetBounds() const
{
    return m_bounds;
}

} // namespace catan::ui
