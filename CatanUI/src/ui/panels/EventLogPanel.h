#pragma once

#include "core/Vec2.h"
#include "game/GameSnapshot.h"
#include "ui/GameEventLog.h"
#include "ui/UiFonts.h"

#include <cstddef>
#include <string>

namespace catan::ui
{

class EventLogPanel
{
  public:
    void Draw(const Rect& area, GameEventLog& eventLog, const GameSnapshot& snapshot, const UiFonts& fonts);

  private:
    void DrawEntries(const GameEventLog& eventLog, const GameSnapshot& snapshot);
    void DrawMessageInput(GameEventLog& eventLog, const GameSnapshot& snapshot);

    std::string m_draftMessage;
    std::size_t m_shownEntryCount = 0;
};

} // namespace catan::ui
