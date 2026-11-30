#pragma once
#include "api/enums/PortType.h"
#include "api/structs/HexId.h"

namespace CatanGame {
    // A harbor on side `side` (0..5, as in IBoard::GetEdgesOfHex) of a coastal hex.
    struct Harbor {
        HexId hex;
        int side;
        PortType type;
    };
}
