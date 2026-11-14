#pragma once
#include "api/structs/PlayerId.h"

namespace CatanGame {
    struct TradeOffer {
        PlayerId proposer;
        PlayerId target;
        // ResourceBundle fromPlayer1
        // ResourceBundle fromPlayer2
    };
}
