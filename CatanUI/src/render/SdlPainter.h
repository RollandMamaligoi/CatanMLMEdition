#pragma once

#include "core/Color.h"
#include "core/Vec2.h"

#include <SDL3/SDL_render.h>

#include <span>
#include <vector>

namespace catan::ui
{

class SdlPainter
{
  public:
    void FillTriangle(Vec2 a, Vec2 b, Vec2 c, Color color);
    void FillConvexPolygon(std::span<const Vec2> points, Color color);
    void FillCircle(Vec2 center, float radius, Color color);
    void FillRect(const Rect& rect, Color color);
    void StrokeLine(Vec2 from, Vec2 to, float thickness, Color color);
    void StrokeClosedPolygon(std::span<const Vec2> points, float thickness, Color color);

    void Flush(SDL_Renderer* renderer);

  private:
    int AddVertex(Vec2 position, const SDL_FColor& color);

    std::vector<SDL_Vertex> m_vertices;
    std::vector<int> m_indices;
};

} // namespace catan::ui
