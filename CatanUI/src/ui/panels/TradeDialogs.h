#pragma once

#include "game/GameSnapshot.h"
#include "ui/UiFonts.h"
#include "ui/panels/DialogAnswer.h"

#include <optional>

namespace catan::ui
{

struct TradeRequest
{
    bool isWithBank = true;
    Resource bankGive = Resource::Brick;
    Resource bankReceive = Resource::Lumber;
    ResourceCounts given{};
    ResourceCounts asked{};
};

class TradeDialog
{
  public:
    void Reset();
    DialogAnswer Draw(const PlayerSnapshot& player, const UiFonts& fonts);
    const TradeRequest& GetRequest() const;

  private:
    void DrawBankTab();
    void DrawPlayersTab(const PlayerSnapshot& player);

    TradeRequest m_request;
};

class TradeAnswerDialog
{
  public:
    std::optional<bool> Draw(const TradeSnapshot& trade, int answeringPlayer, const GameSnapshot& snapshot,
                             const UiFonts& fonts) const;
};

} // namespace catan::ui
