#include "ui/panels/ActionsPanel.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Labels.h"

#include <array>
#include <vector>

namespace catan::ui
{

namespace
{

constexpr Color kActiveButton{214, 142, 40};
constexpr int kButtonsPerRow = 2;

struct IntentGroup
{
    const char* title;
    std::vector<PlayerIntent> intents;
};

const std::array<IntentGroup, 3> kIntentGroups{{
    {"Turn", {PlayerIntent::RollDice, PlayerIntent::EndTurn}},
    {"Build",
     {PlayerIntent::BuildRoad, PlayerIntent::BuildSettlement, PlayerIntent::BuildCity,
      PlayerIntent::BuyDevelopmentCard}},
    {"Trade and robber", {PlayerIntent::Trade, PlayerIntent::MoveRobber}},
}};

} // namespace

std::optional<PlayerIntent> ActionsPanel::Draw(const Rect& area, const IGameConnection& connection,
                                               std::optional<PlayerIntent> pendingPlacement,
                                               const UiFonts& fonts) const
{
    const ScopedPanel panel("##Actions", area);
    DrawPanelTitle(fonts.bold, "Actions");

    std::optional<PlayerIntent> clickedIntent;
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    for (const IntentGroup& group : kIntentGroups)
    {
        ImGui::SeparatorText(group.title);
        const float buttonWidth = (ImGui::GetContentRegionAvail().x - spacing) / kButtonsPerRow;
        for (std::size_t i = 0; i < group.intents.size(); ++i)
        {
            if (i % kButtonsPerRow != 0)
            {
                ImGui::SameLine();
            }
            const PlayerIntent intent = group.intents[i];
            if (DrawIntentButton(intent, connection.IsIntentAvailable(intent), pendingPlacement == intent,
                                 buttonWidth))
            {
                clickedIntent = intent;
            }
        }
    }

    if (pendingPlacement)
    {
        ImGui::Spacing();
        ImGui::TextWrapped("%s", labels::PlacementHint(*pendingPlacement));
        ImGui::TextDisabled("Esc or right click: cancel");
    }
    return clickedIntent;
}

bool ActionsPanel::DrawIntentButton(PlayerIntent intent, bool isAvailable, bool isActive, float width)
{
    if (isActive)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ToImVec4(kActiveButton));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ToImVec4(kActiveButton.Scaled(1.1f)));
    }
    ImGui::BeginDisabled(!isAvailable);
    const bool isClicked = ImGui::Button(labels::ForIntent(intent), ImVec2(width, ImGui::GetFrameHeight() * 1.25f));
    ImGui::EndDisabled();
    if (isActive)
    {
        ImGui::PopStyleColor(2);
    }
    if (!isAvailable)
    {
        ImGui::SetItemTooltip("Not available right now.");
    }
    return isClicked;
}

} // namespace catan::ui
