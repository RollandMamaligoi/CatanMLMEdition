#pragma once

#include "game/GameSnapshot.h"
#include "game/PlayerIntent.h"

#include <string>

namespace catan::ui::labels
{

const char* ForTerrain(Terrain terrain);
const char* ForResource(Resource resource);
const char* ForPlayerColor(PlayerColor color);
const char* ForTurnStep(TurnStep step);
const char* ForIntent(PlayerIntent intent);
const char* ForHarborRatio(HarborKind harbor);
const char* ForBuilding(BuildingKind building);
const char* ForDevelopmentCard(DevelopmentCard card);
const char* PlacementHint(PlayerIntent intent);
std::string ForResourceCounts(const ResourceCounts& counts);

} // namespace catan::ui::labels
