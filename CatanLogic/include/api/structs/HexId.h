#pragma once
#include <compare>

namespace CatanGame
{
// Opaque handle for one hex of the board (valid values: 0..18). Only Board gives them meaning.
struct HexId
{
    int id = 0;
    auto operator<=>(const HexId&) const = default;
};
} // namespace CatanGame
