#include "board/BoardRenderer.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Labels.h"
#include "ui/Palette.h"

#include <array>
#include <cstdlib>
#include <numbers>
#include <string>

namespace catan::ui
{

namespace
{

constexpr float kTileOutlineWidth = 0.055f;
constexpr float kSeaOutlineWidth = 0.025f;
constexpr float kMotifDistance = 0.58f;
constexpr float kMotifSize = 0.12f;
constexpr int kMotifSlotCount = 6;
constexpr float kTokenRadius = 0.30f;
constexpr float kTokenFontSize = 0.30f;
constexpr float kPipRadius = 0.022f;
constexpr float kPipSpacing = 0.055f;
constexpr int kMaxPipCount = 5;
constexpr float kRoadWidth = 0.10f;
constexpr float kRoadOutlineWidth = 0.035f;
constexpr float kRoadEndInset = 0.16f;
constexpr float kPieceSize = 0.15f;
constexpr float kPieceOutlineWidth = 0.03f;
constexpr float kHarborDistance = 0.52f;
constexpr float kHarborRadius = 0.21f;
constexpr float kHarborFontSize = 0.17f;
constexpr float kPierWidth = 0.05f;
constexpr float kTargetRadius = 0.13f;
constexpr float kHoverWidth = 0.05f;

constexpr std::uint8_t kTargetAlpha = 150;
constexpr std::uint8_t kTileTargetAlpha = 60;
constexpr std::uint8_t kRobberPreviewAlpha = 190;

constexpr int kRobberMotifSlot = 3;
const Vec2 kRobberOffset{-kMotifDistance, 0.0f};

const BoardGeometry::HexCorners kUnitHexagon = BoardGeometry::GetHexCorners({}, 1.0f);

constexpr std::array<Vec2, 5> kSettlementShape{
    {{-1.0f, 0.9f}, {1.0f, 0.9f}, {1.0f, -0.15f}, {0.0f, -1.0f}, {-1.0f, -0.15f}}};
constexpr std::array<Vec2, 4> kCityBodyShape{{{-1.3f, -0.1f}, {1.3f, -0.1f}, {1.3f, 0.9f}, {-1.3f, 0.9f}}};
constexpr std::array<Vec2, 5> kCityTowerShape{
    {{-1.3f, -0.1f}, {0.2f, -0.1f}, {0.2f, -0.75f}, {-0.55f, -1.35f}, {-1.3f, -0.75f}}};

int GetProbabilityPipCount(int numberToken)
{
    return 6 - std::abs(7 - numberToken);
}

Vec2 MotifSlotOffset(int slot)
{
    const float angle = std::numbers::pi_v<float> / 3.0f * static_cast<float>(slot);
    return DirectionFromAngle(angle) * kMotifDistance;
}

} // namespace

BoardRenderer::BoardRenderer(const GameSnapshot& snapshot, const BoardGeometry& geometry,
                             const BoardViewport& viewport, SdlPainter& shapes, ImDrawList& labels, ImFont* labelFont)
    : m_snapshot(snapshot), m_geometry(geometry), m_viewport(viewport), m_shapes(shapes), m_labels(labels),
      m_labelFont(labelFont)
{
}

void BoardRenderer::Draw(const BoardHighlight& highlight)
{
    DrawSea();
    for (std::size_t i = 0; i < m_snapshot.tiles.size(); ++i)
    {
        DrawLandTile(static_cast<int>(i), m_snapshot.tiles[i]);
    }
    for (const HarborSnapshot& harbor : m_snapshot.harbors)
    {
        DrawHarbor(harbor);
    }
    DrawValidTargets(highlight);
    DrawPieces();
    DrawPlacementPreview(highlight);
    if (highlight.hovered && !highlight.pendingPlacement)
    {
        DrawHoverOutline(*highlight.hovered);
    }
}

void BoardRenderer::DrawSea()
{
    for (const HexCoord coord : m_geometry.GetSeaHexes())
    {
        const Vec2 center = BoardGeometry::GetHexCenter(coord);
        FillHexagon(center, 1.0f, palette::kSea);
        OutlineHexagon(center, 1.0f, kSeaOutlineWidth, palette::kSeaOutline);
    }
}

void BoardRenderer::DrawLandTile(int tileIndex, const TileSnapshot& tile)
{
    const Vec2 center = m_geometry.GetTileCenter(tileIndex);
    FillHexagon(center, 1.0f, palette::ForTerrain(tile.terrain));

    const bool hasRobber = m_snapshot.robberTileIndex == tileIndex;
    for (int slot = 0; slot < kMotifSlotCount; ++slot)
    {
        if (!(hasRobber && slot == kRobberMotifSlot))
        {
            DrawTerrainMotif(tile.terrain, center + MotifSlotOffset(slot));
        }
    }

    OutlineHexagon(center, 1.0f, kTileOutlineWidth, palette::kTileOutline);
    DrawNumberToken(center, tile.numberToken);
}

void BoardRenderer::DrawTerrainMotif(Terrain terrain, Vec2 center)
{
    const Color color = palette::ForTerrainMotif(terrain);
    const auto at = [&](float x, float y) { return ToScreen(center + Vec2{x, y} * kMotifSize); };
    const auto size = [&](float length) { return ToPixels(length * kMotifSize); };
    const auto fillRect = [&](float left, float top, float width, float height, Color fill) {
        const Vec2 topLeft = at(left, top);
        m_shapes.FillRect({topLeft.x, topLeft.y, size(width), size(height)}, fill);
    };

    switch (terrain)
    {
    case Terrain::Forest:
        fillRect(-0.15f, 0.4f, 0.3f, 0.6f, palette::kTreeTrunk);
        m_shapes.FillTriangle(at(0.0f, -1.1f), at(0.75f, 0.0f), at(-0.75f, 0.0f), color);
        m_shapes.FillTriangle(at(0.0f, -0.6f), at(0.95f, 0.5f), at(-0.95f, 0.5f), color);
        break;
    case Terrain::Hills:
        fillRect(-1.0f, -0.55f, 0.9f, 0.5f, color);
        fillRect(0.1f, -0.55f, 0.9f, 0.5f, color);
        fillRect(-0.45f, 0.05f, 0.9f, 0.5f, color);
        break;
    case Terrain::Pasture:
        m_shapes.FillCircle(at(0.0f, 0.0f), size(0.6f), color);
        m_shapes.FillCircle(at(0.65f, -0.25f), size(0.32f), palette::kSheepHead);
        break;
    case Terrain::Fields:
        m_shapes.StrokeLine(at(0.0f, 1.0f), at(0.0f, -0.9f), size(0.14f), color);
        for (const float y : {-0.7f, -0.3f, 0.1f})
        {
            m_shapes.FillCircle(at(-0.25f, y), size(0.2f), color);
            m_shapes.FillCircle(at(0.25f, y), size(0.2f), color);
        }
        break;
    case Terrain::Mountains:
        m_shapes.FillTriangle(at(0.0f, -1.0f), at(1.0f, 0.8f), at(-1.0f, 0.8f), color);
        m_shapes.FillTriangle(at(0.0f, -1.0f), at(0.36f, -0.35f), at(-0.36f, -0.35f), palette::kSnow);
        break;
    case Terrain::Desert:
    {
        std::vector<Vec2> dune;
        for (int i = 0; i <= 8; ++i)
        {
            const float angle = std::numbers::pi_v<float> * (1.0f + static_cast<float>(i) / 8.0f);
            const Vec2 direction = DirectionFromAngle(angle);
            dune.push_back(at(direction.x, 0.4f + direction.y * 0.6f));
        }
        m_shapes.FillConvexPolygon(dune, color);
        break;
    }
    }
}

void BoardRenderer::DrawNumberToken(Vec2 center, int numberToken)
{
    if (numberToken == 0)
    {
        return;
    }
    const int pips = GetProbabilityPipCount(numberToken);
    const Color textColor = pips == kMaxPipCount ? palette::kTokenHotText : palette::kTokenText;

    m_shapes.FillCircle(ToScreen(center), ToPixels(kTokenRadius), palette::kTokenOutline);
    m_shapes.FillCircle(ToScreen(center), ToPixels(kTokenRadius - 0.03f), palette::kTokenFace);

    const float firstPipX = -kPipSpacing * static_cast<float>(pips - 1) * 0.5f;
    for (int pip = 0; pip < pips; ++pip)
    {
        const Vec2 offset{firstPipX + kPipSpacing * static_cast<float>(pip), 0.16f};
        m_shapes.FillCircle(ToScreen(center + offset), ToPixels(kPipRadius), textColor);
    }
    DrawLabel(center + Vec2{0.0f, -0.04f}, kTokenFontSize, textColor, std::to_string(numberToken).c_str());
}

void BoardRenderer::DrawHarbor(const HarborSnapshot& harbor)
{
    const Segment& segment = m_geometry.GetEdgeSegment(m_geometry.GetTileSide(harbor.tileIndex, harbor.side));
    const Vec2 badge =
        segment.Midpoint() + m_geometry.GetSideOutwardDirection(harbor.tileIndex, harbor.side) * kHarborDistance;
    for (const Vec2 endpoint : {segment.from, segment.to})
    {
        m_shapes.StrokeLine(ToScreen(Lerp(endpoint, badge, 0.15f)), ToScreen(badge), ToPixels(kPierWidth),
                            palette::kPier);
    }

    const Color harborColor = palette::ForHarbor(harbor.kind);
    m_shapes.FillCircle(ToScreen(badge), ToPixels(kHarborRadius + 0.025f), palette::kPier);
    m_shapes.FillCircle(ToScreen(badge), ToPixels(kHarborRadius), harborColor);
    DrawLabel(badge, kHarborFontSize, palette::TextOn(harborColor), labels::ForHarborRatio(harbor.kind));
}

void BoardRenderer::DrawPieces()
{
    for (const RoadSnapshot& road : m_snapshot.roads)
    {
        DrawRoad(road.edgeId, GetOwnerColor(road.ownerIndex));
    }
    if (m_snapshot.robberTileIndex)
    {
        DrawRobber(m_geometry.GetTileCenter(*m_snapshot.robberTileIndex), palette::kRobber);
    }
    for (const BuildingSnapshot& building : m_snapshot.buildings)
    {
        DrawBuilding(building.kind, m_geometry.GetVertexPosition(building.vertexId),
                     GetOwnerColor(building.ownerIndex));
    }
}

void BoardRenderer::DrawRoad(int edgeId, Color color)
{
    const Segment& segment = m_geometry.GetEdgeSegment(edgeId);
    const Vec2 from = ToScreen(Lerp(segment.from, segment.to, kRoadEndInset));
    const Vec2 to = ToScreen(Lerp(segment.from, segment.to, 1.0f - kRoadEndInset));
    m_shapes.StrokeLine(from, to, ToPixels(kRoadWidth + kRoadOutlineWidth), palette::kPieceOutline.WithAlpha(color.a));
    m_shapes.StrokeLine(from, to, ToPixels(kRoadWidth), color);
}

void BoardRenderer::DrawSettlement(Vec2 position, Color color)
{
    FillShape(position, kPieceSize, kSettlementShape, color);
    OutlineShape(position, kPieceSize, kSettlementShape, kPieceOutlineWidth,
                 palette::kPieceOutline.WithAlpha(color.a));
}

void BoardRenderer::DrawCity(Vec2 position, Color color)
{
    const Color outline = palette::kPieceOutline.WithAlpha(color.a);
    FillShape(position, kPieceSize, kCityBodyShape, color);
    FillShape(position, kPieceSize, kCityTowerShape, color);
    OutlineShape(position, kPieceSize, kCityBodyShape, kPieceOutlineWidth, outline);
    OutlineShape(position, kPieceSize, kCityTowerShape, kPieceOutlineWidth, outline);
}

void BoardRenderer::DrawBuilding(BuildingKind kind, Vec2 position, Color color)
{
    if (kind == BuildingKind::City)
    {
        DrawCity(position, color);
    }
    else
    {
        DrawSettlement(position, color);
    }
}

void BoardRenderer::DrawRobber(Vec2 tileCenter, Color color)
{
    const Vec2 base = tileCenter + kRobberOffset;
    const Color outline = palette::kPieceOutline.WithAlpha(color.a);
    m_shapes.FillCircle(ToScreen(base + Vec2{0.0f, 0.06f}), ToPixels(0.14f), outline);
    m_shapes.FillCircle(ToScreen(base + Vec2{0.0f, 0.06f}), ToPixels(0.12f), color);
    m_shapes.FillCircle(ToScreen(base + Vec2{0.0f, -0.13f}), ToPixels(0.085f), outline);
    m_shapes.FillCircle(ToScreen(base + Vec2{0.0f, -0.13f}), ToPixels(0.07f), color);
}

void BoardRenderer::DrawValidTargets(const BoardHighlight& highlight)
{
    if (!highlight.pendingPlacement || !highlight.validTargets)
    {
        return;
    }
    for (const int id : *highlight.validTargets)
    {
        switch (highlight.targetKind)
        {
        case BoardElementKind::Tile:
            FillHexagon(m_geometry.GetTileCenter(id), 1.0f, palette::kHighlight.WithAlpha(kTileTargetAlpha));
            break;
        case BoardElementKind::Edge:
            DrawRoad(id, highlight.playerColor.WithAlpha(kTargetAlpha));
            break;
        case BoardElementKind::Vertex:
        {
            const Vec2 position = ToScreen(m_geometry.GetVertexPosition(id));
            m_shapes.FillCircle(position, ToPixels(kTargetRadius), palette::kHighlight.WithAlpha(kTargetAlpha));
            m_shapes.FillCircle(position, ToPixels(kTargetRadius * 0.7f), highlight.playerColor);
            break;
        }
        }
    }
}

void BoardRenderer::DrawPlacementPreview(const BoardHighlight& highlight)
{
    if (!highlight.hovered || !highlight.IsAllowedTarget(*highlight.hovered))
    {
        return;
    }
    const int id = highlight.hovered->id;
    switch (*highlight.pendingPlacement)
    {
    case PlayerIntent::BuildRoad:
        DrawRoad(id, highlight.playerColor);
        break;
    case PlayerIntent::BuildSettlement:
        DrawSettlement(m_geometry.GetVertexPosition(id), highlight.playerColor);
        break;
    case PlayerIntent::BuildCity:
        DrawCity(m_geometry.GetVertexPosition(id), highlight.playerColor);
        break;
    case PlayerIntent::MoveRobber:
        OutlineHexagon(m_geometry.GetTileCenter(id), 1.0f, kHoverWidth * 1.5f, palette::kHighlight);
        DrawRobber(m_geometry.GetTileCenter(id), palette::kRobber.WithAlpha(kRobberPreviewAlpha));
        break;
    default:
        break;
    }
}

void BoardRenderer::DrawHoverOutline(const BoardElementRef& element)
{
    const Color color = palette::kHighlight.WithAlpha(200);
    switch (element.kind)
    {
    case BoardElementKind::Tile:
        OutlineHexagon(m_geometry.GetTileCenter(element.id), 0.97f, kHoverWidth, color);
        break;
    case BoardElementKind::Edge:
    {
        const Segment& segment = m_geometry.GetEdgeSegment(element.id);
        m_shapes.StrokeLine(ToScreen(segment.from), ToScreen(segment.to), ToPixels(kHoverWidth), color);
        break;
    }
    case BoardElementKind::Vertex:
        m_shapes.FillCircle(ToScreen(m_geometry.GetVertexPosition(element.id)), ToPixels(kTargetRadius * 0.6f),
                            color);
        break;
    }
}

Vec2 BoardRenderer::ToScreen(Vec2 boardPoint) const
{
    return m_viewport.ToScreen(boardPoint);
}

float BoardRenderer::ToPixels(float boardLength) const
{
    return m_viewport.ToPixels(boardLength);
}

void BoardRenderer::FillHexagon(Vec2 center, float radius, Color color)
{
    FillShape(center, radius, kUnitHexagon, color);
}

void BoardRenderer::OutlineHexagon(Vec2 center, float radius, float thickness, Color color)
{
    OutlineShape(center, radius, kUnitHexagon, thickness, color);
}

void BoardRenderer::FillShape(Vec2 origin, float scale, std::span<const Vec2> shape, Color color)
{
    m_shapes.FillConvexPolygon(ToScreenPolygon(origin, scale, shape), color);
}

void BoardRenderer::OutlineShape(Vec2 origin, float scale, std::span<const Vec2> shape, float thickness, Color color)
{
    m_shapes.StrokeClosedPolygon(ToScreenPolygon(origin, scale, shape), ToPixels(thickness), color);
}

std::vector<Vec2> BoardRenderer::ToScreenPolygon(Vec2 origin, float scale, std::span<const Vec2> shape) const
{
    std::vector<Vec2> points;
    points.reserve(shape.size());
    for (const Vec2 point : shape)
    {
        points.push_back(ToScreen(origin + point * scale));
    }
    return points;
}

void BoardRenderer::DrawLabel(Vec2 center, float size, Color color, const char* text)
{
    DrawCenteredText(m_labels, m_labelFont, ToPixels(size), ToScreen(center), color, text);
}

Color BoardRenderer::GetOwnerColor(int ownerIndex) const
{
    return palette::ForPlayer(m_snapshot.players.at(static_cast<std::size_t>(ownerIndex)).color);
}

} // namespace catan::ui
