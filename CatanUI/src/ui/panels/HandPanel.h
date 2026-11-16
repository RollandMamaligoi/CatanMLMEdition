#pragma once

#include "core/Color.h"
#include "core/Vec2.h"
#include "game/GameSnapshot.h"
#include "ui/UiFonts.h"

namespace catan::ui
{

class HandPanel
{
  public:
    void Draw(const Rect& area, const GameSnapshot& snapshot, bool isHidden, const UiFonts& fonts) const;

  private:
    static void DrawCard(Vec2 topLeft, Vec2 size, Color background, const char* title, const char* value,
                         const UiFonts& fonts);
};

} // namespace catan::ui
