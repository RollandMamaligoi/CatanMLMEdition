#pragma once

#include "board/BoardGeometry.h"
#include "board/BoardHighlight.h"
#include "board/BoardViewport.h"
#include "game/GameSnapshot.h"
#include "render/SdlPainter.h"

#include <imgui.h>

#include <span>
#include <vector>

namespace catan::ui
{

class BoardRenderer
{
  public:
    BoardRenderer(const GameSnapshot& snapshot, const BoardGeometry& geometry, const BoardViewport& viewport,
                  const Rect& area, SdlPainter& shapes, ImDrawList& labels, ImFont* labelFont);

    void Draw(const BoardHighlight& highlight);

  private:
    void DrawSea();
    void DrawLandTile(int tileIndex, const TileSnapshot& tile);
    void DrawTerrainMotif(Terrain terrain, Vec2 center);
    void DrawNumberToken(Vec2 center, int numberToken);
    void DrawHarbor(const HarborSnapshot& harbor);
    void DrawRoad(int edgeId, Color color);
    void DrawSettlement(Vec2 position, Color color);
    void DrawCity(Vec2 position, Color color);
    void DrawBuilding(BuildingKind kind, Vec2 position, Color color);
    void DrawRobber(Vec2 tileCenter, Color color);
    void DrawPieces();
    void DrawValidTargets(const BoardHighlight& highlight);
    void DrawPlacementPreview(const BoardHighlight& highlight);
    void DrawHoverOutline(const BoardElementRef& element);

    Vec2 ToScreen(Vec2 boardPoint) const;
    float ToPixels(float boardLength) const;
    void FillHexagon(Vec2 center, float radius, Color color);
    void OutlineHexagon(Vec2 center, float radius, float thickness, Color color);
    void FillShape(Vec2 origin, float scale, std::span<const Vec2> shape, Color color);
    void OutlineShape(Vec2 origin, float scale, std::span<const Vec2> shape, float thickness, Color color);
    std::vector<Vec2> ToScreenPolygon(Vec2 origin, float scale, std::span<const Vec2> shape) const;
    void DrawLabel(Vec2 center, float size, Color color, const char* text);
    Color GetOwnerColor(int ownerIndex) const;

    const GameSnapshot& m_snapshot;
    const BoardGeometry& m_geometry;
    const BoardViewport& m_viewport;
    const Rect& m_area;
    SdlPainter& m_shapes;
    ImDrawList& m_labels;
    ImFont* m_labelFont;
};

} // namespace catan::ui
