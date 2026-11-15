#pragma once
#include "api/IBoard.h"
#include "api/enums/PortType.h"
#include "api/enums/TerrainType.h"
#include "api/structs/EdgeId.h"
#include "api/structs/HexId.h"
#include "board/BoardTopology.h"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace CatanGame
{
// What a freshly generated board looks like, before anyone builds on it.
struct BoardLayout
{
    std::array<TerrainType, IBoard::HEX_COUNT> terrains{};

    // Nothing on the desert.
    std::array<std::optional<int>, IBoard::HEX_COUNT> numberTokens{};
    HexId desertHex;

    // Both ends of a harbor edge hold the harbor's type.
    std::array<std::optional<PortType>, IBoard::VERTEX_COUNT> portAtVertex{};

    bool operator==(const BoardLayout&) const = default;
};

namespace BoardGenerator
{
// The same seed always gives the same layout, on every platform: the shuffles use only the engine's raw output,
// because the standard library's own shuffle and distributions are not specified.
//   - terrains: 4 forest, 4 pasture, 4 fields, 3 hills, 3 mountains, 1 desert, shuffled;
//   - number tokens: the 18 standard ones on the non-desert hexes, never a 6 or an 8 next to another 6 or 8;
//   - ports: 9 harbors (4 generic, one per resource) on a fixed pattern of coast edges, types shuffled.
BoardLayout Generate(std::uint32_t seed, const BoardTopology& topology);

// The 30 edges along the coast, going clockwise from the top corner of hex 0.
std::vector<EdgeId> CoastEdgesClockwise(const BoardTopology& topology);
} // namespace BoardGenerator
} // namespace CatanGame
