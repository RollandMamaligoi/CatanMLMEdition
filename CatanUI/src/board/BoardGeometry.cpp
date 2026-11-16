#include "board/BoardGeometry.h"

#include <algorithm>
#include <cfloat>
#include <map>
#include <numbers>
#include <utility>

namespace catan::ui
{

namespace
{

constexpr float kSqrt3 = std::numbers::sqrt3_v<float>;

using LatticePoint = std::pair<int, int>;

constexpr std::array<LatticePoint, kHexSideCount> kCornerLatticeOffsets{
    {{0, -2}, {1, -1}, {1, 1}, {0, 2}, {-1, 1}, {-1, -1}}};

constexpr std::array<HexCoord, kHexSideCount> kNeighborOffsets{{{1, 0}, {1, -1}, {0, -1}, {-1, 0}, {-1, 1}, {0, 1}}};

LatticePoint GetCornerLatticePoint(HexCoord coord, int corner)
{
    const auto [dx, dy] = kCornerLatticeOffsets[static_cast<std::size_t>(corner)];
    return {2 * coord.q + coord.r + dx, 3 * coord.r + dy};
}

float CornerAngle(int corner)
{
    return std::numbers::pi_v<float> / 180.0f * (60.0f * static_cast<float>(corner) - 90.0f);
}

bool ContainsCoord(const std::vector<HexCoord>& coords, HexCoord coord)
{
    return std::ranges::find(coords, coord) != coords.end();
}

} // namespace

BoardGeometry::BoardGeometry(std::span<const TileSnapshot> tiles)
{
    std::map<LatticePoint, int> vertexAtPoint;
    std::map<std::pair<int, int>, int> edgeBetween;
    std::vector<HexCoord> landHexes;

    for (const TileSnapshot& tile : tiles)
    {
        const Vec2 center = GetHexCenter(tile.coord);
        const HexCorners corners = GetHexCorners(center);
        HexElementIds cornerIds{};
        HexElementIds sideIds{};

        for (int corner = 0; corner < kHexSideCount; ++corner)
        {
            const auto [it, isNew] = vertexAtPoint.try_emplace(GetCornerLatticePoint(tile.coord, corner),
                                                               static_cast<int>(m_vertexPositions.size()));
            if (isNew)
            {
                m_vertexPositions.push_back(corners[static_cast<std::size_t>(corner)]);
            }
            cornerIds[static_cast<std::size_t>(corner)] = it->second;
        }
        for (int side = 0; side < kHexSideCount; ++side)
        {
            const int from = cornerIds[static_cast<std::size_t>(side)];
            const int to = cornerIds[static_cast<std::size_t>((side + 1) % kHexSideCount)];
            const auto [it, isNew] =
                edgeBetween.try_emplace(std::minmax(from, to), static_cast<int>(m_edgeSegments.size()));
            if (isNew)
            {
                m_edgeSegments.push_back({GetVertexPosition(from), GetVertexPosition(to)});
            }
            sideIds[static_cast<std::size_t>(side)] = it->second;
        }

        m_tileCenters.push_back(center);
        m_tileCorners.push_back(cornerIds);
        m_tileSides.push_back(sideIds);
        landHexes.push_back(tile.coord);
    }

    for (const HexCoord land : landHexes)
    {
        for (const HexCoord offset : kNeighborOffsets)
        {
            const HexCoord neighbor{land.q + offset.q, land.r + offset.r};
            if (!ContainsCoord(landHexes, neighbor) && !ContainsCoord(m_seaHexes, neighbor))
            {
                m_seaHexes.push_back(neighbor);
            }
        }
    }

    Vec2 min{FLT_MAX, FLT_MAX};
    Vec2 max{-FLT_MAX, -FLT_MAX};
    const auto includeHex = [&](HexCoord coord) {
        for (const Vec2 corner : GetHexCorners(GetHexCenter(coord)))
        {
            min = {std::min(min.x, corner.x), std::min(min.y, corner.y)};
            max = {std::max(max.x, corner.x), std::max(max.y, corner.y)};
        }
    };
    std::ranges::for_each(landHexes, includeHex);
    std::ranges::for_each(m_seaHexes, includeHex);
    m_bounds = landHexes.empty() ? Rect{} : Rect{min.x, min.y, max.x - min.x, max.y - min.y};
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
    return static_cast<int>(m_vertexPositions.size());
}

int BoardGeometry::GetEdgeCount() const
{
    return static_cast<int>(m_edgeSegments.size());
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

const std::vector<HexCoord>& BoardGeometry::GetSeaHexes() const
{
    return m_seaHexes;
}

const Rect& BoardGeometry::GetBounds() const
{
    return m_bounds;
}

} // namespace catan::ui
