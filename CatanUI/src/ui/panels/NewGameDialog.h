#pragma once

#include "game/GameSnapshot.h"
#include "ui/UiFonts.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace catan::ui
{

class NewGameDialog
{
  public:
    NewGameDialog();

    void Open(bool canCancel);

    std::optional<std::vector<std::string>> Draw(const UiFonts& fonts);

  private:
    static constexpr std::size_t kMaxNameLength = 24;

    std::vector<std::string> CollectPlayerNames() const;

    bool m_shouldOpen = false;
    bool m_canCancel = false;
    int m_playerCount = kMaxPlayerCount;
    std::array<std::array<char, kMaxNameLength>, kMaxPlayerCount> m_playerNames{};
};

} // namespace catan::ui
