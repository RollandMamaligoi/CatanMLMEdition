#include "ui/panels/ActionsPanel.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Labels.h"

#include <array>
#include <format>
#include <string>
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

const std::array<IntentGroup, 4> kIntentGroups{{
    {"Turn", {PlayerIntent::RollDice, PlayerIntent::EndTurn}},
    {"Build",
     {PlayerIntent::BuildRoad, PlayerIntent::BuildSettlement, PlayerIntent::BuildCity,
      PlayerIntent::BuyDevelopmentCard}},
    {"Development cards",
     {PlayerIntent::PlayKnight, PlayerIntent::PlayRoadBuilding, PlayerIntent::PlayYearOfPlenty,
      PlayerIntent::PlayMonopoly}},
    {"Trade and robber", {PlayerIntent::Trade, PlayerIntent::MoveRobber}},
}};

std::optional<int> GetCountShownOnButton(const PlayerSnapshot& player, PlayerIntent intent)
{
    const auto cardsOf = [&](DevelopmentCard card) {
        return player.developmentCards[static_cast<std::size_t>(card)];
    };
    switch (intent)
    {
    case PlayerIntent::BuildRoad:
        return player.remainingRoads;
    case PlayerIntent::BuildSettlement:
        return player.remainingSettlements;
    case PlayerIntent::BuildCity:
        return player.remainingCities;
    case PlayerIntent::PlayKnight:
        return cardsOf(DevelopmentCard::Knight);
    case PlayerIntent::PlayRoadBuilding:
        return cardsOf(DevelopmentCard::RoadBuilding);
    case PlayerIntent::PlayYearOfPlenty:
        return cardsOf(DevelopmentCard::YearOfPlenty);
    case PlayerIntent::PlayMonopoly:
        return cardsOf(DevelopmentCard::Monopoly);
    default:
        return std::nullopt;
    }
}

std::string GetButtonLabel(const GameSnapshot& snapshot, PlayerIntent intent)
{
    const char* name = labels::ForIntent(intent);
    const std::optional<int> count =
        snapshot.HasStarted() ? GetCountShownOnButton(snapshot.GetCurrentPlayer(), intent) : std::nullopt;
    return count ? std::format("{} ({})###{}", name, *count, name) : std::string(name);
}

} // namespace

ActionsPanelResult ActionsPanel::Draw(const Rect& area, const IGameConnection& connection,
                                      std::optional<PlayerIntent> pendingPlacement, bool canUseOneRoad,
                                      const UiFonts& fonts) const
{
    const ScopedPanel panel("##Actions", area);
    DrawPanelTitle(fonts.bold, "Actions");

    ActionsPanelResult result;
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
            if (DrawIntentButton(GetButtonLabel(connection.GetSnapshot(), intent).c_str(),
                                 connection.IsIntentAvailable(intent), pendingPlacement == intent, buttonWidth))
            {
                result.clickedIntent = intent;
            }
        }
    }

    if (pendingPlacement)
    {
        ImGui::Spacing();
        ImGui::TextWrapped("%s", labels::PlacementHint(*pendingPlacement));
        if (canUseOneRoad)
        {
            result.useOneRoad = ImGui::Button("Use one road");
        }
        ImGui::TextDisabled("Esc or right click: cancel");
    }
    return result;
}

bool ActionsPanel::DrawIntentButton(const char* label, bool isAvailable, bool isActive, float width)
{
    if (isActive)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ToImVec4(kActiveButton));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ToImVec4(kActiveButton.Scaled(1.1f)));
    }
    ImGui::BeginDisabled(!isAvailable);
    const bool isClicked = ImGui::Button(label, ImVec2(width, ImGui::GetFrameHeight() * 1.2f));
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
