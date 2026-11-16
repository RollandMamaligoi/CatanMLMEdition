#include "economy/ResourceProduction.h"

namespace CatanGame::ResourceProduction
{
std::optional<ResourceType> ResourceOf(TerrainType terrain)
{
    switch (terrain)
    {
    case TerrainType::FOREST:
        return ResourceType::WOOD;
    case TerrainType::HILLS:
        return ResourceType::BRICK;
    case TerrainType::PASTURE:
        return ResourceType::SHEEP;
    case TerrainType::FIELDS:
        return ResourceType::WHEAT;
    case TerrainType::MOUNTAINS:
        return ResourceType::ORE;
    case TerrainType::DESERT:
        return std::nullopt;
    }
    return std::nullopt;
}

std::vector<ResourceClaim> ClaimsForRoll(const IBoard& board, int roll)
{
    std::vector<ResourceClaim> claims;
    const HexId robberHex = board.GetRobberHex();

    for (int index = 0; index < IBoard::HEX_COUNT; ++index)
    {
        const HexId hex{index};
        if (hex == robberHex || board.GetNumberToken(hex) != roll)
            continue;
        const std::optional<ResourceType> resource = ResourceOf(board.GetTerrain(hex));
        if (!resource)
            continue;

        for (const VertexId vertex : board.GetVerticesOfHex(hex))
        {
            const std::optional<PlayerId> owner = board.GetBuildingOwner(vertex);
            const std::optional<BuildingType> building = board.GetBuildingType(vertex);
            if (!owner || !building)
                continue;
            const int amount = (*building == BuildingType::CITY) ? CITY_YIELD : SETTLEMENT_YIELD;
            claims.push_back({*owner, *resource, amount});
        }
    }
    return claims;
}
} // namespace CatanGame::ResourceProduction
