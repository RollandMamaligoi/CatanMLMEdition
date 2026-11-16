#include "board/Coordinates.h"

#include <algorithm>
#include <array>

namespace CatanGame::Coordinates
{
namespace
{
constexpr std::array<Axial, IBoard::SIDES_PER_HEX> SIDE_OFFSETS = {Axial{1, -1}, Axial{1, 0},  Axial{0, 1},
                                                                   Axial{-1, 1}, Axial{-1, 0}, Axial{0, -1}};

// Lattice units: a hex center is at (2q + r, 3r) and the corners are at these offsets from it.
constexpr std::array<Point, IBoard::SIDES_PER_HEX> CORNER_OFFSETS = {Point{0, -2}, Point{1, -1}, Point{1, 1},
                                                                     Point{0, 2},  Point{-1, 1}, Point{-1, -1}};
} // namespace

std::strong_ordering Point::operator<=>(const Point& other) const
{
    if (const auto byRow = y <=> other.y; byRow != 0)
        return byRow;
    return x <=> other.x;
}

std::vector<Axial> AllHexes()
{
    std::vector<Axial> hexes;
    for (int r = -BOARD_RADIUS; r <= BOARD_RADIUS; ++r)
    {
        const int firstQ = std::max(-BOARD_RADIUS, -BOARD_RADIUS - r);
        const int lastQ = std::min(BOARD_RADIUS, BOARD_RADIUS - r);
        for (int q = firstQ; q <= lastQ; ++q)
            hexes.push_back(Axial{q, r});
    }
    return hexes;
}

Axial Neighbor(Axial hex, int side)
{
    const Axial offset = SIDE_OFFSETS.at(static_cast<std::size_t>(side));
    return Axial{hex.q + offset.q, hex.r + offset.r};
}

Point Corner(Axial hex, int corner)
{
    const Point offset = CORNER_OFFSETS.at(static_cast<std::size_t>(corner));
    return Point{2 * hex.q + hex.r + offset.x, 3 * hex.r + offset.y};
}
} // namespace CatanGame::Coordinates
