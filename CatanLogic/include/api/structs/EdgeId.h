#pragma once
#include <compare>

namespace CatanGame
{
// Opaque handle for one edge of the board (valid values: 0..71). Only Board gives them meaning.
struct EdgeId
{
    int id = 0;
    auto operator<=>(const EdgeId&) const = default;
};
} // namespace CatanGame
