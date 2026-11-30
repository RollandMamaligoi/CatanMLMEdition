#pragma once
#include <string_view>

namespace CatanGame {
    enum class BuildingType {
        SETTLEMENT,
        CITY
    };

    constexpr std::string_view ToString(BuildingType buildingType) {
        switch (buildingType) {
            case BuildingType::SETTLEMENT: return "SETTLEMENT";
            case BuildingType::CITY:       return "CITY";
        }
        return "UNKNOWN";
    }
}
