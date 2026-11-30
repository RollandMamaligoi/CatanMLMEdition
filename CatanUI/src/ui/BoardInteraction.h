#pragma once

#include "board/BoardHighlight.h"
#include "board/BoardHitTester.h"
#include "game/IGameConnection.h"

#include <optional>
#include <vector>

namespace catan::ui
{

class BoardInteraction
{
  public:
    static std::optional<BoardElementKind> GetTargetKind(PlayerIntent intent);

    void TogglePlacement(PlayerIntent intent, const IGameConnection& connection);
    void BeginPlacement(PlayerIntent intent, const IGameConnection& connection);
    void CancelPlacement();
    std::optional<PlayerIntent> GetPendingPlacement() const;

    void RefreshValidTargets(const IGameConnection& connection);

    void UpdateHover(const BoardHitTester& hitTester, std::optional<Vec2> boardPoint);
    std::optional<BoardElementRef> GetHoveredElement() const;

    bool ConfirmHoveredTarget(IGameConnection& connection);
    std::optional<int> GetFirstRoadBuildingEdge() const;
    void FinishRoadBuildingWithOneRoad(IGameConnection& connection);

    BoardHighlight CreateHighlight(Color playerColor) const;

  private:
    std::optional<PlayerIntent> m_pendingPlacement;
    std::optional<std::vector<int>> m_validTargets;
    std::optional<BoardElementRef> m_hovered;
    std::optional<int> m_firstRoadBuildingEdge;
};

} // namespace catan::ui
