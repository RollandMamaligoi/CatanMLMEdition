#pragma once

#include "game/GameSnapshot.h"
#include "game/PlayerIntent.h"
#include "ui/UiFonts.h"
#include "ui/panels/DialogAnswer.h"

namespace catan::ui
{

class CardChoiceDialog
{
  public:
    void Reset(PlayerIntent card);
    PlayerIntent GetCard() const;

    DialogAnswer Draw(const UiFonts& fonts);
    Resource GetFirstResource() const;
    Resource GetSecondResource() const;

  private:
    PlayerIntent m_card = PlayerIntent::PlayYearOfPlenty;
    Resource m_first = Resource::Brick;
    Resource m_second = Resource::Brick;
};

} // namespace catan::ui
