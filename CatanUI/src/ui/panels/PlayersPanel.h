#pragma once

#include "core/Vec2.h"
#include "game/GameSnapshot.h"
#include "ui/UiFonts.h"

namespace catan::ui
{

class PlayersPanel
{
  public:
    void Draw(const Rect& area, const GameSnapshot& snapshot, const UiFonts& fonts) const;

  private:
    static void DrawPlayerCard(int playerIndex, const PlayerSnapshot& player, bool isCurrentPlayer,
                               bool hasLongestRoad, bool hasLargestArmy, const UiFonts& fonts);
};

} // namespace catan::ui
