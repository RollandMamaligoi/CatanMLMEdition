#pragma once

#include "game/PlayerIntent.h"

namespace catan::ui
{

class IGameListener
{
  public:
    virtual ~IGameListener() = default;

    virtual void OnGameStarted() = 0;
    virtual void OnGameChanged() = 0;
    virtual void OnTurnChanged(int currentPlayerIndex) = 0;
    virtual void OnIntentRejected(PlayerIntent intent, RejectionReason reason) = 0;
};

} // namespace catan::ui
