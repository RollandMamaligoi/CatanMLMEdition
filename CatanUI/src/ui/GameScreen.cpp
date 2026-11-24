#include "ui/GameScreen.h"

#include "board/BoardHitTester.h"
#include "board/BoardRenderer.h"
#include "ui/ImGuiHelpers.h"
#include "ui/Labels.h"
#include "ui/Palette.h"

#include <algorithm>
#include <format>
#include <string>

namespace catan::ui
{

namespace
{

constexpr Color kNeutralPlayerColor{200, 200, 200};

std::string GetOwnerName(const GameSnapshot& snapshot, int ownerIndex)
{
    return snapshot.players.at(static_cast<std::size_t>(ownerIndex)).name;
}

std::string DescribeTile(const GameSnapshot& snapshot, int tileIndex)
{
    const TileSnapshot& tile = snapshot.tiles.at(static_cast<std::size_t>(tileIndex));
    std::string text = labels::ForTerrain(tile.terrain);
    if (tile.numberToken != 0)
    {
        text += std::format(", {}", tile.numberToken);
    }
    if (snapshot.robberTileIndex == tileIndex)
    {
        text += ", robber";
    }
    return text;
}

std::string DescribeVertex(const GameSnapshot& snapshot, int vertexId)
{
    const auto building = std::ranges::find(snapshot.buildings, vertexId, &BuildingSnapshot::vertexId);
    if (building == snapshot.buildings.end())
    {
        return std::format("Intersection {}", vertexId);
    }
    return std::format("{}, {}", labels::ForBuilding(building->kind), GetOwnerName(snapshot, building->ownerIndex));
}

std::string DescribeEdge(const GameSnapshot& snapshot, const BoardGeometry& geometry, int edgeId)
{
    const auto road = std::ranges::find(snapshot.roads, edgeId, &RoadSnapshot::edgeId);
    std::string text = road == snapshot.roads.end() ? std::format("Edge {}", edgeId)
                                                    : std::format("Road, {}", GetOwnerName(snapshot, road->ownerIndex));
    for (const HarborSnapshot& harbor : snapshot.harbors)
    {
        if (geometry.GetTileSide(harbor.tileIndex, harbor.side) == edgeId)
        {
            text += std::format(", {} harbor", labels::ForHarborRatio(harbor.kind));
        }
    }
    return text;
}

std::string DescribeElement(const GameSnapshot& snapshot, const BoardGeometry& geometry,
                            const BoardElementRef& element)
{
    switch (element.kind)
    {
    case BoardElementKind::Tile:
        return DescribeTile(snapshot, element.id);
    case BoardElementKind::Vertex:
        return DescribeVertex(snapshot, element.id);
    case BoardElementKind::Edge:
        return DescribeEdge(snapshot, geometry, element.id);
    }
    return {};
}

} // namespace

GameScreen::GameScreen(std::unique_ptr<IGameConnection> connection, const UiFonts& fonts)
    : m_fonts(fonts), m_connection(std::move(connection)), m_eventLog(*m_connection),
      m_boardGeometry(m_connection->GetSnapshot().tiles)
{
    m_connection->AddListener(this);
    m_connection->AddListener(&m_eventLog);
    if (!m_connection->GetSnapshot().HasStarted())
    {
        m_newGameDialog.Open(false);
    }
}

GameScreen::~GameScreen()
{
    m_connection->RemoveListener(&m_eventLog);
    m_connection->RemoveListener(this);
}

void GameScreen::BuildFrame(const ScreenLayout& layout, SdlPainter& boardPainter)
{
    const GameSnapshot& snapshot = m_connection->GetSnapshot();
    if (m_areValidTargetsStale)
    {
        m_boardInteraction.RefreshValidTargets(*m_connection);
        m_areValidTargetsStale = false;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape))
    {
        m_boardInteraction.CancelPlacement();
    }

    if (m_topBar.Draw(layout.topBar, snapshot, m_fonts))
    {
        m_newGameDialog.Open(snapshot.HasStarted());
    }
    DrawPanels(layout);
    DrawBoard(layout.board, boardPainter);

    if (m_isHandoffPending && snapshot.HasStarted() &&
        m_turnHandoffDialog.Draw(snapshot.GetCurrentPlayer(), m_fonts))
    {
        m_isHandoffPending = false;
    }
    if (const auto playerNames = m_newGameDialog.Draw(m_fonts))
    {
        m_connection->StartGame(*playerNames);
    }
}

void GameScreen::DrawPanels(const ScreenLayout& layout)
{
    const GameSnapshot& snapshot = m_connection->GetSnapshot();
    m_playersPanel.Draw(layout.playersPanel, snapshot, m_fonts);
    m_handPanel.Draw(layout.handPanel, snapshot, m_isHandoffPending, m_fonts);
    if (const auto intent = m_actionsPanel.Draw(layout.actionsPanel, *m_connection,
                                                m_boardInteraction.GetPendingPlacement(), m_fonts))
    {
        HandleIntentRequest(*intent);
    }
    m_eventLogPanel.Draw(layout.eventLogPanel, m_eventLog, snapshot, m_fonts);
}

void GameScreen::DrawBoard(const Rect& area, SdlPainter& boardPainter)
{
    m_boardViewport.FitBoard(m_boardGeometry.GetBounds(), area);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    {
        const ScopedPanel canvas("##BoardCanvas", area,
                                 ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus |
                                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::InvisibleButton("##BoardSurface", ToImVec2(area.Size()),
                               ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
        const bool isHovered = ImGui::IsItemHovered();

        std::optional<Vec2> boardPoint;
        if (isHovered)
        {
            boardPoint = m_boardViewport.ToBoard(ToVec2(ImGui::GetIO().MousePos));
        }
        m_boardInteraction.UpdateHover(BoardHitTester(m_boardGeometry), boardPoint);

        if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
        {
            m_boardInteraction.ConfirmHoveredTarget(*m_connection);
        }
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
        {
            m_boardInteraction.CancelPlacement();
        }
        if (isHovered && !m_boardInteraction.GetPendingPlacement())
        {
            ShowHoveredElementTooltip();
        }
    }
    ImGui::PopStyleVar();

    BoardRenderer renderer(m_connection->GetSnapshot(), m_boardGeometry, m_boardViewport, area, boardPainter,
                           *ImGui::GetBackgroundDrawList(), m_fonts.bold);
    renderer.Draw(m_boardInteraction.CreateHighlight(GetCurrentPlayerColor()));
}

void GameScreen::ShowHoveredElementTooltip() const
{
    if (const auto hovered = m_boardInteraction.GetHoveredElement())
    {
        ImGui::SetTooltip("%s", DescribeElement(m_connection->GetSnapshot(), m_boardGeometry, *hovered).c_str());
    }
}

void GameScreen::HandleIntentRequest(PlayerIntent intent)
{
    if (BoardInteraction::GetTargetKind(intent))
    {
        m_boardInteraction.TogglePlacement(intent, *m_connection);
    }
    else
    {
        m_connection->SendIntent(intent, std::nullopt);
    }
}

void GameScreen::BeginTurnHandoff()
{
    m_boardInteraction.CancelPlacement();
    m_isHandoffPending = true;
    m_turnHandoffDialog.Open();
}

Color GameScreen::GetCurrentPlayerColor() const
{
    const GameSnapshot& snapshot = m_connection->GetSnapshot();
    return snapshot.HasStarted() ? palette::ForPlayer(snapshot.GetCurrentPlayer().color) : kNeutralPlayerColor;
}

void GameScreen::OnGameStarted()
{
    m_boardGeometry = BoardGeometry(m_connection->GetSnapshot().tiles);
    BeginTurnHandoff();
}

void GameScreen::OnGameChanged()
{
    m_areValidTargetsStale = true;
}

void GameScreen::OnTurnChanged(int)
{
    BeginTurnHandoff();
}

void GameScreen::OnIntentRejected(PlayerIntent, RejectionReason)
{
}

} // namespace catan::ui
