#pragma once

#include "game/IGameConnection.h"
#include "game/IGameListener.h"

#include <optional>
#include <span>
#include <string>
#include <vector>

namespace catan::ui
{

enum class LogEntryKind
{
    Event,
    Chat,
    Warning
};

struct LogEntry
{
    LogEntryKind kind = LogEntryKind::Event;
    std::optional<int> authorIndex;
    std::string text;
};

class GameEventLog final : public IGameListener
{
  public:
    explicit GameEventLog(const IGameConnection& connection);

    void AddChatMessage(int authorIndex, std::string text);
    std::span<const LogEntry> GetEntries() const;

    void OnGameStarted() override;
    void OnGameChanged() override;
    void OnTurnChanged(int currentPlayerIndex) override;
    void OnGameEvent(std::optional<int> playerIndex, const std::string& text) override;
    void OnActionRejected(const std::string& action, const std::string& reason) override;

  private:
    const IGameConnection& m_connection;
    std::vector<LogEntry> m_entries;
};

} // namespace catan::ui
