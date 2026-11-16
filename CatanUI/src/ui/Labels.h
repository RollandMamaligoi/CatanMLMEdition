#pragma once

#include "game/GameSnapshot.h"
#include "game/PlayerIntent.h"

namespace catan::ui::labels
{

const char* ForTerrain(Terrain terrain);
const char* ForResource(Resource resource);
const char* ForPlayerColor(PlayerColor color);
const char* ForTurnStep(TurnStep step);
const char* ForIntent(PlayerIntent intent);
const char* ForHarborRatio(HarborKind harbor);
const char* ForBuilding(BuildingKind building);
const char* ForRejection(RejectionReason reason);
const char* PlacementHint(PlayerIntent intent);

} // namespace catan::ui::labels
