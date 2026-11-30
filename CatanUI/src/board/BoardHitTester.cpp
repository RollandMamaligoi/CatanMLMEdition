#include "board/BoardHitTester.h"

#include <array>

namespace catan::ui
{

namespace
{

constexpr float kVertexHitRadius = 0.28f;
constexpr float kEdgeHitHalfWidth = 0.18f;

constexpr std::array kPriorityOrder{BoardElementKind::Vertex, BoardElementKind::Edge, BoardElementKind::Tile};

template <typename DistanceTo> std::optional<int> FindClosest(int count, float maxDistance, DistanceTo distanceTo)
{
    std::optional<int> closest;
    float closestDistance = maxDistance;
    for (int id = 0; id < count; ++id)
    {
        const float distance = distanceTo(id);
        if (distance <= closestDistance)
        {
            closest = id;
            closestDistance = distance;
        }
    }
    return closest;
}

} // namespace

BoardHitTester::BoardHitTester(const BoardGeometry& geometry) : m_geometry(geometry)
{
}

std::optional<BoardElementRef> BoardHitTester::FindElementAt(Vec2 boardPoint) const
{
    for (const BoardElementKind kind : kPriorityOrder)
    {
        if (const auto element = FindElementAt(boardPoint, kind))
        {
            return element;
        }
    }
    return std::nullopt;
}

std::optional<BoardElementRef> BoardHitTester::FindElementAt(Vec2 boardPoint, BoardElementKind onlyKind) const
{
    std::optional<int> id;
    switch (onlyKind)
    {
    case BoardElementKind::Vertex:
        id = FindVertexAt(boardPoint);
        break;
    case BoardElementKind::Edge:
        id = FindEdgeAt(boardPoint);
        break;
    case BoardElementKind::Tile:
        id = FindTileAt(boardPoint);
        break;
    }
    if (!id)
    {
        return std::nullopt;
    }
    return BoardElementRef{onlyKind, *id};
}

std::optional<int> BoardHitTester::FindVertexAt(Vec2 boardPoint) const
{
    return FindClosest(m_geometry.GetVertexCount(), kVertexHitRadius,
                       [&](int id) { return Length(boardPoint - m_geometry.GetVertexPosition(id)); });
}

std::optional<int> BoardHitTester::FindEdgeAt(Vec2 boardPoint) const
{
    return FindClosest(m_geometry.GetEdgeCount(), kEdgeHitHalfWidth, [&](int id) {
        const Segment& segment = m_geometry.GetEdgeSegment(id);
        return DistanceToSegment(boardPoint, segment.from, segment.to);
    });
}

std::optional<int> BoardHitTester::FindTileAt(Vec2 boardPoint) const
{
    for (int id = 0; id < m_geometry.GetTileCount(); ++id)
    {
        if (BoardGeometry::IsInsideHex(boardPoint, m_geometry.GetTileCenter(id)))
        {
            return id;
        }
    }
    return std::nullopt;
}

} // namespace catan::ui
