#pragma once

#include "board/BoardElementRef.h"
#include "board/BoardGeometry.h"

#include <optional>

namespace catan::ui
{

class BoardHitTester
{
  public:
    explicit BoardHitTester(const BoardGeometry& geometry);

    std::optional<BoardElementRef> FindElementAt(Vec2 boardPoint) const;
    std::optional<BoardElementRef> FindElementAt(Vec2 boardPoint, BoardElementKind onlyKind) const;

  private:
    std::optional<int> FindVertexAt(Vec2 boardPoint) const;
    std::optional<int> FindEdgeAt(Vec2 boardPoint) const;
    std::optional<int> FindTileAt(Vec2 boardPoint) const;

    const BoardGeometry& m_geometry;
};

} // namespace catan::ui
