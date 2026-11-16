#include "ui/Labels.h"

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
    case TurnStep::RollDice:
        return "Roll the dice";
    case TurnStep::MoveRobber:
        return "Move the robber";
    case TurnStep::Build:
        return "Build or end the turn";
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
        return "Development";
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

const char* ForRejection(RejectionReason reason)
{
    switch (reason)
    {
    case RejectionReason::LogicNotConnected:
        return "game logic is not connected yet.";
    case RejectionReason::NotAllowedNow:
        return "not allowed right now.";
    case RejectionReason::InvalidTarget:
        return "that spot is not valid.";
    case RejectionReason::NotEnoughResources:
        return "not enough resources.";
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
    default:
        return "";
    }
}

} // namespace catan::ui::labels
