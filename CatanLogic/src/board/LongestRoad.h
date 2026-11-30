#pragma once
#include "api/IBoard.h"
#include "api/structs/PlayerId.h"

namespace CatanGame::LongestRoad
{
// The number of roads in the player's longest continuous road, or 0 if the player has no road.
// A pure function of what the board shows: it changes nothing and keeps no state.
//   - A road may branch and may loop, but it uses each road piece at most once, so a closed loop of six roads
//     counts six, and a Y-shaped network counts the two longest arms plus the stem.
//   - A building of another player on a vertex cuts the road there: the road can end on that vertex but cannot go
//     on through it. The player's own buildings and other players' roads do not cut anything.
//   - Separate networks are not added up: only the longest one counts.
int LengthOf(const IBoard& board, PlayerId player);
} // namespace CatanGame::LongestRoad
