#include "board/BoardViewport.h"

#include <algorithm>

namespace catan::ui
{

void BoardViewport::FitBoard(const Rect& boardBounds, const Rect& screenArea)
{
    if (boardBounds.width <= 0.0f || boardBounds.height <= 0.0f)
    {
        return;
    }
    m_pixelsPerUnit = std::max(0.01f, std::min(screenArea.width / boardBounds.width,
                                               screenArea.height / boardBounds.height));
    m_offset = screenArea.Center() - boardBounds.Center() * m_pixelsPerUnit;
}

Vec2 BoardViewport::ToScreen(Vec2 boardPoint) const
{
    return boardPoint * m_pixelsPerUnit + m_offset;
}

Vec2 BoardViewport::ToBoard(Vec2 screenPoint) const
{
    return (screenPoint - m_offset) / m_pixelsPerUnit;
}

float BoardViewport::ToPixels(float boardLength) const
{
    return boardLength * m_pixelsPerUnit;
}

} // namespace catan::ui
