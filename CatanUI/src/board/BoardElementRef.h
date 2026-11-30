#pragma once

#include <compare>

namespace catan::ui
{

enum class BoardElementKind
{
    Tile,
    Vertex,
    Edge
};

struct BoardElementRef
{
    BoardElementKind kind = BoardElementKind::Tile;
    int id = 0;

    bool operator==(const BoardElementRef&) const = default;
};

} // namespace catan::ui
