#include "ui/BoardInteraction.h"

namespace catan::ui
{

std::optional<BoardElementKind> BoardInteraction::GetTargetKind(PlayerIntent intent)
{
    switch (intent)
    {
    case PlayerIntent::BuildRoad:
    case PlayerIntent::PlayRoadBuilding:
        return BoardElementKind::Edge;
    case PlayerIntent::BuildSettlement:
    case PlayerIntent::BuildCity:
        return BoardElementKind::Vertex;
    case PlayerIntent::MoveRobber:
        return BoardElementKind::Tile;
    default:
        return std::nullopt;
    }
}

void BoardInteraction::TogglePlacement(PlayerIntent intent, const IGameConnection& connection)
{
    if (m_pendingPlacement == intent)
    {
        CancelPlacement();
    }
    else
    {
        BeginPlacement(intent, connection);
    }
}

void BoardInteraction::BeginPlacement(PlayerIntent intent, const IGameConnection& connection)
{
    if (!GetTargetKind(intent))
    {
        return;
    }
    m_pendingPlacement = intent;
    RefreshValidTargets(connection);
}

void BoardInteraction::CancelPlacement()
{
    m_pendingPlacement.reset();
    m_validTargets.reset();
    m_firstRoadBuildingEdge.reset();
}

std::optional<PlayerIntent> BoardInteraction::GetPendingPlacement() const
{
    return m_pendingPlacement;
}

void BoardInteraction::RefreshValidTargets(const IGameConnection& connection)
{
    if (!m_pendingPlacement || m_firstRoadBuildingEdge)
    {
        return;
    }
    if (!connection.IsIntentAvailable(*m_pendingPlacement))
    {
        CancelPlacement();
        return;
    }
    m_validTargets = connection.GetValidTargets(*m_pendingPlacement);
}

void BoardInteraction::UpdateHover(const BoardHitTester& hitTester, std::optional<Vec2> boardPoint)
{
    if (!boardPoint)
    {
        m_hovered.reset();
        return;
    }
    const std::optional<BoardElementKind> targetKind =
        m_pendingPlacement ? GetTargetKind(*m_pendingPlacement) : std::nullopt;
    m_hovered = targetKind ? hitTester.FindElementAt(*boardPoint, *targetKind) : hitTester.FindElementAt(*boardPoint);
}

std::optional<BoardElementRef> BoardInteraction::GetHoveredElement() const
{
    return m_hovered;
}

bool BoardInteraction::ConfirmHoveredTarget(IGameConnection& connection)
{
    if (!m_hovered || !CreateHighlight({}).IsAllowedTarget(*m_hovered))
    {
        return false;
    }
    if (*m_pendingPlacement != PlayerIntent::PlayRoadBuilding)
    {
        connection.SendIntent(*m_pendingPlacement, m_hovered->id);
    }
    else if (!m_firstRoadBuildingEdge)
    {
        m_firstRoadBuildingEdge = m_hovered->id;
        m_validTargets.reset();
        return true;
    }
    else
    {
        connection.PlayRoadBuilding(*m_firstRoadBuildingEdge, m_hovered->id);
    }
    CancelPlacement();
    return true;
}

std::optional<int> BoardInteraction::GetFirstRoadBuildingEdge() const
{
    return m_firstRoadBuildingEdge;
}

void BoardInteraction::FinishRoadBuildingWithOneRoad(IGameConnection& connection)
{
    if (m_firstRoadBuildingEdge)
    {
        connection.PlayRoadBuilding(*m_firstRoadBuildingEdge, std::nullopt);
    }
    CancelPlacement();
}

BoardHighlight BoardInteraction::CreateHighlight(Color playerColor) const
{
    BoardHighlight highlight;
    highlight.pendingPlacement = m_pendingPlacement;
    highlight.targetKind = m_pendingPlacement ? GetTargetKind(*m_pendingPlacement).value_or(BoardElementKind::Tile)
                                              : BoardElementKind::Tile;
    highlight.validTargets = m_validTargets;
    highlight.playerColor = playerColor;
    highlight.hovered = m_hovered;
    highlight.chosenEdge = m_firstRoadBuildingEdge;
    return highlight;
}

} // namespace catan::ui
