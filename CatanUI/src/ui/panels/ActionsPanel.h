#pragma once

#include "core/Vec2.h"
#include "game/IGameConnection.h"
#include "ui/UiFonts.h"

#include <optional>

namespace catan::ui
{

struct ActionsPanelResult
{
    std::optional<PlayerIntent> clickedIntent;
    bool useOneRoad = false;
};

class ActionsPanel
{
  public:
    ActionsPanelResult Draw(const Rect& area, const IGameConnection& connection,
                            std::optional<PlayerIntent> pendingPlacement, bool canUseOneRoad,
                            const UiFonts& fonts) const;

  private:
    static bool DrawIntentButton(const char* label, bool isAvailable, bool isActive, float width);
};

} // namespace catan::ui
