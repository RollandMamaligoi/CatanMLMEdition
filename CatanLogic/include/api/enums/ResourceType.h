#pragma once
#include <cstdint>
#include <string_view>

namespace CatanGame {
    enum class ResourceType {
        STONE,
        WHEAT,
        SHEEP,
        HAY
    };

    constexpr std::string_view ToString(ResourceType type) {
        switch (type) {
            case ResourceType::STONE:  return "STONE";
            case ResourceType::WHEAT:  return "WHEAT";
            case ResourceType::SHEEP:  return "SHEEP";
            case ResourceType::HAY:    return "HAY";
        }
        return "UNKNOWN";
    }
}
