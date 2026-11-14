#pragma once

// Types owned by other modules that are not written yet.
// Enough to use them as `const T&` parameters or return types in declarations.
// When the real header exists, include it where needed and delete its line here.

namespace CatanGame {
    // Person 1 (board and geometry)
    struct HexCoord;
    struct VertexCoord;
    struct EdgeCoord;
    class IBoard;

    // Person 3 (players, bank, economy)
    struct ResourceBundle;
}
