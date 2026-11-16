#pragma once
#include <string_view>
#include "api/enums/ResourceType.h"
#include <optional>

namespace CatanGame {
    // What a hex produces: each terrain gives one resource, the desert gives none.
    enum class TerrainType {
        FOREST,     // wood
        HILLS,      // brick
        PASTURE,    // sheep
        FIELDS,     // wheat
        MOUNTAINS,  // ore
        DESERT
    };

    constexpr std::string_view ToString(TerrainType terrainType) {
        switch (terrainType) {
            case TerrainType::FOREST:    return "FOREST";
            case TerrainType::HILLS:     return "HILLS";
            case TerrainType::PASTURE:   return "PASTURE";
            case TerrainType::FIELDS:    return "FIELDS";
            case TerrainType::MOUNTAINS: return "MOUNTAINS";
            case TerrainType::DESERT:    return "DESERT";
        }
        return "UNKNOWN";
    }

    constexpr std::optional<ResourceType> ProducedResource(TerrainType type) {
        switch (type) {
            case TerrainType::FOREST:       return ResourceType::WOOD;
            case TerrainType::HILLS:        return ResourceType::BRICK;
            case TerrainType::PASTURE:      return ResourceType::SHEEP;
            case TerrainType::FIELDS:       return ResourceType::WHEAT;
            case TerrainType::MOUNTAINS:    return ResourceType::ORE;
            case TerrainType::DESERT:       return std::nullopt;
        }
        return std::nullopt;
    }
}
