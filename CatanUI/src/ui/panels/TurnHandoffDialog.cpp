#include "ui/panels/TurnHandoffDialog.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Palette.h"

#include <imgui.h>

#include <format>

namespace catan::ui
{

namespace
{

constexpr const char* kPopupId = "##TurnHandoff";

} // namespace

void TurnHandoffDialog::Open()
{
    m_shouldOpen = true;
}

bool TurnHandoffDialog::Draw(const PlayerSnapshot& nextPlayer, const UiFonts& fonts)
{
    if (m_shouldOpen)
    {
        ImGui::OpenPopup(kPopupId);
        m_shouldOpen = false;
    }

    PrepareCenteredModal();
    constexpr ImGuiWindowFlags kFlags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar;
    if (!ImGui::BeginPopupModal(kPopupId, nullptr, kFlags))
    {
        return false;
    }

    {
        const ScopedFont titleFont(fonts.bold, 1.6f);
        DrawColorChip(palette::ForPlayer(nextPlayer.color), ImGui::GetFontSize());
        ImGui::SameLine();
        ImGui::Text("%s's turn", nextPlayer.name.c_str());
    }
    ImGui::Spacing();
    ImGui::TextUnformatted("Pass the computer to this player.");
    ImGui::TextDisabled("Their cards appear after they confirm.");
    ImGui::Spacing();

    const bool isConfirmed = ImGui::Button(std::format("I am {}, start my turn", nextPlayer.name).c_str(),
                                           ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetFrameHeight() * 1.4f));
    if (isConfirmed)
    {
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
    return isConfirmed;
}

} // namespace catan::ui
