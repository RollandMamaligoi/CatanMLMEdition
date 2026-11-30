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
constexpr const char* kDialogId = "##GameDialog";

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
}

GameScreen::~GameScreen()
{
    m_connection->RemoveListener(&m_eventLog);
    m_connection->RemoveListener(this);
}

void GameScreen::BuildFrame(const ScreenLayout& layout, SdlPainter& boardPainter)
{
    if (m_areValidTargetsStale)
    {
        m_boardInteraction.RefreshValidTargets(*m_connection);
        m_areValidTargetsStale = false;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape))
    {
        m_boardInteraction.CancelPlacement();
    }
    if (ChooseDialog() == ActiveDialog::None)
    {
        BeginRequiredPlacement();
    }

    if (m_topBar.Draw(layout.topBar, m_connection->GetSnapshot(), m_fonts))
    {
        m_isNewGameRequested = true;
    }
    DrawPanels(layout);
    DrawBoard(layout.board, boardPainter);
    DrawDialogs();
}

void GameScreen::DrawPanels(const ScreenLayout& layout)
{
    const GameSnapshot& snapshot = m_connection->GetSnapshot();
    m_playersPanel.Draw(layout.playersPanel, snapshot, m_fonts);
    m_handPanel.Draw(layout.handPanel, snapshot, m_isHandoffPending, m_fonts);
    m_eventLogPanel.Draw(layout.eventLogPanel, m_eventLog, snapshot, m_fonts);

    const bool canUseOneRoad = m_boardInteraction.GetFirstRoadBuildingEdge().has_value();
    const ActionsPanelResult actions = m_actionsPanel.Draw(
        layout.actionsPanel, *m_connection, m_boardInteraction.GetPendingPlacement(), canUseOneRoad, m_fonts);
    if (actions.useOneRoad)
    {
        m_boardInteraction.FinishRoadBuildingWithOneRoad(*m_connection);
    }
    else if (actions.clickedIntent)
    {
        HandleIntentRequest(*actions.clickedIntent);
    }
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
        return;
    }
    switch (intent)
    {
    case PlayerIntent::PlayYearOfPlenty:
    case PlayerIntent::PlayMonopoly:
        m_cardChoiceDialog.Reset(intent);
        m_isCardChoiceOpen = true;
        break;
    case PlayerIntent::Trade:
        m_tradeDialog.Reset();
        m_isTradeDialogOpen = true;
        break;
    default:
        m_boardInteraction.CancelPlacement();
        m_connection->SendIntent(intent, std::nullopt);
        break;
    }
}

void GameScreen::BeginRequiredPlacement()
{
    const GameSnapshot& snapshot = m_connection->GetSnapshot();
    if (m_boardInteraction.GetPendingPlacement() || !snapshot.turnStep)
    {
        return;
    }
    if (*snapshot.turnStep == TurnStep::Setup)
    {
        for (const PlayerIntent intent : {PlayerIntent::BuildSettlement, PlayerIntent::BuildRoad})
        {
            if (m_connection->IsIntentAvailable(intent))
            {
                m_boardInteraction.BeginPlacement(intent, *m_connection);
                return;
            }
        }
    }
    if (*snapshot.turnStep == TurnStep::MoveRobber && m_connection->IsIntentAvailable(PlayerIntent::MoveRobber))
    {
        m_boardInteraction.BeginPlacement(PlayerIntent::MoveRobber, *m_connection);
    }
}

void GameScreen::BeginTurnHandoff()
{
    m_boardInteraction.CancelPlacement();
    m_isTradeDialogOpen = false;
    m_isCardChoiceOpen = false;
    m_isHandoffPending = true;
}

Color GameScreen::GetCurrentPlayerColor() const
{
    const GameSnapshot& snapshot = m_connection->GetSnapshot();
    return snapshot.HasStarted() ? palette::ForPlayer(snapshot.GetCurrentPlayer().color) : kNeutralPlayerColor;
}

GameScreen::ActiveDialog GameScreen::ChooseDialog() const
{
    const GameSnapshot& snapshot = m_connection->GetSnapshot();
    if (m_isNewGameRequested || !snapshot.HasStarted())
    {
        return ActiveDialog::NewGame;
    }
    if (snapshot.winnerIndex)
    {
        return ActiveDialog::Winner;
    }
    if (m_isHandoffPending)
    {
        return ActiveDialog::TurnHandoff;
    }
    if (!snapshot.discardRequests.empty())
    {
        return ActiveDialog::Discard;
    }
    if (snapshot.turnStep == TurnStep::Steal && !snapshot.stealCandidates.empty())
    {
        return ActiveDialog::Steal;
    }
    if (snapshot.pendingTrade && !snapshot.pendingTrade->answeringPlayers.empty())
    {
        return ActiveDialog::TradeAnswer;
    }
    if (m_isCardChoiceOpen)
    {
        return ActiveDialog::CardChoice;
    }
    if (m_isTradeDialogOpen)
    {
        return ActiveDialog::Trade;
    }
    return ActiveDialog::None;
}

void GameScreen::DrawDialogs()
{
    const ActiveDialog dialog = ChooseDialog();
    const bool isOpen = ImGui::IsPopupOpen(kDialogId);
    if (dialog == ActiveDialog::None && !isOpen)
    {
        return;
    }
    if (dialog != ActiveDialog::None && !isOpen)
    {
        ImGui::OpenPopup(kDialogId);
    }

    PrepareCenteredModal();
    constexpr ImGuiWindowFlags kFlags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar;
    if (!ImGui::BeginPopupModal(kDialogId, nullptr, kFlags))
    {
        return;
    }
    if (dialog == ActiveDialog::None)
    {
        ImGui::CloseCurrentPopup();
    }
    else
    {
        ImGui::PushID(static_cast<int>(dialog));
        DrawDialogContent(dialog);
        ImGui::PopID();
    }
    ImGui::EndPopup();
}

void GameScreen::DrawDialogContent(ActiveDialog dialog)
{
    const GameSnapshot& snapshot = m_connection->GetSnapshot();
    switch (dialog)
    {
    case ActiveDialog::NewGame:
    {
        const DialogAnswer answer = m_newGameDialog.Draw(m_fonts, snapshot.HasStarted());
        if (answer != DialogAnswer::None)
        {
            m_isNewGameRequested = false;
        }
        if (answer == DialogAnswer::Confirmed)
        {
            m_connection->StartGame(m_newGameDialog.GetPlayerNames());
        }
        break;
    }
    case ActiveDialog::Winner:
        if (m_winnerDialog.Draw(snapshot.players.at(static_cast<std::size_t>(*snapshot.winnerIndex)), m_fonts))
        {
            m_isNewGameRequested = true;
        }
        break;
    case ActiveDialog::TurnHandoff:
        if (m_turnHandoffDialog.Draw(snapshot.GetCurrentPlayer(), m_fonts))
        {
            m_isHandoffPending = false;
        }
        break;
    case ActiveDialog::Discard:
    {
        const DiscardRequest request = snapshot.discardRequests.front();
        const PlayerSnapshot& player = snapshot.players.at(static_cast<std::size_t>(request.playerIndex));
        if (m_discardDialog.Draw(request, player, m_fonts) == DialogAnswer::Confirmed)
        {
            const ResourceCounts selection = m_discardDialog.GetSelection();
            m_connection->DiscardCards(request.playerIndex, selection);
        }
        break;
    }
    case ActiveDialog::Steal:
        if (const auto victim = m_stealDialog.Draw(snapshot, m_fonts))
        {
            m_connection->StealFrom(*victim);
        }
        break;
    case ActiveDialog::TradeAnswer:
    {
        const TradeSnapshot trade = *snapshot.pendingTrade;
        const int answeringPlayer = trade.answeringPlayers.front();
        if (const auto accepts = m_tradeAnswerDialog.Draw(trade, answeringPlayer, snapshot, m_fonts))
        {
            m_connection->AnswerTrade(answeringPlayer, *accepts);
        }
        break;
    }
    case ActiveDialog::CardChoice:
    {
        const DialogAnswer answer = m_cardChoiceDialog.Draw(m_fonts);
        if (answer != DialogAnswer::None)
        {
            m_isCardChoiceOpen = false;
        }
        if (answer == DialogAnswer::Confirmed && m_cardChoiceDialog.GetCard() == PlayerIntent::PlayYearOfPlenty)
        {
            m_connection->PlayYearOfPlenty(m_cardChoiceDialog.GetFirstResource(),
                                           m_cardChoiceDialog.GetSecondResource());
        }
        else if (answer == DialogAnswer::Confirmed)
        {
            m_connection->PlayMonopoly(m_cardChoiceDialog.GetFirstResource());
        }
        break;
    }
    case ActiveDialog::Trade:
    {
        const DialogAnswer answer = m_tradeDialog.Draw(snapshot.GetCurrentPlayer(), m_fonts);
        const TradeRequest request = m_tradeDialog.GetRequest();
        if (answer == DialogAnswer::Cancelled || (answer == DialogAnswer::Confirmed && !request.isWithBank))
        {
            m_isTradeDialogOpen = false;
        }
        if (answer == DialogAnswer::Confirmed && request.isWithBank)
        {
            m_connection->TradeWithBank(request.bankGive, request.bankReceive);
        }
        else if (answer == DialogAnswer::Confirmed)
        {
            m_connection->ProposeTrade(request.given, request.asked);
        }
        break;
    }
    case ActiveDialog::None:
        break;
    }
}

void GameScreen::OnGameStarted()
{
    m_boardGeometry = BoardGeometry(m_connection->GetSnapshot().tiles);
    m_isNewGameRequested = false;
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

void GameScreen::OnGameEvent(std::optional<int>, const std::string&)
{
}

void GameScreen::OnActionRejected(const std::string&, const std::string&)
{
}

} // namespace catan::ui
