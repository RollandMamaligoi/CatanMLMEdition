#pragma once

#include "core/Color.h"
#include "game/GameSnapshot.h"

namespace catan::ui::palette
{

inline constexpr Color kWindowBackground{22, 32, 48};
inline constexpr Color kSea{48, 108, 168};
inline constexpr Color kTileOutline{18, 16, 14};
inline constexpr Color kTokenFace{244, 232, 200};
inline constexpr Color kTokenOutline{92, 72, 44};
inline constexpr Color kTokenText{34, 30, 26};
inline constexpr Color kTokenHotText{196, 32, 32};
inline constexpr Color kTreeTrunk{96, 64, 36};
inline constexpr Color kSheepHead{60, 60, 60};
inline constexpr Color kSnow{240, 244, 248};
inline constexpr Color kRobber{44, 44, 50};
inline constexpr Color kPier{120, 86, 52};
inline constexpr Color kPieceOutline{20, 20, 20};
inline constexpr Color kHighlight{255, 255, 255};
inline constexpr Color kCardBack{70, 58, 110};
inline constexpr Color kWarningText{240, 176, 70};
inline constexpr Color kCrownGold{236, 186, 48};
inline constexpr Color kCrownOutline{120, 84, 10};

Color ForTerrain(Terrain terrain);
Color ForTerrainMotif(Terrain terrain);
Color ForResource(Resource resource);
Color ForPlayer(PlayerColor color);
Color ForHarbor(HarborKind harbor);

Color TextOn(Color background);

} // namespace catan::ui::palette
