#include "ui/panels/PlayersPanel.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Labels.h"
#include "ui/Palette.h"

#include <algorithm>
#include <format>
#include <iterator>

namespace catan::ui
{

namespace
{

constexpr Color kCurrentPlayerBackground{58, 72, 98};
constexpr Color kOtherPlayerBackground{34, 42, 58};
constexpr int kInfoLineCount = 4;

void DrawCrown(float size)
{
    const Vec2 topLeft = ToVec2(ImGui::GetCursorScreenPos());
    const float top = topLeft.y + (ImGui::GetTextLineHeight() - size) * 0.5f;
    const auto at = [&](float x, float y) { return ImVec2(topLeft.x + x * size, top + y * size); };
    const ImVec2 outline[] = {at(0.0f, 1.0f),  at(0.0f, 0.3f), at(0.25f, 0.6f), at(0.5f, 0.15f),
                              at(0.75f, 0.6f), at(1.0f, 0.3f), at(1.0f, 1.0f)};

    ImDrawList& drawList = *ImGui::GetWindowDrawList();
    drawList.AddConcavePolyFilled(outline, static_cast<int>(std::size(outline)), ToImU32(palette::kCrownGold));
    drawList.AddPolyline(outline, static_cast<int>(std::size(outline)), ToImU32(palette::kCrownOutline),
                         ImDrawFlags_Closed, std::max(1.0f, size * 0.07f));
    for (const ImVec2 tip : {at(0.0f, 0.3f), at(0.5f, 0.15f), at(1.0f, 0.3f)})
    {
        drawList.AddCircleFilled(tip, size * 0.1f, ToImU32(palette::kCrownGold));
    }
    ImGui::Dummy(ImVec2(size, ImGui::GetTextLineHeight()));
    ImGui::SetItemTooltip("Longest road");
}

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
        DrawPlayerCard(playerIndex, snapshot.players[i], playerIndex == snapshot.currentPlayerIndex,
                       snapshot.longestRoadHolderIndex == playerIndex,
                       snapshot.largestArmyHolderIndex == playerIndex, fonts);
    }
}

void PlayersPanel::DrawPlayerCard(int playerIndex, const PlayerSnapshot& player, bool isCurrentPlayer,
                                  bool hasLongestRoad, bool hasLargestArmy, const UiFonts& fonts)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    const float stripWidth = ImGui::GetFontSize() * 0.4f;
    const float cardHeight =
        ImGui::GetTextLineHeightWithSpacing() * (kInfoLineCount + 0.2f) + style.WindowPadding.y * 2.0f;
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
    if (hasLongestRoad)
    {
        ImGui::SameLine();
        DrawCrown(ImGui::GetFontSize() * 1.1f);
    }
    if (isCurrentPlayer)
    {
        ImGui::SameLine();
        ImGui::TextColored(ToImVec4(playerColor), "(current turn)");
    }
    ImGui::TextDisabled("%s", labels::ForPlayerColor(player.color));
    if (hasLargestArmy)
    {
        ImGui::SameLine();
        ImGui::TextColored(ToImVec4(palette::kCrownGold), "Largest army");
    }
    const bool showsHiddenPoints = isCurrentPlayer && player.GetHiddenVictoryPoints() > 0;
    const std::string points = showsHiddenPoints
                                   ? std::format("{} ({})", player.victoryPoints, player.GetTotalVictoryPoints())
                                   : std::to_string(player.victoryPoints);
    ImGui::Text("Points: %s   Cards: %d", points.c_str(), player.GetTotalResources());
    ImGui::Text("Knights: %d   Longest road: %d", player.knights, player.longestRoadLength);
    ImGui::Unindent(stripWidth);

    ImGui::EndChild();
    ImGui::PopStyleColor(2);
}

} // namespace catan::ui
