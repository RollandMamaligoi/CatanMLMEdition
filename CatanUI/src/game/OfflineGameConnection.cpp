#include "game/OfflineGameConnection.h"

#include "game/DefaultBoard.h"

#include <algorithm>

namespace catan::ui
{

namespace
{

constexpr int kStartingRoads = 15;
constexpr int kStartingSettlements = 5;
constexpr int kStartingCities = 4;

} // namespace

OfflineGameConnection::OfflineGameConnection() : m_snapshot(CreateDefaultBoard())
{
}

void OfflineGameConnection::AddListener(IGameListener* listener)
{
    if (listener != nullptr && std::ranges::find(m_listeners, listener) == m_listeners.end())
    {
        m_listeners.push_back(listener);
    }
}

void OfflineGameConnection::RemoveListener(IGameListener* listener)
{
    std::erase(m_listeners, listener);
}

const GameSnapshot& OfflineGameConnection::GetSnapshot() const
{
    return m_snapshot;
}

void OfflineGameConnection::StartGame(const std::vector<std::string>& playerNames)
{
    m_snapshot = CreateDefaultBoard();
    for (std::size_t i = 0; i < playerNames.size(); ++i)
    {
        PlayerSnapshot player;
        player.name = playerNames[i];
        player.color = static_cast<PlayerColor>(i);
        player.remainingRoads = kStartingRoads;
        player.remainingSettlements = kStartingSettlements;
        player.remainingCities = kStartingCities;
        m_snapshot.players.push_back(player);
    }
    NotifyListeners([](IGameListener& listener) { listener.OnGameStarted(); });
}

bool OfflineGameConnection::IsIntentAvailable(PlayerIntent) const
{
    return m_snapshot.HasStarted();
}

std::optional<std::vector<int>> OfflineGameConnection::GetValidTargets(PlayerIntent) const
{
    return std::nullopt;
}

void OfflineGameConnection::SendIntent(PlayerIntent intent, std::optional<int>)
{
    NotifyListeners(
        [intent](IGameListener& listener) { listener.OnIntentRejected(intent, RejectionReason::LogicNotConnected); });
}

void OfflineGameConnection::NotifyListeners(const std::function<void(IGameListener&)>& notify) const
{
    const std::vector<IGameListener*> listeners = m_listeners;
    for (IGameListener* listener : listeners)
    {
        notify(*listener);
    }
}

} // namespace catan::ui
