#pragma once

namespace CatanGame
{
// An amount of each resource. Kept elementary on purpose, because it is part of the API.
// Arithmetic and comparisons on bundles live in ResourceOps (CatanLogic/src/economy).
struct ResourceBundle
{
    int wood = 0;
    int brick = 0;
    int sheep = 0;
    int wheat = 0;
    int ore = 0;

    bool operator==(const ResourceBundle&) const = default;
};
} // namespace CatanGame
