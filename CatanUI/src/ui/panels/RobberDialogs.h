#pragma once

#include "game/GameSnapshot.h"
#include "ui/UiFonts.h"
#include "ui/panels/DialogAnswer.h"

#include <optional>

namespace catan::ui
{

class DiscardDialog
{
  public:
    DialogAnswer Draw(const DiscardRequest& request, const PlayerSnapshot& player, const UiFonts& fonts);
    const ResourceCounts& GetSelection() const;

  private:
    int m_playerIndex = -1;
    ResourceCounts m_selection{};
};

class StealDialog
{
  public:
    std::optional<int> Draw(const GameSnapshot& snapshot, const UiFonts& fonts) const;
};

} // namespace catan::ui
