#pragma once

#include "game/IGameConnection.h"

#include <functional>
#include <vector>

namespace catan::ui
{

class OfflineGameConnection final : public IGameConnection
{
  public:
    OfflineGameConnection();

    void AddListener(IGameListener* listener) override;
    void RemoveListener(IGameListener* listener) override;

    const GameSnapshot& GetSnapshot() const override;

    void StartGame(const std::vector<std::string>& playerNames) override;
    bool IsIntentAvailable(PlayerIntent intent) const override;
    std::optional<std::vector<int>> GetValidTargets(PlayerIntent intent) const override;
    void SendIntent(PlayerIntent intent, std::optional<int> targetId) override;

  private:
    void NotifyListeners(const std::function<void(IGameListener&)>& notify) const;

    GameSnapshot m_snapshot;
    std::vector<IGameListener*> m_listeners;
};

} // namespace catan::ui
