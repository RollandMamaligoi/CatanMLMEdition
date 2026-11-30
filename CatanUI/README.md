# CatanUI

Hot-seat client: one executable, all players share one computer. SDL3 draws the board, Dear ImGui draws the panels. Both are downloaded on the first CMake configure (SDL3 3.4.18, Dear ImGui 1.92.9b). The game itself is `CatanLogic`, used as a library through `CatanLogic/include/api` only.

## Logic and UI

The logic decides everything: game flow, who may do what and where, resources, points, the winner. The client only displays the state and puts up guard rails:

- a button is enabled only if `IGame::IsActionAvailable` allows the action;
- in placement mode only the targets from `IGame::GetValid...()` are highlighted and clickable;
- clicks outside the board are ignored, Esc or right click cancels the mode;
- at the start of a turn the cards stay hidden until the player at the computer confirms;
- every rejected action shows the `ActionResult` reason in the log.

## The seam: `src/game`

Everything the UI knows about the game goes through two interfaces:

- `IGameConnection`: the state to draw (`GameSnapshot`), whether an action is available, the valid targets of an action, and the intents (`SendIntent`, `DiscardCards`, `StealFrom`, `TradeWithBank`, `ProposeTrade`, `AnswerTrade`, the development cards);
- `IGameListener`: Observer notifications to the UI (`OnGameStarted`, `OnGameChanged`, `OnTurnChanged`, `OnGameEvent`, `OnActionRejected`).

`LogicGameConnection` implements `IGameConnection` on top of `CatanGame::IGame` and is a `CatanGame::IGameObserver` of the game:

```
StartGame              -> GameFactory::CreateGame(names, random seed)
SendIntent / dialogs   -> IGame::RollDice, BuildRoad, MoveRobber, StealFrom, DiscardCards, PlayKnight, ...
IsIntentAvailable      -> IGame::IsActionAvailable
GetValidTargets        -> IGame::GetValidRoadEdges / GetValidSettlementVertices / GetValidCityVertices / GetValidRobberHexes
IGameObserver::On*     -> rebuild GameSnapshot, log line, notify IGameListener
```

The logic numbers players from 1; the UI uses their position (0..n-1) and the connection translates.

## Board ids

The board is the logic's. Hexes are numbered row by row (3-4-5-4-3), so the connection turns a hex id into axial coordinates `(q, r)` for drawing. Vertex and edge ids come from `IBoard::GetVerticesOfHex` / `GetEdgesOfHex` (corner 0 at the top, clockwise; side `i` joins corners `i` and `i + 1`), and `BoardGeometry` places each id at the matching corner or side.

## Game flow in the UI

- **Setup**: the settlement and road placement modes start by themselves, with the valid spots highlighted.
- **Roll a 7**: a discard dialog for every player who must discard, then the robber mode starts by itself, then a dialog to pick whom to steal from.
- **Development cards**: Knight starts the robber mode; Road building asks for two edges ("Use one road" for one); Year of plenty and Monopoly open a resource picker.
- **Trade**: with the bank (the logic applies 4:1, 3:1 or 2:1) or an offer to the other players, who accept or reject in turn.
- **Winner**: a dialog with the winner and a "New game" button.

Dialogs share one modal window; `GameScreen` picks which one to show, by priority.

## Layout

```
+------------------------------------------------------------------+
| [New game]  # Ana's turn - Phase: ...                  [3][4] = 7 |
+-----------+-----------------------------------+------------------+
| Players   |                                   | Actions          |
|           |              Board                |  Turn / Build /  |
|           |                                   |  Cards / Trade   |
|           |                                   +------------------+
|           +-----------------------------------+ Log and chat     |
|           | Current player's cards            |                  |
+-----------+-----------------------------------+------------------+
```

The window is resizable (minimum 1100x700); regions, board and text scale with the window size and the monitor DPI.

## Folders

```
src/main.cpp      entry point
src/app           SDL window, ImGui context, main loop, theme and fonts
src/core          Vec2, Rect, Color
src/render        SdlPainter: batched SDL_RenderGeometry shapes
src/game          the seam to the game logic and LogicGameConnection
src/board         geometry, viewport, hit testing and rendering of the board
src/ui            screen composition, interaction modes, event log, colors, texts
src/ui/panels     top bar, players, hand, actions, log and chat, dialogs
```
