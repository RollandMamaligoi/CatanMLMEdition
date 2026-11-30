#pragma once
#include <string_view>

namespace CatanGame {
    enum class DevCardType {
        KNIGHT,
        VICTORY_POINT,
        ROAD_BUILDING,
        YEAR_OF_PLENTY,
        MONOPOLY
    };

    constexpr std::string_view ToString(DevCardType devCardType) {
        switch (devCardType) {
            case DevCardType::KNIGHT: return "KNIGHT";
            case DevCardType::VICTORY_POINT: return "VICTORY_POINT";
            case DevCardType::ROAD_BUILDING: return "ROAD_BUILDING";
            case DevCardType::YEAR_OF_PLENTY: return "YEAR_OF_PLENTY";
            case DevCardType::MONOPOLY: return "MONOPOLY";
        }
        return "UNKNOWN";
    }
}
