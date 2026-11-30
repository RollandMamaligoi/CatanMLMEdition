#pragma once

#include "board/BoardGeometry.h"
#include "board/BoardViewport.h"
#include "game/IGameConnection.h"
#include "game/IGameListener.h"
#include "render/SdlPainter.h"
#include "ui/BoardInteraction.h"
#include "ui/GameEventLog.h"
#include "ui/ScreenLayout.h"
#include "ui/UiFonts.h"
#include "ui/panels/ActionsPanel.h"
#include "ui/panels/CardChoiceDialog.h"
#include "ui/panels/EventLogPanel.h"
#include "ui/panels/HandPanel.h"
#include "ui/panels/NewGameDialog.h"
#include "ui/panels/PlayerMessageDialogs.h"
#include "ui/panels/PlayersPanel.h"
#include "ui/panels/RobberDialogs.h"
#include "ui/panels/TopBarPanel.h"
#include "ui/panels/TradeDialogs.h"

#include <memory>

namespace catan::ui
{

class GameScreen final : public IGameListener
{
  public:
    GameScreen(std::unique_ptr<IGameConnection> connection, const UiFonts& fonts);
    ~GameScreen() override;

    GameScreen(const GameScreen&) = delete;
    GameScreen& operator=(const GameScreen&) = delete;

    void BuildFrame(const ScreenLayout& layout, SdlPainter& boardPainter);

    void OnGameStarted() override;
    void OnGameChanged() override;
    void OnTurnChanged(int currentPlayerIndex) override;
    void OnGameEvent(std::optional<int> playerIndex, const std::string& text) override;
    void OnActionRejected(const std::string& action, const std::string& reason) override;

  private:
    enum class ActiveDialog
    {
        None,
        NewGame,
        Winner,
        TurnHandoff,
        Discard,
        Steal,
        TradeAnswer,
        CardChoice,
        Trade
    };

    void DrawPanels(const ScreenLayout& layout);
    void DrawBoard(const Rect& area, SdlPainter& boardPainter);
    void ShowHoveredElementTooltip() const;
    void HandleIntentRequest(PlayerIntent intent);
    void BeginRequiredPlacement();
    void BeginTurnHandoff();
    Color GetCurrentPlayerColor() const;

    ActiveDialog ChooseDialog() const;
    void DrawDialogs();
    void DrawDialogContent(ActiveDialog dialog);

    UiFonts m_fonts;
    std::unique_ptr<IGameConnection> m_connection;
    GameEventLog m_eventLog;
    BoardGeometry m_boardGeometry;
    BoardViewport m_boardViewport;
    BoardInteraction m_boardInteraction;
    bool m_areValidTargetsStale = false;
    bool m_isHandoffPending = false;
    bool m_isNewGameRequested = false;
    bool m_isTradeDialogOpen = false;
    bool m_isCardChoiceOpen = false;

    TopBarPanel m_topBar;
    PlayersPanel m_playersPanel;
    HandPanel m_handPanel;
    ActionsPanel m_actionsPanel;
    EventLogPanel m_eventLogPanel;
    NewGameDialog m_newGameDialog;
    TurnHandoffDialog m_turnHandoffDialog;
    WinnerDialog m_winnerDialog;
    DiscardDialog m_discardDialog;
    StealDialog m_stealDialog;
    TradeDialog m_tradeDialog;
    TradeAnswerDialog m_tradeAnswerDialog;
    CardChoiceDialog m_cardChoiceDialog;
};

} // namespace catan::ui
