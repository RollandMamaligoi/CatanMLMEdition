#pragma once

#include "core/Vec2.h"
#include "game/GameSnapshot.h"
#include "ui/UiFonts.h"

namespace catan::ui
{

class TopBarPanel
{
  public:
    bool Draw(const Rect& area, const GameSnapshot& snapshot, const UiFonts& fonts) const;

  private:
    static void DrawTurnBanner(const GameSnapshot& snapshot, const UiFonts& fonts);
    static void DrawDice(const GameSnapshot& snapshot, const UiFonts& fonts);
};

} // namespace catan::ui
