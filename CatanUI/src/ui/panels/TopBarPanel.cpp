#include "ui/panels/TopBarPanel.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Labels.h"
#include "ui/Palette.h"

#include <format>
#include <vector>

namespace catan::ui
{

namespace
{

constexpr Color kDieFace{246, 242, 232};
constexpr Color kDiePip{30, 30, 30};

std::vector<Vec2> GetPipLayout(int value)
{
    constexpr Vec2 kCenter{0.5f, 0.5f};
    constexpr Vec2 kTopLeft{0.25f, 0.25f};
    constexpr Vec2 kTopRight{0.75f, 0.25f};
    constexpr Vec2 kBottomLeft{0.25f, 0.75f};
    constexpr Vec2 kBottomRight{0.75f, 0.75f};
    constexpr Vec2 kMiddleLeft{0.25f, 0.5f};
    constexpr Vec2 kMiddleRight{0.75f, 0.5f};
    switch (value)
    {
    case 1:
        return {kCenter};
    case 2:
        return {kTopLeft, kBottomRight};
    case 3:
        return {kTopLeft, kCenter, kBottomRight};
    case 4:
        return {kTopLeft, kTopRight, kBottomLeft, kBottomRight};
    case 5:
        return {kTopLeft, kTopRight, kCenter, kBottomLeft, kBottomRight};
    case 6:
        return {kTopLeft, kTopRight, kMiddleLeft, kMiddleRight, kBottomLeft, kBottomRight};
    default:
        return {};
    }
}

void DrawDieFace(int value, float size)
{
    ImDrawList& drawList = *ImGui::GetWindowDrawList();
    const Vec2 topLeft = ToVec2(ImGui::GetCursorScreenPos());
    drawList.AddRectFilled(ToImVec2(topLeft), ToImVec2(topLeft + Vec2{size, size}), ToImU32(kDieFace), size * 0.18f);
    for (const Vec2 pip : GetPipLayout(value))
    {
        drawList.AddCircleFilled(ToImVec2(topLeft + pip * size), size * 0.09f, ToImU32(kDiePip));
    }
    ImGui::Dummy(ImVec2(size, size));
}

} // namespace

bool TopBarPanel::Draw(const Rect& area, const GameSnapshot& snapshot, const UiFonts& fonts) const
{
    const ScopedPanel panel("##TopBar", area, ImGuiWindowFlags_NoScrollbar);
    bool isNewGameRequested = false;

    if (ImGui::BeginTable("##TopBarLayout", 3, ImGuiTableFlags_SizingFixedFit))
    {
        ImGui::TableSetupColumn("menu", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("turn", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("dice", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableNextRow();

        ImGui::TableNextColumn();
        isNewGameRequested = ImGui::Button("New game", ImVec2(0.0f, ImGui::GetFrameHeight() * 1.5f));

        ImGui::TableNextColumn();
        DrawTurnBanner(snapshot, fonts);

        ImGui::TableNextColumn();
        DrawDice(snapshot, fonts);
        ImGui::EndTable();
    }
    return isNewGameRequested;
}

void TopBarPanel::DrawTurnBanner(const GameSnapshot& snapshot, const UiFonts& fonts)
{
    if (!snapshot.HasStarted())
    {
        ImGui::TextDisabled("Start a new game to choose the players.");
        return;
    }
    const PlayerSnapshot& player = snapshot.GetCurrentPlayer();
    {
        const ScopedFont titleFont(fonts.bold, 1.3f);
        DrawColorChip(palette::ForPlayer(player.color), ImGui::GetFontSize() * 0.8f);
        ImGui::SameLine();
        ImGui::Text("%s's turn", player.name.c_str());
    }
    const char* step = snapshot.turnStep ? labels::ForTurnStep(*snapshot.turnStep) : "waiting for game logic";
    ImGui::TextDisabled("Phase: %s", step);
}

void TopBarPanel::DrawDice(const GameSnapshot& snapshot, const UiFonts& fonts)
{
    if (!snapshot.lastRoll)
    {
        ImGui::TextDisabled("Dice not rolled yet.");
        return;
    }
    const CatanGame::DiceRoll roll = *snapshot.lastRoll;
    const float dieSize = ImGui::GetFrameHeight() * 1.5f;
    DrawDieFace(roll.first, dieSize);
    ImGui::SameLine();
    DrawDieFace(roll.second, dieSize);
    ImGui::SameLine();

    const ScopedFont totalFont(fonts.bold, 1.6f);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (dieSize - ImGui::GetFontSize()) * 0.5f);
    ImGui::TextUnformatted(std::format("= {}", roll.Total()).c_str());
}

} // namespace catan::ui
