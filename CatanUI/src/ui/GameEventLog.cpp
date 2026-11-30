#include "ui/GameEventLog.h"

#include "ui/Labels.h"

#include <format>
#include <utility>

namespace catan::ui
{

GameEventLog::GameEventLog(const IGameConnection& connection) : m_connection(connection)
{
}

void GameEventLog::AddChatMessage(int authorIndex, std::string text)
{
    m_entries.push_back({LogEntryKind::Chat, authorIndex, std::move(text)});
}

std::span<const LogEntry> GameEventLog::GetEntries() const
{
    return m_entries;
}

void GameEventLog::OnGameStarted()
{
    m_entries.clear();
    const std::size_t playerCount = m_connection.GetSnapshot().players.size();
    m_entries.push_back({LogEntryKind::Event, std::nullopt, std::format("New game with {} players.", playerCount)});
}

void GameEventLog::OnGameChanged()
{
}

void GameEventLog::OnTurnChanged(int currentPlayerIndex)
{
    const std::string& name =
        m_connection.GetSnapshot().players.at(static_cast<std::size_t>(currentPlayerIndex)).name;
    m_entries.push_back({LogEntryKind::Event, currentPlayerIndex, std::format("{}'s turn.", name)});
}

void GameEventLog::OnGameEvent(std::optional<int> playerIndex, const std::string& text)
{
    m_entries.push_back({LogEntryKind::Event, playerIndex, text});
}

void GameEventLog::OnActionRejected(const std::string& action, const std::string& reason)
{
    m_entries.push_back({LogEntryKind::Warning, std::nullopt, std::format("{}: {}", action, reason)});
}

} // namespace catan::ui
