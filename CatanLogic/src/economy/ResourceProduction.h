#pragma once
#include "api/IBoard.h"
#include "api/enums/ResourceType.h"
#include "api/enums/TerrainType.h"
#include "economy/ResourceDistribution.h"

#include <optional>
#include <vector>

namespace CatanGame
{
// Turns "the dice showed N" into the list of cards owed to the players, by reading the board.
// Paying them is ResourceDistribution's job: Game calls ClaimsForRoll, then ResourceDistribution::Distribute.
namespace ResourceProduction
{
inline constexpr int SETTLEMENT_YIELD = 1;
inline constexpr int CITY_YIELD = 2;

// The resource a terrain produces, or nothing for the desert.
std::optional<ResourceType> ResourceOf(TerrainType terrain);

// One claim per building next to a hex that carries the rolled number: a settlement is owed 1 card, a city 2.
// The hex under the robber produces nothing. A roll of 7 (or any number without a token) gives no claims.
std::vector<ResourceClaim> ClaimsForRoll(const IBoard& board, int roll);
} // namespace ResourceProduction
} // namespace CatanGame
