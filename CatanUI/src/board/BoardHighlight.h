#pragma once

#include "board/BoardElementRef.h"
#include "core/Color.h"
#include "game/PlayerIntent.h"

#include <algorithm>
#include <optional>
#include <vector>

namespace catan::ui
{

struct BoardHighlight
{
    std::optional<PlayerIntent> pendingPlacement;
    BoardElementKind targetKind = BoardElementKind::Tile;
    std::optional<std::vector<int>> validTargets;
    Color playerColor;
    std::optional<BoardElementRef> hovered;

    bool IsAllowedTarget(const BoardElementRef& element) const
    {
        if (!pendingPlacement || element.kind != targetKind)
        {
            return false;
        }
        return !validTargets || std::ranges::find(*validTargets, element.id) != validTargets->end();
    }
};

} // namespace catan::ui
