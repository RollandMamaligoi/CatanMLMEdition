#pragma once
#include "api/enums/BuildingType.h"
#include "api/structs/ResourceBundle.h"

// What things cost in the base game. One place, so Player, Game and the tests never repeat these numbers.
namespace CatanGame::Costs
{
inline constexpr ResourceBundle ROAD{.wood = 1, .brick = 1};
inline constexpr ResourceBundle SETTLEMENT{.wood = 1, .brick = 1, .sheep = 1, .wheat = 1};
inline constexpr ResourceBundle CITY{.wheat = 2, .ore = 3};
inline constexpr ResourceBundle DEVELOPMENT_CARD{.sheep = 1, .wheat = 1, .ore = 1};

// Roads are not a BuildingType, so they are only available as Costs::ROAD.
constexpr ResourceBundle Of(BuildingType type)
{
    switch (type)
    {
    case BuildingType::SETTLEMENT:
        return SETTLEMENT;
    case BuildingType::CITY:
        return CITY;
    }
    return ResourceBundle{};
}
} // namespace CatanGame::Costs
