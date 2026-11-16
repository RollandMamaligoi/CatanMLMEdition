#pragma once
#include <string_view>

namespace CatanGame {
    enum class PortType {
        GENERIC,  // 3:1, any resource
        WOOD,     // 2:1
        BRICK,
        SHEEP,
        WHEAT,
        ORE
    };

    constexpr std::string_view ToString(PortType portType) {
        switch (portType) {
            case PortType::GENERIC: return "GENERIC";
            case PortType::WOOD:    return "WOOD";
            case PortType::BRICK:   return "BRICK";
            case PortType::SHEEP:   return "SHEEP";
            case PortType::WHEAT:   return "WHEAT";
            case PortType::ORE:     return "ORE";
        }
        return "UNKNOWN";
    }
}
