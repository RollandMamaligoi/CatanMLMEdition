#pragma once

#include "game/GameSnapshot.h"
#include "ui/UiFonts.h"

namespace catan::ui
{

class TurnHandoffDialog
{
  public:
    bool Draw(const PlayerSnapshot& nextPlayer, const UiFonts& fonts) const;
};

class WinnerDialog
{
  public:
    bool Draw(const PlayerSnapshot& winner, const UiFonts& fonts) const;
};

} // namespace catan::ui
