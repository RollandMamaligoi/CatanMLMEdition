#pragma once

#include <optional>
#include <string>

namespace catan::ui
{

class IGameListener
{
  public:
    virtual ~IGameListener() = default;

    virtual void OnGameStarted() = 0;
    virtual void OnGameChanged() = 0;
    virtual void OnTurnChanged(int currentPlayerIndex) = 0;
    virtual void OnGameEvent(std::optional<int> playerIndex, const std::string& text) = 0;
    virtual void OnActionRejected(const std::string& action, const std::string& reason) = 0;
};

} // namespace catan::ui
