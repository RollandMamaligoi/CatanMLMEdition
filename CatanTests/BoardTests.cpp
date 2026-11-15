#include "board/Board.h"

#include <gtest/gtest.h>
#include <map>
#include <set>

using namespace CatanGame;

namespace
{
constexpr std::uint32_t SEED = 42;

HexId Hex(int id)
{
    return HexId{id};
}

bool SameTerrainsTokensAndPorts(const IBoard& first, const IBoard& second)
{
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
        if (first.GetTerrain(Hex(hex)) != second.GetTerrain(Hex(hex)) ||
            first.GetNumberToken(Hex(hex)) != second.GetNumberToken(Hex(hex)))
            return false;
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
        if (first.GetPortAtVertex(VertexId{vertex}) != second.GetPortAtVertex(VertexId{vertex}))
            return false;
    return true;
}
} // namespace

#pragma region Structure

TEST(BoardTests, VerticesOfAHexFollowTheContractOrder)
{
    const Board board(SEED);
    const std::array<VertexId, 6> expected = {VertexId{0},  VertexId{4}, VertexId{8},
                                              VertexId{12}, VertexId{7}, VertexId{3}};
    EXPECT_EQ(board.GetVerticesOfHex(Hex(0)), expected);
}

TEST(BoardTests, EdgeIOfAHexJoinsVerticesIAndIPlusOne)
{
    const Board board(SEED);
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
        for (int side = 0; side < IBoard::SIDES_PER_HEX; ++side)
        {
            const auto corners = board.GetVerticesOfHex(Hex(hex));
            const auto ends = board.GetEndpoints(board.GetEdgesOfHex(Hex(hex))[static_cast<std::size_t>(side)]);
            const std::set<VertexId> expected = {corners[static_cast<std::size_t>(side)],
                                                 corners[static_cast<std::size_t>((side + 1) % 6)]};
            EXPECT_EQ(std::set<VertexId>(ends.begin(), ends.end()), expected) << "hex " << hex << " side " << side;
        }
}

TEST(BoardTests, NeighborHexAcrossASideIsNothingAtTheBorder)
{
    const Board board(SEED);
    EXPECT_EQ(board.GetNeighborHex(Hex(9), 0), Hex(5));
    EXPECT_EQ(board.GetNeighborHex(Hex(0), 0), std::nullopt);
    EXPECT_EQ(board.GetNeighborHex(Hex(18), 3), std::nullopt);
}

TEST(BoardTests, VertexKnowsTheHexesAndEdgesAroundIt)
{
    const Board board(SEED);
    EXPECT_EQ(board.GetHexesOfVertex(VertexId{4}), (std::vector<HexId>{Hex(0), Hex(1)}));
    EXPECT_EQ(board.GetNeighborVertices(VertexId{4}), (std::vector<VertexId>{VertexId{0}, VertexId{1}, VertexId{8}}));
    EXPECT_EQ(board.GetEdgesOfVertex(VertexId{4}).size(), 3u);
    EXPECT_EQ(board.GetEndpoints(EdgeId{1}), (std::array<VertexId, 2>{VertexId{0}, VertexId{4}}));
}

TEST(BoardTests, IdsOutsideTheirRangeAreRejected)
{
    const Board board(SEED);
    EXPECT_THROW(board.GetVerticesOfHex(Hex(19)), std::out_of_range);
    EXPECT_THROW(board.GetTerrain(Hex(-1)), std::out_of_range);
    EXPECT_THROW(board.GetNumberToken(Hex(19)), std::out_of_range);
    EXPECT_THROW(board.GetPortAtVertex(VertexId{54}), std::out_of_range);
    EXPECT_THROW(board.GetEndpoints(EdgeId{72}), std::out_of_range);
}

#pragma endregion

#pragma region Terrains and tokens

TEST(BoardTests, ResourcesAreDistributedFourFourFourThreeThreeAndOneDesert)
{
    const Board board(SEED);
    std::map<TerrainType, int> counts;
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
        ++counts[board.GetTerrain(Hex(hex))];
    EXPECT_EQ(counts[TerrainType::FOREST], 4);
    EXPECT_EQ(counts[TerrainType::PASTURE], 4);
    EXPECT_EQ(counts[TerrainType::FIELDS], 4);
    EXPECT_EQ(counts[TerrainType::HILLS], 3);
    EXPECT_EQ(counts[TerrainType::MOUNTAINS], 3);
    EXPECT_EQ(counts[TerrainType::DESERT], 1);
}

TEST(BoardTests, OnlyTheDesertHasNoNumberToken)
{
    const Board board(SEED);
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
    {
        const std::optional<int> token = board.GetNumberToken(Hex(hex));
        if (board.GetTerrain(Hex(hex)) == TerrainType::DESERT)
            EXPECT_EQ(token, std::nullopt);
        else
        {
            ASSERT_TRUE(token.has_value()) << "hex " << hex;
            EXPECT_GE(*token, 2);
            EXPECT_LE(*token, 12);
            EXPECT_NE(*token, 7);
        }
    }
}

TEST(BoardTests, RobberStartsOnTheDesert)
{
    for (std::uint32_t seed = 0; seed < 30; ++seed)
    {
        const Board board(seed);
        EXPECT_EQ(board.GetTerrain(board.GetRobberHex()), TerrainType::DESERT) << "seed " << seed;
    }
}

#pragma endregion

#pragma region Seed

TEST(BoardTests, SameSeedBuildsTheSameBoard)
{
    EXPECT_TRUE(SameTerrainsTokensAndPorts(Board(SEED), Board(SEED)));
    EXPECT_TRUE(SameTerrainsTokensAndPorts(Board(0), Board(0)));
}

TEST(BoardTests, DifferentSeedsBuildDifferentBoards)
{
    int differentFromFirst = 0;
    const Board first(0);
    for (std::uint32_t seed = 1; seed < 20; ++seed)
        differentFromFirst += !SameTerrainsTokensAndPorts(first, Board(seed));
    EXPECT_EQ(differentFromFirst, 19);
}

#pragma endregion

#pragma region Ports

TEST(BoardTests, NineHarborsSitOnEighteenVertices)
{
    const Board board(SEED);
    std::map<PortType, int> vertexCounts;
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
        if (const auto port = board.GetPortAtVertex(VertexId{vertex}))
            ++vertexCounts[*port];
    EXPECT_EQ(vertexCounts[PortType::GENERIC], 8);
    for (const PortType specific : {PortType::WOOD, PortType::BRICK, PortType::SHEEP, PortType::WHEAT, PortType::ORE})
        EXPECT_EQ(vertexCounts[specific], 2) << ToString(specific);
}

TEST(BoardTests, PortsAreOnCoastVerticesOnly)
{
    const Board board(SEED);
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
        if (board.GetPortAtVertex(VertexId{vertex}))
            EXPECT_LE(board.GetHexesOfVertex(VertexId{vertex}).size(), 2u) << "vertex " << vertex;
}

TEST(BoardTests, VertexWithoutAHarborHasNoPort)
{
    const Board board(SEED);
    // The vertex in the middle of the board touches three hexes, so it is never a harbor.
    const VertexId inner = board.GetVerticesOfHex(Hex(9))[0];
    EXPECT_EQ(board.GetPortAtVertex(inner), std::nullopt);
}

#pragma endregion
