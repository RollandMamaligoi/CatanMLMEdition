#include "api/GameFactory.h"

#include "Dice.h"
#include "game/Game.h"

#include <utility>

namespace CatanGame {
    std::unique_ptr<IGame> GameFactory::Create(std::vector<std::string> playerNames, std::uint32_t seed,
                                               std::unique_ptr<IDice> dice) {
        if (!dice)
            dice = std::make_unique<Dice>(seed + 2);
        return std::make_unique<Game>(std::move(playerNames), std::move(dice), seed);
    }
}
