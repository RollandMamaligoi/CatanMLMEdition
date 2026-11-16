# CatanUI

Hot-seat client: one executable, all players share one computer. SDL3 draws the board, Dear ImGui draws the panels. Both are downloaded on the first CMake configure (SDL3 3.4.18, Dear ImGui 1.92.9b).

## Current state: shell

The game logic is still being written in `CatanLogic`, so the client is a shell:

- the window, the layout, the default board and every panel are in place;
- the only data source is `OfflineGameConnection`: a fixed default board plus the players typed in the "New game" dialog;
- every action is sent as an intent and answered with "game logic is not connected yet";
- the client contains no game rules and does not modify `CatanLogic` or `CatanTests`.

## The seam: `src/game`

Everything the UI knows about the game goes through two interfaces:

- `IGameConnection`: the state to draw (`GameSnapshot`), whether an action is available, the valid targets of an action, and `SendIntent(intent, targetId)`;
- `IGameListener`: Observer notifications (`OnGameStarted`, `OnGameChanged`, `OnTurnChanged`, `OnIntentRejected`).

When the Logic API exists, one new class replaces `OfflineGameConnection`:

```
LogicGameConnection : IGameConnection, catan::IGameObserver
    StartGame          -> GameFactory::CreateGame(...)
    SendIntent         -> IGame::BuildRoad / BuildSettlement / MoveRobber / ...
    IsIntentAvailable  -> IGame (who may do what)
    GetValidTargets    -> IGame (valid spots, highlighted on the board)
    IGameObserver::On* -> refresh the snapshot, notify IGameListener
```

Only `Application` changes (which connection it creates). Panels, board and interaction stay the same.

## Board ids

Tiles keep the order of `GameSnapshot::tiles`. Vertex and edge ids are produced by `BoardGeometry` with a fixed procedure, so the Logic can use the same one (or the connection can map ids):

- hexagons are pointy-top, axial coordinates `(q, r)`;
- corners of a tile: 0 = top, then clockwise; side `i` joins corners `i` and `i + 1`;
- walking the tiles in order and their corners 0..5, a corner seen for the first time gets the next vertex id;
- the same for sides 0..5 and edge ids.

## Guard rails

- a button is enabled only if `IGameConnection::IsIntentAvailable` allows it;
- in placement mode only elements of the right kind can be hovered and clicked, and only the valid targets once the logic provides them;
- clicks outside the board are ignored, Esc or right click cancels the mode;
- at the start of a turn the cards stay hidden until the player at the computer confirms.

## Layout

```
+------------------------------------------------------------------+
| [New game]  # Ana's turn - Phase: ...                  [3][4] = 7 |
+-----------+-----------------------------------+------------------+
| Players   |                                   | Actions          |
|           |              Board                |  Turn / Build /  |
|           |                                   |  Trade and robber|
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
src/game          the seam to the game logic + the offline shell connection and default board
src/board         geometry, viewport, hit testing and rendering of the board
src/ui            screen composition, interaction modes, event log, colors, texts
src/ui/panels     top bar, players, hand, actions, log and chat, dialogs
```
