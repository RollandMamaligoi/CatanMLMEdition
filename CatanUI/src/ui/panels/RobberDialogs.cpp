#include "ui/panels/RobberDialogs.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Palette.h"
#include "ui/panels/ResourceWidgets.h"

#include <imgui.h>

#include <format>

namespace catan::ui
{

DialogAnswer DiscardDialog::Draw(const DiscardRequest& request, const PlayerSnapshot& player, const UiFonts& fonts)
{
    if (request.playerIndex != m_playerIndex)
    {
        m_playerIndex = request.playerIndex;
        m_selection = {};
    }

    DrawPanelTitle(fonts.bold, std::format("{} discards {} cards", player.name, request.cardCount).c_str());
    ImGui::TextDisabled("A 7 was rolled and you hold more than 7 cards.");
    ImGui::Spacing();
    DrawResourceCounters("##Discard", m_selection, player.resources);
    ImGui::Spacing();

    const int selected = TotalOf(m_selection);
    ImGui::Text("Selected: %d / %d", selected, request.cardCount);
    ImGui::BeginDisabled(selected != request.cardCount);
    const bool isConfirmed = ImGui::Button("Discard");
    ImGui::EndDisabled();
    return isConfirmed ? DialogAnswer::Confirmed : DialogAnswer::None;
}

const ResourceCounts& DiscardDialog::GetSelection() const
{
    return m_selection;
}

std::optional<int> StealDialog::Draw(const GameSnapshot& snapshot, const UiFonts& fonts) const
{
    DrawPanelTitle(fonts.bold, std::format("{} steals a card", snapshot.GetCurrentPlayer().name).c_str());
    ImGui::TextUnformatted("Pick a player next to the robber:");
    ImGui::Spacing();

    std::optional<int> victim;
    for (const int playerIndex : snapshot.stealCandidates)
    {
        const PlayerSnapshot& player = snapshot.players.at(static_cast<std::size_t>(playerIndex));
        DrawColorChip(palette::ForPlayer(player.color), ImGui::GetFontSize());
        ImGui::SameLine();
        if (ImGui::Button(std::format("{} ({} cards)", player.name, player.GetTotalResources()).c_str()))
        {
            victim = playerIndex;
        }
    }
    return victim;
}

} // namespace catan::ui
