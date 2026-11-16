#pragma once

#include "api/enums/ActionResult.h"
#include "api/enums/GamePhase.h"
#include "api/enums/ResourceType.h"
#include "api/structs/PlayerId.h"
#include "api/structs/ResourceBundle.h"

#include <ostream>

// GoogleTest finds these by name, so failures print WRONG_PHASE instead of raw bytes.
namespace CatanGame
{
inline void PrintTo(ActionResult value, std::ostream* os) { *os << ToString(value); }
inline void PrintTo(GamePhase value, std::ostream* os) { *os << ToString(value); }
inline void PrintTo(ResourceType value, std::ostream* os) { *os << ToString(value); }
inline void PrintTo(PlayerId value, std::ostream* os) { *os << "Player " << value.id; }
inline void PrintTo(const ResourceBundle& b, std::ostream* os)
{
    *os << "{wood " << b.wood << ", brick " << b.brick << ", sheep " << b.sheep << ", wheat " << b.wheat << ", ore "
        << b.ore << "}";
}
} // namespace CatanGame
