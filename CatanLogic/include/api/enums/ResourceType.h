#pragma once
#include <array>
#include <cstdint>
#include <string_view>

namespace CatanGame
{
enum class ResourceType : std::uint8_t
{
    WOOD,
    BRICK,
    SHEEP,
    WHEAT,
    ORE
};

// Every resource type once, so code can loop over them instead of repeating five lines.
inline constexpr std::array<ResourceType, 5> ALL_RESOURCE_TYPES = {
    ResourceType::WOOD, ResourceType::BRICK, ResourceType::SHEEP, ResourceType::WHEAT, ResourceType::ORE};

constexpr std::string_view ToString(ResourceType type)
{
    switch (type)
    {
    case ResourceType::WOOD:
        return "WOOD";
    case ResourceType::BRICK:
        return "BRICK";
    case ResourceType::SHEEP:
        return "SHEEP";
    case ResourceType::WHEAT:
        return "WHEAT";
    case ResourceType::ORE:
        return "ORE";
    }
    return "UNKNOWN";
}
} // namespace CatanGame
