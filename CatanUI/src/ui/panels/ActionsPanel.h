#pragma once

#include "core/Vec2.h"
#include "game/IGameConnection.h"
#include "ui/UiFonts.h"

#include <optional>

namespace catan::ui
{

class ActionsPanel
{
  public:
    std::optional<PlayerIntent> Draw(const Rect& area, const IGameConnection& connection,
                                     std::optional<PlayerIntent> pendingPlacement, const UiFonts& fonts) const;

  private:
    static bool DrawIntentButton(PlayerIntent intent, bool isAvailable, bool isActive, float width);
};

} // namespace catan::ui
