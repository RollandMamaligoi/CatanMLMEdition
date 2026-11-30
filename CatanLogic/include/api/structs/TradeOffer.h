#pragma once
#include "api/structs/PlayerId.h"
#include "api/structs/ResourceBundle.h"

namespace CatanGame {
    struct TradeOffer {
        PlayerId proposer;
        ResourceBundle fromProposer;
        ResourceBundle fromTarget;
    };
}
