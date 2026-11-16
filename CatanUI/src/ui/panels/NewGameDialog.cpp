#include "ui/panels/NewGameDialog.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Palette.h"

#include <imgui.h>

#include <format>
#include <string_view>

namespace catan::ui
{

namespace
{

constexpr const char* kPopupTitle = "New game";

std::string GetDefaultPlayerName(int index)
{
    return std::format("Player {}", index + 1);
}

} // namespace

NewGameDialog::NewGameDialog()
{
    for (int i = 0; i < kMaxPlayerCount; ++i)
    {
        auto& buffer = m_playerNames[static_cast<std::size_t>(i)];
        GetDefaultPlayerName(i).copy(buffer.data(), buffer.size() - 1);
    }
}

void NewGameDialog::Open(bool canCancel)
{
    m_shouldOpen = true;
    m_canCancel = canCancel;
}

std::optional<std::vector<std::string>> NewGameDialog::Draw(const UiFonts& fonts)
{
    if (m_shouldOpen)
    {
        ImGui::OpenPopup(kPopupTitle);
        m_shouldOpen = false;
    }

    PrepareCenteredModal();
    if (!ImGui::BeginPopupModal(kPopupTitle, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        return std::nullopt;
    }

    {
        const ScopedFont titleFont(fonts.bold, 1.2f);
        ImGui::TextUnformatted("All players share this computer.");
    }
    ImGui::Spacing();

    ImGui::TextUnformatted("Number of players:");
    for (int count = kMinPlayerCount; count <= kMaxPlayerCount; ++count)
    {
        ImGui::SameLine();
        ImGui::RadioButton(std::to_string(count).c_str(), &m_playerCount, count);
    }

    const float nameWidth = ImGui::GetFontSize() * 14.0f;
    for (int i = 0; i < m_playerCount; ++i)
    {
        DrawColorChip(palette::ForPlayer(static_cast<PlayerColor>(i)), ImGui::GetFontSize());
        ImGui::SameLine();
        ImGui::SetNextItemWidth(nameWidth);
        auto& buffer = m_playerNames[static_cast<std::size_t>(i)];
        ImGui::InputText(std::format("##PlayerName{}", i).c_str(), buffer.data(), buffer.size());
    }

    ImGui::Separator();
    std::optional<std::vector<std::string>> playerNames;
    if (ImGui::Button("Start game"))
    {
        playerNames = CollectPlayerNames();
        ImGui::CloseCurrentPopup();
    }
    if (m_canCancel)
    {
        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
        {
            ImGui::CloseCurrentPopup();
        }
    }
    ImGui::EndPopup();
    return playerNames;
}

std::vector<std::string> NewGameDialog::CollectPlayerNames() const
{
    std::vector<std::string> names;
    for (int i = 0; i < m_playerCount; ++i)
    {
        const std::string_view typed(m_playerNames[static_cast<std::size_t>(i)].data());
        const bool isBlank = typed.find_first_not_of(' ') == std::string_view::npos;
        names.push_back(isBlank ? GetDefaultPlayerName(i) : std::string(typed));
    }
    return names;
}

} // namespace catan::ui
