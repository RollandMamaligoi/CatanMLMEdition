#include "render/SdlPainter.h"

#include <algorithm>
#include <numbers>

namespace catan::ui
{

namespace
{

SDL_FColor ToSdlColor(Color color)
{
    constexpr float kToUnit = 1.0f / 255.0f;
    return {static_cast<float>(color.r) * kToUnit, static_cast<float>(color.g) * kToUnit,
            static_cast<float>(color.b) * kToUnit, static_cast<float>(color.a) * kToUnit};
}

int CircleSegmentCount(float radius)
{
    return std::clamp(static_cast<int>(radius * 0.8f), 12, 64);
}

} // namespace

int SdlPainter::AddVertex(Vec2 position, const SDL_FColor& color)
{
    m_vertices.push_back(SDL_Vertex{{position.x, position.y}, color, {0.0f, 0.0f}});
    return static_cast<int>(m_vertices.size()) - 1;
}

void SdlPainter::FillTriangle(Vec2 a, Vec2 b, Vec2 c, Color color)
{
    const SDL_FColor sdlColor = ToSdlColor(color);
    m_indices.push_back(AddVertex(a, sdlColor));
    m_indices.push_back(AddVertex(b, sdlColor));
    m_indices.push_back(AddVertex(c, sdlColor));
}

void SdlPainter::FillConvexPolygon(std::span<const Vec2> points, Color color)
{
    if (points.size() < 3)
    {
        return;
    }
    const SDL_FColor sdlColor = ToSdlColor(color);
    const int first = AddVertex(points[0], sdlColor);
    for (std::size_t i = 1; i < points.size(); ++i)
    {
        AddVertex(points[i], sdlColor);
    }
    for (int i = 1; i + 1 < static_cast<int>(points.size()); ++i)
    {
        m_indices.insert(m_indices.end(), {first, first + i, first + i + 1});
    }
}

void SdlPainter::FillCircle(Vec2 center, float radius, Color color)
{
    const int segments = CircleSegmentCount(radius);
    const SDL_FColor sdlColor = ToSdlColor(color);
    const int centerIndex = AddVertex(center, sdlColor);
    for (int i = 0; i < segments; ++i)
    {
        const float angle = 2.0f * std::numbers::pi_v<float> * static_cast<float>(i) / static_cast<float>(segments);
        AddVertex(center + DirectionFromAngle(angle) * radius, sdlColor);
    }
    for (int i = 0; i < segments; ++i)
    {
        m_indices.insert(m_indices.end(), {centerIndex, centerIndex + 1 + i, centerIndex + 1 + (i + 1) % segments});
    }
}

void SdlPainter::FillRect(const Rect& rect, Color color)
{
    const Vec2 corners[] = {rect.Min(), {rect.x + rect.width, rect.y}, rect.Max(), {rect.x, rect.y + rect.height}};
    FillConvexPolygon(corners, color);
}

void SdlPainter::StrokeLine(Vec2 from, Vec2 to, float thickness, Color color)
{
    const Vec2 side = Perpendicular(Normalized(to - from)) * (thickness * 0.5f);
    const Vec2 quad[] = {from + side, to + side, to - side, from - side};
    FillConvexPolygon(quad, color);
}

void SdlPainter::StrokeClosedPolygon(std::span<const Vec2> points, float thickness, Color color)
{
    for (std::size_t i = 0; i < points.size(); ++i)
    {
        StrokeLine(points[i], points[(i + 1) % points.size()], thickness, color);
        FillCircle(points[i], thickness * 0.5f, color);
    }
}

void SdlPainter::Flush(SDL_Renderer* renderer)
{
    if (!m_indices.empty())
    {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_RenderGeometry(renderer, nullptr, m_vertices.data(), static_cast<int>(m_vertices.size()),
                           m_indices.data(), static_cast<int>(m_indices.size()));
    }
    m_vertices.clear();
    m_indices.clear();
}

} // namespace catan::ui
