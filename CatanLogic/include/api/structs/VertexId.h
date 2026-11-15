#pragma once
#include <compare>

namespace CatanGame
{
// Opaque handle for one vertex of the board (valid values: 0..53). Only Board gives them meaning.
struct VertexId
{
    int id = 0;
    auto operator<=>(const VertexId&) const = default;
};
} // namespace CatanGame
