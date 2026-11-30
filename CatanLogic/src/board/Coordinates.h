#pragma once
#include "api/IBoard.h"

#include <compare>
#include <vector>

// Geometry of the standard board. Used only while BoardTopology builds its tables: after that, nothing works
// with coordinates, only with ids.
namespace CatanGame::Coordinates
{
// The board is a hexagon of hexes with this many rings around the center hex.
inline constexpr int BOARD_RADIUS = 2;

// Axial coordinates of a hex, with the hexes drawn with a corner pointing up: q grows to the right and
// r grows downwards (to the lower right).
struct Axial
{
    int q = 0;
    int r = 0;

    bool operator==(const Axial&) const = default;
    auto operator<=>(const Axial&) const = default;
};

// A point of an integer lattice fine enough that every hex corner lies on it, so two hexes that share a
// corner give exactly the same point. Ordered top to bottom, then left to right.
struct Point
{
    int x = 0;
    int y = 0;

    bool operator==(const Point&) const = default;
    std::strong_ordering operator<=>(const Point& other) const;
};

// Every hex of the board in id order: row by row, left to right, in rows of 3-4-5-4-3.
std::vector<Axial> AllHexes();

// The hex across `side` (0..5, the numbering of IBoard). It may lie outside the board.
Axial Neighbor(Axial hex, int side);

// Corner `corner` (0..5, the numbering of IBoard) of the hex.
Point Corner(Axial hex, int corner);
} // namespace CatanGame::Coordinates
