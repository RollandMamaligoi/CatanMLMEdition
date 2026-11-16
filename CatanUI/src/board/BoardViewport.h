#pragma once

#include "core/Vec2.h"

namespace catan::ui
{

class BoardViewport
{
  public:
    void FitBoard(const Rect& boardBounds, const Rect& screenArea);

    Vec2 ToScreen(Vec2 boardPoint) const;
    Vec2 ToBoard(Vec2 screenPoint) const;
    float ToPixels(float boardLength) const;

  private:
    float m_pixelsPerUnit = 1.0f;
    Vec2 m_offset;
};

} // namespace catan::ui
