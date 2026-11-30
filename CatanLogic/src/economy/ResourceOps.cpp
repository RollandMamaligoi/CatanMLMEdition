#include "ResourceOps.h"

namespace CatanGame::ResourceOps
{
int Get(const ResourceBundle& bundle, ResourceType type)
{
    switch (type)
    {
    case ResourceType::WOOD:
        return bundle.wood;
    case ResourceType::BRICK:
        return bundle.brick;
    case ResourceType::SHEEP:
        return bundle.sheep;
    case ResourceType::WHEAT:
        return bundle.wheat;
    case ResourceType::ORE:
        return bundle.ore;
    }
    return 0;
}

ResourceBundle Single(ResourceType type, int amount)
{
    ResourceBundle bundle;
    switch (type)
    {
    case ResourceType::WOOD:
        bundle.wood = amount;
        break;
    case ResourceType::BRICK:
        bundle.brick = amount;
        break;
    case ResourceType::SHEEP:
        bundle.sheep = amount;
        break;
    case ResourceType::WHEAT:
        bundle.wheat = amount;
        break;
    case ResourceType::ORE:
        bundle.ore = amount;
        break;
    }
    return bundle;
}

ResourceBundle Add(const ResourceBundle& first, const ResourceBundle& second)
{
    return ResourceBundle{first.wood + second.wood, first.brick + second.brick, first.sheep + second.sheep,
                          first.wheat + second.wheat, first.ore + second.ore};
}

ResourceBundle Subtract(const ResourceBundle& first, const ResourceBundle& second)
{
    return ResourceBundle{first.wood - second.wood, first.brick - second.brick, first.sheep - second.sheep,
                          first.wheat - second.wheat, first.ore - second.ore};
}

bool Contains(const ResourceBundle& have, const ResourceBundle& need)
{
    return !HasNegative(Subtract(have, need));
}

int Total(const ResourceBundle& bundle)
{
    return bundle.wood + bundle.brick + bundle.sheep + bundle.wheat + bundle.ore;
}

bool IsEmpty(const ResourceBundle& bundle)
{
    return bundle == ResourceBundle{};
}

bool HasNegative(const ResourceBundle& bundle)
{
    return bundle.wood < 0 || bundle.brick < 0 || bundle.sheep < 0 || bundle.wheat < 0 || bundle.ore < 0;
}
} // namespace CatanGame::ResourceOps
