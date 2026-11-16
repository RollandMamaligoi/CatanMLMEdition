#pragma once

#include "game/GameSnapshot.h"
#include "game/IGameListener.h"
#include "game/PlayerIntent.h"

#include <optional>
#include <string>
#include <vector>

namespace catan::ui
{

class IGameConnection
{
  public:
    virtual ~IGameConnection() = default;

    virtual void AddListener(IGameListener* listener) = 0;
    virtual void RemoveListener(IGameListener* listener) = 0;

    virtual const GameSnapshot& GetSnapshot() const = 0;

    virtual void StartGame(const std::vector<std::string>& playerNames) = 0;
    virtual bool IsIntentAvailable(PlayerIntent intent) const = 0;
    virtual std::optional<std::vector<int>> GetValidTargets(PlayerIntent intent) const = 0;
    virtual void SendIntent(PlayerIntent intent, std::optional<int> targetId) = 0;
};

} // namespace catan::ui
