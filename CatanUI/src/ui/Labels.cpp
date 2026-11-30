#include "ui/Labels.h"

#include <format>

namespace catan::ui::labels
{

const char* ForTerrain(Terrain terrain)
{
    switch (terrain)
    {
    case Terrain::Hills:
        return "Hills";
    case Terrain::Forest:
        return "Forest";
    case Terrain::Pasture:
        return "Pasture";
    case Terrain::Fields:
        return "Fields";
    case Terrain::Mountains:
        return "Mountains";
    case Terrain::Desert:
        return "Desert";
    }
    return "?";
}

const char* ForResource(Resource resource)
{
    switch (resource)
    {
    case Resource::Brick:
        return "Brick";
    case Resource::Lumber:
        return "Lumber";
    case Resource::Wool:
        return "Wool";
    case Resource::Grain:
        return "Grain";
    case Resource::Ore:
        return "Ore";
    }
    return "?";
}

const char* ForPlayerColor(PlayerColor color)
{
    switch (color)
    {
    case PlayerColor::Red:
        return "Red";
    case PlayerColor::Blue:
        return "Blue";
    case PlayerColor::White:
        return "White";
    case PlayerColor::Orange:
        return "Orange";
    }
    return "?";
}

const char* ForTurnStep(TurnStep step)
{
    switch (step)
    {
    case TurnStep::Setup:
        return "Place a settlement and a road";
    case TurnStep::RollDice:
        return "Roll the dice";
    case TurnStep::DiscardCards:
        return "Players with too many cards discard half";
    case TurnStep::MoveRobber:
        return "Move the robber";
    case TurnStep::Steal:
        return "Steal a card";
    case TurnStep::Build:
        return "Build, trade or end the turn";
    case TurnStep::Finished:
        return "Game over";
    }
    return "?";
}

const char* ForDevelopmentCard(DevelopmentCard card)
{
    switch (card)
    {
    case DevelopmentCard::Knight:
        return "Knight";
    case DevelopmentCard::VictoryPoint:
        return "Victory point";
    case DevelopmentCard::RoadBuilding:
        return "Road building";
    case DevelopmentCard::YearOfPlenty:
        return "Year of plenty";
    case DevelopmentCard::Monopoly:
        return "Monopoly";
    }
    return "?";
}

const char* ForIntent(PlayerIntent intent)
{
    switch (intent)
    {
    case PlayerIntent::RollDice:
        return "Roll dice";
    case PlayerIntent::BuildRoad:
        return "Road";
    case PlayerIntent::BuildSettlement:
        return "Settlement";
    case PlayerIntent::BuildCity:
        return "City";
    case PlayerIntent::BuyDevelopmentCard:
        return "Buy card";
    case PlayerIntent::PlayKnight:
        return "Knight";
    case PlayerIntent::PlayRoadBuilding:
        return "Road building";
    case PlayerIntent::PlayYearOfPlenty:
        return "Year of plenty";
    case PlayerIntent::PlayMonopoly:
        return "Monopoly";
    case PlayerIntent::Trade:
        return "Trade";
    case PlayerIntent::MoveRobber:
        return "Move robber";
    case PlayerIntent::EndTurn:
        return "End turn";
    }
    return "?";
}

const char* ForHarborRatio(HarborKind harbor)
{
    return harbor == HarborKind::Generic ? "3:1" : "2:1";
}

const char* ForBuilding(BuildingKind building)
{
    switch (building)
    {
    case BuildingKind::Settlement:
        return "Settlement";
    case BuildingKind::City:
        return "City";
    }
    return "?";
}

const char* PlacementHint(PlayerIntent intent)
{
    switch (intent)
    {
    case PlayerIntent::BuildRoad:
        return "Pick an edge for the road.";
    case PlayerIntent::BuildSettlement:
        return "Pick an intersection for the settlement.";
    case PlayerIntent::BuildCity:
        return "Pick one of your settlements to upgrade.";
    case PlayerIntent::MoveRobber:
        return "Pick the hex to move the robber to.";
    case PlayerIntent::PlayRoadBuilding:
        return "Pick up to two edges for free roads.";
    default:
        return "";
    }
}

std::string ForResourceCounts(const ResourceCounts& counts)
{
    std::string text;
    for (int index = 0; index < kResourceCount; ++index)
    {
        const int count = counts[static_cast<std::size_t>(index)];
        if (count > 0)
        {
            text += std::format("{}{} {}", text.empty() ? "" : ", ", count, ForResource(static_cast<Resource>(index)));
        }
    }
    return text.empty() ? "nothing" : text;
}

} // namespace catan::ui::labels
