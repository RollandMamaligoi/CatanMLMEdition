#pragma once
#include "api/structs/PlayerId.h"

namespace CatanGame
{
// One player's number for a title: knights played, or length of their longest continuous road.
// Game builds a list of these and gives it to TitleTracker.
struct Standing
{
    PlayerId player;
    int value;
};
} // namespace CatanGame
