#pragma once
#include "api/IDice.h"
#include "api/IGame.h"
#include "api/enums/DevCardType.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace CatanGame {
    class GameFactory {
    public:
        // Throws std::invalid_argument unless there are 3 or 4 names. Without `dice`, real dice seeded from `seed`.
        // Without `devCardsInDrawOrder`, the development cards are shuffled from `seed`.
        static std::unique_ptr<IGame> CreateGame(std::vector<std::string> playerNames, std::uint32_t seed,
                                                 std::unique_ptr<IDice> dice = nullptr,
                                                 std::vector<DevCardType> devCardsInDrawOrder = {});
    };
}
