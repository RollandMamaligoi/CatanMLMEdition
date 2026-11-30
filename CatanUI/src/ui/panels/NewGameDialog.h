#pragma once

#include "game/GameSnapshot.h"
#include "ui/UiFonts.h"
#include "ui/panels/DialogAnswer.h"

#include <array>
#include <string>
#include <vector>

namespace catan::ui
{

class NewGameDialog
{
  public:
    NewGameDialog();

    DialogAnswer Draw(const UiFonts& fonts, bool canCancel);
    std::vector<std::string> GetPlayerNames() const;

  private:
    static constexpr std::size_t kMaxNameLength = 24;

    int m_playerCount = kMaxPlayerCount;
    std::array<std::array<char, kMaxNameLength>, kMaxPlayerCount> m_playerNames{};
};

} // namespace catan::ui
