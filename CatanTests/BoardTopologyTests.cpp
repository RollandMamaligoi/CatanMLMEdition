#include "board/BoardTopology.h"

#include <algorithm>
#include <gtest/gtest.h>
#include <set>

using namespace CatanGame;

namespace
{
constexpr int SIDES = IBoard::SIDES_PER_HEX;

std::vector<int> Ids(const std::vector<VertexId>& vertices)
{
    std::vector<int> ids;
    for (const VertexId vertex : vertices)
        ids.push_back(vertex.id);
    return ids;
}

std::vector<int> Ids(const std::array<VertexId, SIDES>& vertices)
{
    return Ids(std::vector<VertexId>(vertices.begin(), vertices.end()));
}

HexId Hex(int id)
{
    return HexId{id};
}
} // namespace

#pragma region Counts

TEST(BoardTopologyTests, HexesTouchExactlyFiftyFourDistinctVertices)
{
    const BoardTopology topology;
    std::set<VertexId> vertices;
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
    {
        const auto& corners = topology.VerticesOfHex(Hex(hex));
        vertices.insert(corners.begin(), corners.end());
    }
    EXPECT_EQ(vertices.size(), 54u);
    EXPECT_EQ(vertices.begin()->id, 0);
    EXPECT_EQ(vertices.rbegin()->id, 53);
}

TEST(BoardTopologyTests, HexesTouchExactlySeventyTwoDistinctEdges)
{
    const BoardTopology topology;
    std::set<EdgeId> edges;
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
    {
        const auto& sides = topology.EdgesOfHex(Hex(hex));
        edges.insert(sides.begin(), sides.end());
    }
    EXPECT_EQ(edges.size(), 72u);
    EXPECT_EQ(edges.begin()->id, 0);
    EXPECT_EQ(edges.rbegin()->id, 71);
}

TEST(BoardTopologyTests, EveryHexHasSixDistinctVerticesAndSixDistinctEdges)
{
    const BoardTopology topology;
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
    {
        const auto& corners = topology.VerticesOfHex(Hex(hex));
        const auto& sides = topology.EdgesOfHex(Hex(hex));
        EXPECT_EQ(std::set<VertexId>(corners.begin(), corners.end()).size(), 6u) << "hex " << hex;
        EXPECT_EQ(std::set<EdgeId>(sides.begin(), sides.end()).size(), 6u) << "hex " << hex;
    }
}

#pragma endregion

#pragma region Vertices

TEST(BoardTopologyTests, EveryVertexHasTwoOrThreeNeighborsAndTheSameNumberOfEdges)
{
    const BoardTopology topology;
    int withTwo = 0;
    int withThree = 0;
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
    {
        const std::size_t count = topology.NeighborVertices(VertexId{vertex}).size();
        EXPECT_TRUE(count == 2 || count == 3) << "vertex " << vertex;
        EXPECT_EQ(topology.EdgesOfVertex(VertexId{vertex}).size(), count) << "vertex " << vertex;
        (count == 2 ? withTwo : withThree) += 1;
    }
    EXPECT_EQ(withTwo, 18);
    EXPECT_EQ(withThree, 36);
}

TEST(BoardTopologyTests, CoastalVerticesTouchOneOrTwoHexesAndInnerOnesTouchThree)
{
    const BoardTopology topology;
    int touchingOne = 0;
    int touchingTwo = 0;
    int touchingThree = 0;
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
    {
        const std::size_t count = topology.HexesOfVertex(VertexId{vertex}).size();
        ASSERT_GE(count, 1u) << "vertex " << vertex;
        ASSERT_LE(count, 3u) << "vertex " << vertex;
        touchingOne += count == 1;
        touchingTwo += count == 2;
        touchingThree += count == 3;
    }
    EXPECT_EQ(touchingOne, 18);
    EXPECT_EQ(touchingTwo, 12);
    EXPECT_EQ(touchingThree, 24);
}

TEST(BoardTopologyTests, VertexTouchingOneHexHasTwoNeighbors)
{
    const BoardTopology topology;
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
        if (topology.HexesOfVertex(VertexId{vertex}).size() == 1)
            EXPECT_EQ(topology.NeighborVertices(VertexId{vertex}).size(), 2u) << "vertex " << vertex;
}

TEST(BoardTopologyTests, NeighborVerticesAreSymmetricAndSorted)
{
    const BoardTopology topology;
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
    {
        const std::vector<VertexId>& neighbors = topology.NeighborVertices(VertexId{vertex});
        EXPECT_TRUE(std::is_sorted(neighbors.begin(), neighbors.end())) << "vertex " << vertex;
        for (const VertexId neighbor : neighbors)
        {
            const std::vector<VertexId>& back = topology.NeighborVertices(neighbor);
            EXPECT_NE(std::find(back.begin(), back.end(), VertexId{vertex}), back.end())
                << vertex << " is not a neighbor of " << neighbor.id;
        }
    }
}

TEST(BoardTopologyTests, HexesOfVertexAreSortedAndTouchThatVertex)
{
    const BoardTopology topology;
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
    {
        const std::vector<HexId>& hexes = topology.HexesOfVertex(VertexId{vertex});
        EXPECT_TRUE(std::is_sorted(hexes.begin(), hexes.end())) << "vertex " << vertex;
        for (const HexId hex : hexes)
        {
            const auto& corners = topology.VerticesOfHex(hex);
            EXPECT_NE(std::find(corners.begin(), corners.end(), VertexId{vertex}), corners.end());
        }
    }
}

#pragma endregion

#pragma region Edges

TEST(BoardTopologyTests, EveryEdgeHasTwoDistinctEndpointsSmallerIdFirst)
{
    const BoardTopology topology;
    for (int edge = 0; edge < IBoard::EDGE_COUNT; ++edge)
    {
        const auto& ends = topology.Endpoints(EdgeId{edge});
        EXPECT_LT(ends[0], ends[1]) << "edge " << edge;
    }
}

TEST(BoardTopologyTests, EdgesAreNumberedByTheirEndpointsInIncreasingOrder)
{
    const BoardTopology topology;
    for (int edge = 1; edge < IBoard::EDGE_COUNT; ++edge)
        EXPECT_LT(topology.Endpoints(EdgeId{edge - 1}), topology.Endpoints(EdgeId{edge})) << "edge " << edge;
}

TEST(BoardTopologyTests, EdgeIsListedAtBothOfItsEndpointsAndNowhereElse)
{
    const BoardTopology topology;
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
    {
        const std::vector<EdgeId>& edges = topology.EdgesOfVertex(VertexId{vertex});
        EXPECT_TRUE(std::is_sorted(edges.begin(), edges.end())) << "vertex " << vertex;
        for (const EdgeId edge : edges)
        {
            const auto& ends = topology.Endpoints(edge);
            EXPECT_TRUE(ends[0] == VertexId{vertex} || ends[1] == VertexId{vertex})
                << "edge " << edge.id << " at vertex " << vertex;
        }
    }
}

TEST(BoardTopologyTests, NeighborVerticesAreTheOtherEndsOfTheEdgesAtAVertex)
{
    const BoardTopology topology;
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
    {
        std::vector<VertexId> otherEnds;
        for (const EdgeId edge : topology.EdgesOfVertex(VertexId{vertex}))
        {
            const auto& ends = topology.Endpoints(edge);
            otherEnds.push_back(ends[0] == VertexId{vertex} ? ends[1] : ends[0]);
        }
        std::sort(otherEnds.begin(), otherEnds.end());
        EXPECT_EQ(otherEnds, topology.NeighborVertices(VertexId{vertex})) << "vertex " << vertex;
    }
}

#pragma endregion

#pragma region Contract with the UI

TEST(BoardTopologyTests, EdgeIOfAHexJoinsVerticesIAndIPlusOne)
{
    const BoardTopology topology;
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
    {
        const auto& corners = topology.VerticesOfHex(Hex(hex));
        const auto& sides = topology.EdgesOfHex(Hex(hex));
        for (int i = 0; i < SIDES; ++i)
        {
            const VertexId first = corners[static_cast<std::size_t>(i)];
            const VertexId second = corners[static_cast<std::size_t>((i + 1) % SIDES)];
            const auto& ends = topology.Endpoints(sides[static_cast<std::size_t>(i)]);
            EXPECT_EQ(ends[0], std::min(first, second)) << "hex " << hex << " side " << i;
            EXPECT_EQ(ends[1], std::max(first, second)) << "hex " << hex << " side " << i;
        }
    }
}

TEST(BoardTopologyTests, VerticesOfTheTopLeftHexStartAtTheTopAndGoClockwise)
{
    const BoardTopology topology;
    // top, upper right, lower right, bottom, lower left, upper left
    EXPECT_EQ(Ids(topology.VerticesOfHex(Hex(0))), (std::vector<int>{0, 4, 8, 12, 7, 3}));
    EXPECT_EQ(Ids(topology.VerticesOfHex(Hex(1))), (std::vector<int>{1, 5, 9, 13, 8, 4}));
}

TEST(BoardTopologyTests, VerticesAreNumberedTopToBottomThenLeftToRight)
{
    const BoardTopology topology;
    // The top corner of each hex of the first row are the first three vertices.
    EXPECT_EQ(topology.VerticesOfHex(Hex(0))[0], VertexId{0});
    EXPECT_EQ(topology.VerticesOfHex(Hex(1))[0], VertexId{1});
    EXPECT_EQ(topology.VerticesOfHex(Hex(2))[0], VertexId{2});
    // The bottom corner of the last hex is the last vertex.
    EXPECT_EQ(topology.VerticesOfHex(Hex(18))[3], VertexId{53});
}

TEST(BoardTopologyTests, FirstEdgeJoinsTheFirstVertexToItsLowerRightNeighbor)
{
    const BoardTopology topology;
    EXPECT_EQ(topology.Endpoints(EdgeId{0})[0], VertexId{0});
    EXPECT_EQ(topology.Endpoints(EdgeId{0})[1], VertexId{3});
    EXPECT_EQ(topology.EdgesOfHex(Hex(0))[0], EdgeId{1}); // top corner to upper right corner
    EXPECT_EQ(topology.Endpoints(EdgeId{71})[1], VertexId{53});
}

TEST(BoardTopologyTests, NeighborsOfTheCenterHexFollowTheSideNumbering)
{
    const BoardTopology topology;
    EXPECT_EQ(topology.NeighborHex(Hex(9), 0), Hex(5));  // upper right
    EXPECT_EQ(topology.NeighborHex(Hex(9), 1), Hex(10)); // right
    EXPECT_EQ(topology.NeighborHex(Hex(9), 2), Hex(14)); // lower right
    EXPECT_EQ(topology.NeighborHex(Hex(9), 3), Hex(13)); // lower left
    EXPECT_EQ(topology.NeighborHex(Hex(9), 4), Hex(8));  // left
    EXPECT_EQ(topology.NeighborHex(Hex(9), 5), Hex(4));  // upper left
}

TEST(BoardTopologyTests, NoNeighborAtTheBorderOfTheBoard)
{
    const BoardTopology topology;
    EXPECT_EQ(topology.NeighborHex(Hex(0), 0), std::nullopt);
    EXPECT_EQ(topology.NeighborHex(Hex(0), 1), Hex(1));
    EXPECT_EQ(topology.NeighborHex(Hex(0), 2), Hex(4));
    EXPECT_EQ(topology.NeighborHex(Hex(0), 3), Hex(3));
    EXPECT_EQ(topology.NeighborHex(Hex(0), 4), std::nullopt);
    EXPECT_EQ(topology.NeighborHex(Hex(0), 5), std::nullopt);
}

TEST(BoardTopologyTests, TwelveOuterHexesLackNeighborsAndTheSevenInnerOnesHaveAllSix)
{
    const BoardTopology topology;
    int hexesWithoutAllNeighbors = 0;
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
    {
        int present = 0;
        for (int side = 0; side < SIDES; ++side)
            present += topology.NeighborHex(Hex(hex), side).has_value();
        hexesWithoutAllNeighbors += present < SIDES;
        if (hex == 9)
            EXPECT_EQ(present, SIDES);
    }
    EXPECT_EQ(hexesWithoutAllNeighbors, 12);
}

TEST(BoardTopologyTests, NeighborHexSharesTheCommonSideEdge)
{
    const BoardTopology topology;
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
        for (int side = 0; side < SIDES; ++side)
        {
            const std::optional<HexId> neighbor = topology.NeighborHex(Hex(hex), side);
            if (!neighbor)
                continue;
            EXPECT_EQ(topology.EdgesOfHex(Hex(hex))[static_cast<std::size_t>(side)],
                      topology.EdgesOfHex(*neighbor)[static_cast<std::size_t>((side + 3) % SIDES)])
                << "hex " << hex << " side " << side;
        }
}

#pragma endregion

#pragma region Invalid ids

TEST(BoardTopologyTests, IdsOutsideTheirRangeAreRejected)
{
    const BoardTopology topology;
    EXPECT_THROW(topology.VerticesOfHex(Hex(19)), std::out_of_range);
    EXPECT_THROW(topology.VerticesOfHex(Hex(-1)), std::out_of_range);
    EXPECT_THROW(topology.NeighborHex(Hex(0), 6), std::out_of_range);
    EXPECT_THROW(topology.NeighborVertices(VertexId{54}), std::out_of_range);
    EXPECT_THROW(topology.Endpoints(EdgeId{72}), std::out_of_range);
}

#pragma endregion
