#include "api/GameFactory.h"

#include "Dice.h"
#include "game/Game.h"

#include <utility>

namespace CatanGame {
    std::unique_ptr<IGame> GameFactory::CreateGame(std::vector<std::string> playerNames, std::uint32_t seed,
                                                   std::unique_ptr<IDice> dice,
                                                   std::vector<DevCardType> devCardsInDrawOrder) {
        if (!dice)
            dice = std::make_unique<Dice>(seed + 2);
        return std::make_unique<Game>(std::move(playerNames), std::move(dice), seed, std::move(devCardsInDrawOrder));
    }
}
