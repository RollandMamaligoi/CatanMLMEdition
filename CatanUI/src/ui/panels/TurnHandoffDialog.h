#pragma once

#include "game/GameSnapshot.h"
#include "ui/UiFonts.h"

namespace catan::ui
{

class TurnHandoffDialog
{
  public:
    void Open();

    bool Draw(const PlayerSnapshot& nextPlayer, const UiFonts& fonts);

  private:
    bool m_shouldOpen = false;
};

} // namespace catan::ui
