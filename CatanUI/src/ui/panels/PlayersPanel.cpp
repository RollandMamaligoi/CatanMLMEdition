#include "ui/panels/PlayersPanel.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Labels.h"
#include "ui/Palette.h"

#include <format>

namespace catan::ui
{

namespace
{

constexpr Color kCurrentPlayerBackground{58, 72, 98};
constexpr Color kOtherPlayerBackground{34, 42, 58};

} // namespace

void PlayersPanel::Draw(const Rect& area, const GameSnapshot& snapshot, const UiFonts& fonts) const
{
    const ScopedPanel panel("##Players", area);
    DrawPanelTitle(fonts.bold, "Players");
    if (!snapshot.HasStarted())
    {
        ImGui::TextDisabled("No players yet.");
        return;
    }
    for (std::size_t i = 0; i < snapshot.players.size(); ++i)
    {
        const int playerIndex = static_cast<int>(i);
        DrawPlayerCard(playerIndex, snapshot.players[i], playerIndex == snapshot.currentPlayerIndex, fonts);
    }
}

void PlayersPanel::DrawPlayerCard(int playerIndex, const PlayerSnapshot& player, bool isCurrentPlayer,
                                  const UiFonts& fonts)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    const float stripWidth = ImGui::GetFontSize() * 0.4f;
    const float cardHeight = ImGui::GetTextLineHeightWithSpacing() * 3.2f + style.WindowPadding.y * 2.0f;
    const Color playerColor = palette::ForPlayer(player.color);

    ImGui::PushStyleColor(ImGuiCol_ChildBg,
                          ToImVec4(isCurrentPlayer ? kCurrentPlayerBackground : kOtherPlayerBackground));
    ImGui::PushStyleColor(ImGuiCol_Border, ToImVec4(isCurrentPlayer ? playerColor : kOtherPlayerBackground));
    ImGui::BeginChild(std::format("##player{}", playerIndex).c_str(), ImVec2(0.0f, cardHeight),
                      ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar);

    const Vec2 cardMin = ToVec2(ImGui::GetWindowPos());
    ImGui::GetWindowDrawList()->AddRectFilled(ToImVec2(cardMin), ToImVec2(cardMin + Vec2{stripWidth, cardHeight}),
                                              ToImU32(playerColor), style.ChildRounding,
                                              ImDrawFlags_RoundCornersLeft);
    ImGui::Indent(stripWidth);
    {
        const ScopedFont nameFont(fonts.bold, 1.1f);
        ImGui::TextUnformatted(player.name.c_str());
    }
    if (isCurrentPlayer)
    {
        ImGui::SameLine();
        ImGui::TextColored(ToImVec4(playerColor), "(current turn)");
    }
    ImGui::TextDisabled("%s", labels::ForPlayerColor(player.color));
    ImGui::Text("Points: %d   Cards: %d", player.victoryPoints, player.GetTotalResources());
    ImGui::Unindent(stripWidth);

    ImGui::EndChild();
    ImGui::PopStyleColor(2);
}

} // namespace catan::ui
