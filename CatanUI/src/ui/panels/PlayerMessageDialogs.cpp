#include "ui/panels/PlayerMessageDialogs.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Palette.h"

#include <imgui.h>

#include <format>

namespace catan::ui
{

namespace
{

void DrawPlayerHeadline(const PlayerSnapshot& player, const char* format, const UiFonts& fonts)
{
    const ScopedFont titleFont(fonts.bold, 1.6f);
    DrawColorChip(palette::ForPlayer(player.color), ImGui::GetFontSize());
    ImGui::SameLine();
    ImGui::TextUnformatted(std::vformat(format, std::make_format_args(player.name)).c_str());
}

bool DrawWideButton(const std::string& label)
{
    return ImGui::Button(label.c_str(), ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetFrameHeight() * 1.4f));
}

} // namespace

bool TurnHandoffDialog::Draw(const PlayerSnapshot& nextPlayer, const UiFonts& fonts) const
{
    DrawPlayerHeadline(nextPlayer, "{}'s turn", fonts);
    ImGui::Spacing();
    ImGui::TextUnformatted("Pass the computer to this player.");
    ImGui::TextDisabled("Their cards appear after they confirm.");
    ImGui::Spacing();
    return DrawWideButton(std::format("I am {}, start my turn", nextPlayer.name));
}

bool WinnerDialog::Draw(const PlayerSnapshot& winner, const UiFonts& fonts) const
{
    DrawPlayerHeadline(winner, "{} wins!", fonts);
    ImGui::Spacing();
    ImGui::Text("%s reached %d victory points.", winner.name.c_str(), winner.GetTotalVictoryPoints());
    ImGui::Spacing();
    return DrawWideButton("New game");
}

} // namespace catan::ui
