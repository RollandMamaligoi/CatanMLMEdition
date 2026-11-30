#include "ui/panels/EventLogPanel.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Palette.h"

#include <imgui_stdlib.h>

#include <string_view>

namespace catan::ui
{

namespace
{

std::string Trimmed(std::string_view text)
{
    constexpr std::string_view kWhitespace = " \t\r\n";
    const auto first = text.find_first_not_of(kWhitespace);
    if (first == std::string_view::npos)
    {
        return {};
    }
    const auto last = text.find_last_not_of(kWhitespace);
    return std::string(text.substr(first, last - first + 1));
}

const PlayerSnapshot& GetAuthor(const GameSnapshot& snapshot, const LogEntry& entry)
{
    return snapshot.players.at(static_cast<std::size_t>(*entry.authorIndex));
}

} // namespace

void EventLogPanel::Draw(const Rect& area, GameEventLog& eventLog, const GameSnapshot& snapshot,
                         const UiFonts& fonts)
{
    const ScopedPanel panel("##EventLog", area);
    DrawPanelTitle(fonts.bold, "Log and chat");
    DrawEntries(eventLog, snapshot);
    DrawMessageInput(eventLog, snapshot);
}

void EventLogPanel::DrawEntries(const GameEventLog& eventLog, const GameSnapshot& snapshot)
{
    ImGui::BeginChild("##Entries", ImVec2(0.0f, -ImGui::GetFrameHeightWithSpacing()), ImGuiChildFlags_Borders);
    for (const LogEntry& entry : eventLog.GetEntries())
    {
        switch (entry.kind)
        {
        case LogEntryKind::Event:
            if (entry.authorIndex)
            {
                DrawColorChip(palette::ForPlayer(GetAuthor(snapshot, entry).color), ImGui::GetFontSize() * 0.6f);
                ImGui::SameLine();
            }
            ImGui::TextWrapped("%s", entry.text.c_str());
            break;
        case LogEntryKind::Chat:
        {
            const PlayerSnapshot& author = GetAuthor(snapshot, entry);
            ImGui::TextColored(ToImVec4(palette::ForPlayer(author.color)), "%s:", author.name.c_str());
            ImGui::SameLine();
            ImGui::TextWrapped("%s", entry.text.c_str());
            break;
        }
        case LogEntryKind::Warning:
            ImGui::PushStyleColor(ImGuiCol_Text, ToImVec4(palette::kWarningText));
            ImGui::TextWrapped("%s", entry.text.c_str());
            ImGui::PopStyleColor();
            break;
        }
    }

    const bool hasNewEntries = eventLog.GetEntries().size() != m_shownEntryCount;
    const bool isAtBottom = ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 1.0f;
    if (hasNewEntries || isAtBottom)
    {
        ImGui::SetScrollHereY(1.0f);
    }
    m_shownEntryCount = eventLog.GetEntries().size();
    ImGui::EndChild();
}

void EventLogPanel::DrawMessageInput(GameEventLog& eventLog, const GameSnapshot& snapshot)
{
    const char* sendLabel = "Send";
    const float sendWidth = ImGui::CalcTextSize(sendLabel).x + ImGui::GetStyle().FramePadding.x * 2.0f;
    ImGui::BeginDisabled(!snapshot.HasStarted());
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - sendWidth - ImGui::GetStyle().ItemSpacing.x);
    const bool isEnterPressed = ImGui::InputTextWithHint("##Message", "Type a message...", &m_draftMessage,
                                                         ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    const bool isSendClicked = ImGui::Button(sendLabel);
    ImGui::EndDisabled();

    if (!isEnterPressed && !isSendClicked)
    {
        return;
    }
    const std::string message = Trimmed(m_draftMessage);
    if (!message.empty())
    {
        eventLog.AddChatMessage(snapshot.currentPlayerIndex, message);
    }
    m_draftMessage.clear();
    if (isEnterPressed)
    {
        ImGui::SetKeyboardFocusHere(-1);
    }
}

} // namespace catan::ui
