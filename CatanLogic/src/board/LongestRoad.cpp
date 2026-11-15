#include "board/LongestRoad.h"

#include <algorithm>
#include <bitset>

namespace CatanGame::LongestRoad
{
namespace
{
using UsedEdges = std::bitset<IBoard::EDGE_COUNT>;

// Depth-first search over the player's roads. The count of roads is small (15 per player), so trying every
// trail is cheap.
class RoadSearch
{
  public:
    RoadSearch(const IBoard& board, PlayerId player) : m_board(board), m_player(player)
    {
    }

    int Longest() const
    {
        int longest = 0;
        for (int edge = 0; edge < IBoard::EDGE_COUNT; ++edge)
            longest = std::max(longest, LongestStartingWith(EdgeId{edge}));
        return longest;
    }

  private:
    const IBoard& m_board;
    PlayerId m_player;

    bool IsOwnRoad(EdgeId edge) const
    {
        return m_board.GetRoadOwner(edge) == m_player;
    }

    // An opponent's building stops the road from going on, though the road may end there.
    bool IsCutAt(VertexId vertex) const
    {
        const std::optional<PlayerId> owner = m_board.GetBuildingOwner(vertex);
        return owner && *owner != m_player;
    }

    // The longest trail that begins with this road, whichever way it is walked first.
    int LongestStartingWith(EdgeId first) const
    {
        if (!IsOwnRoad(first))
            return 0;
        const std::array<VertexId, 2> ends = m_board.GetEndpoints(first);
        UsedEdges used;
        used.set(static_cast<std::size_t>(first.id));
        return std::max(Extend(ends[0], used, 1), Extend(ends[1], used, 1));
    }

    // The length of the longest trail that has reached `vertex` after `length` roads.
    int Extend(VertexId vertex, UsedEdges& used, int length) const
    {
        int longest = length;
        if (IsCutAt(vertex))
            return longest;

        for (const EdgeId edge : m_board.GetEdgesOfVertex(vertex))
        {
            const std::size_t index = static_cast<std::size_t>(edge.id);
            if (used.test(index) || !IsOwnRoad(edge))
                continue;
            const std::array<VertexId, 2> ends = m_board.GetEndpoints(edge);
            const VertexId farEnd = ends[0] == vertex ? ends[1] : ends[0];

            used.set(index);
            longest = std::max(longest, Extend(farEnd, used, length + 1));
            used.reset(index);
        }
        return longest;
    }
};
} // namespace

int LengthOf(const IBoard& board, PlayerId player)
{
    return RoadSearch(board, player).Longest();
}
} // namespace CatanGame::LongestRoad
