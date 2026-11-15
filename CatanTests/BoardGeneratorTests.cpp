#include "board/BoardGenerator.h"

#include <algorithm>
#include <gtest/gtest.h>
#include <map>
#include <set>

using namespace CatanGame;

namespace
{
constexpr std::uint32_t SEED = 42;

const BoardTopology& Topology()
{
    static const BoardTopology topology;
    return topology;
}

BoardLayout Layout(std::uint32_t seed = SEED)
{
    return BoardGenerator::Generate(seed, Topology());
}

bool IsRed(const std::optional<int>& token)
{
    return token == 6 || token == 8;
}
} // namespace

#pragma region Terrains

TEST(BoardGeneratorTests, TerrainsAreFourForestFourPastureFourFieldsThreeHillsThreeMountainsOneDesert)
{
    for (std::uint32_t seed = 0; seed < 50; ++seed)
    {
        const BoardLayout layout = Layout(seed);
        std::map<TerrainType, int> counts;
        for (const TerrainType terrain : layout.terrains)
            ++counts[terrain];
        EXPECT_EQ(counts[TerrainType::FOREST], 4) << "seed " << seed;
        EXPECT_EQ(counts[TerrainType::PASTURE], 4) << "seed " << seed;
        EXPECT_EQ(counts[TerrainType::FIELDS], 4) << "seed " << seed;
        EXPECT_EQ(counts[TerrainType::HILLS], 3) << "seed " << seed;
        EXPECT_EQ(counts[TerrainType::MOUNTAINS], 3) << "seed " << seed;
        EXPECT_EQ(counts[TerrainType::DESERT], 1) << "seed " << seed;
    }
}

TEST(BoardGeneratorTests, DesertHexIsTheOneWithDesertTerrain)
{
    for (std::uint32_t seed = 0; seed < 50; ++seed)
    {
        const BoardLayout layout = Layout(seed);
        EXPECT_EQ(layout.terrains[static_cast<std::size_t>(layout.desertHex.id)], TerrainType::DESERT);
    }
}

#pragma endregion

#pragma region Number tokens

TEST(BoardGeneratorTests, EighteenTokensOfTheStandardSetSitOnTheNonDesertHexes)
{
    const std::vector<int> expected = {2, 3, 3, 4, 4, 5, 5, 6, 6, 8, 8, 9, 9, 10, 10, 11, 11, 12};
    for (std::uint32_t seed = 0; seed < 50; ++seed)
    {
        const BoardLayout layout = Layout(seed);
        std::vector<int> tokens;
        for (std::size_t hex = 0; hex < layout.numberTokens.size(); ++hex)
        {
            if (layout.terrains[hex] == TerrainType::DESERT)
                EXPECT_EQ(layout.numberTokens[hex], std::nullopt) << "seed " << seed;
            else
                tokens.push_back(layout.numberTokens[hex].value());
        }
        std::sort(tokens.begin(), tokens.end());
        EXPECT_EQ(tokens, expected) << "seed " << seed;
    }
}

TEST(BoardGeneratorTests, NoSixOrEightIsNextToAnotherSixOrEight)
{
    for (std::uint32_t seed = 0; seed < 300; ++seed)
    {
        const BoardLayout layout = Layout(seed);
        for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
        {
            if (!IsRed(layout.numberTokens[static_cast<std::size_t>(hex)]))
                continue;
            for (int side = 0; side < IBoard::SIDES_PER_HEX; ++side)
            {
                const std::optional<HexId> neighbor = Topology().NeighborHex(HexId{hex}, side);
                if (neighbor)
                    EXPECT_FALSE(IsRed(layout.numberTokens[static_cast<std::size_t>(neighbor->id)]))
                        << "seed " << seed << ": hexes " << hex << " and " << neighbor->id;
            }
        }
    }
}

#pragma endregion

#pragma region Reproducibility

TEST(BoardGeneratorTests, SameSeedGivesTheSameLayout)
{
    EXPECT_EQ(Layout(SEED), Layout(SEED));
    EXPECT_EQ(Layout(0), Layout(0));
}

TEST(BoardGeneratorTests, DifferentSeedsGiveDifferentLayouts)
{
    std::set<std::vector<int>> seen;
    for (std::uint32_t seed = 0; seed < 20; ++seed)
    {
        const BoardLayout layout = Layout(seed);
        std::vector<int> fingerprint;
        for (std::size_t hex = 0; hex < layout.terrains.size(); ++hex)
        {
            fingerprint.push_back(static_cast<int>(layout.terrains[hex]));
            fingerprint.push_back(layout.numberTokens[hex].value_or(0));
        }
        seen.insert(fingerprint);
    }
    EXPECT_EQ(seen.size(), 20u);
}

#pragma endregion

#pragma region Coast

TEST(BoardGeneratorTests, CoastHasThirtyDistinctEdgesEachOnOnlyOneHex)
{
    const std::vector<EdgeId> coast = BoardGenerator::CoastEdgesClockwise(Topology());
    EXPECT_EQ(coast.size(), 30u);
    EXPECT_EQ(std::set<EdgeId>(coast.begin(), coast.end()).size(), 30u);

    std::map<EdgeId, int> hexesPerEdge;
    for (int hex = 0; hex < IBoard::HEX_COUNT; ++hex)
        for (const EdgeId edge : Topology().EdgesOfHex(HexId{hex}))
            ++hexesPerEdge[edge];
    for (const EdgeId edge : coast)
        EXPECT_EQ(hexesPerEdge[edge], 1) << "edge " << edge.id;
}

TEST(BoardGeneratorTests, CoastStartsAtTheTopCornerOfHexZeroAndGoesClockwise)
{
    const std::vector<EdgeId> coast = BoardGenerator::CoastEdgesClockwise(Topology());
    EXPECT_EQ(Topology().Endpoints(coast[0]), (std::array<VertexId, 2>{VertexId{0}, VertexId{4}}));
    EXPECT_EQ(Topology().Endpoints(coast[1]), (std::array<VertexId, 2>{VertexId{1}, VertexId{4}}));
    EXPECT_EQ(Topology().Endpoints(coast[2]), (std::array<VertexId, 2>{VertexId{1}, VertexId{5}}));
}

TEST(BoardGeneratorTests, ConsecutiveCoastEdgesShareAVertexAndTheCoastIsClosed)
{
    const std::vector<EdgeId> coast = BoardGenerator::CoastEdgesClockwise(Topology());
    for (std::size_t i = 0; i < coast.size(); ++i)
    {
        const auto& current = Topology().Endpoints(coast[i]);
        const auto& next = Topology().Endpoints(coast[(i + 1) % coast.size()]);
        const bool share =
            current[0] == next[0] || current[0] == next[1] || current[1] == next[0] || current[1] == next[1];
        EXPECT_TRUE(share) << "coast edges " << i << " and " << (i + 1) % coast.size();
    }
}

#pragma endregion

#pragma region Ports

TEST(BoardGeneratorTests, NineHarborsMakeEighteenPortVertices)
{
    for (std::uint32_t seed = 0; seed < 50; ++seed)
    {
        const BoardLayout layout = Layout(seed);
        std::map<PortType, int> vertexCounts;
        for (const std::optional<PortType>& port : layout.portAtVertex)
            if (port)
                ++vertexCounts[*port];
        // Every harbor has two vertices: four generic harbors and one per resource.
        EXPECT_EQ(vertexCounts[PortType::GENERIC], 8) << "seed " << seed;
        EXPECT_EQ(vertexCounts[PortType::WOOD], 2) << "seed " << seed;
        EXPECT_EQ(vertexCounts[PortType::BRICK], 2) << "seed " << seed;
        EXPECT_EQ(vertexCounts[PortType::SHEEP], 2) << "seed " << seed;
        EXPECT_EQ(vertexCounts[PortType::WHEAT], 2) << "seed " << seed;
        EXPECT_EQ(vertexCounts[PortType::ORE], 2) << "seed " << seed;
    }
}

TEST(BoardGeneratorTests, HarborsSitOnCoastEdgesWithTheSameTypeAtBothEnds)
{
    const BoardLayout layout = Layout();
    const std::vector<EdgeId> coast = BoardGenerator::CoastEdgesClockwise(Topology());
    const std::size_t harborPositions[] = {0, 3, 6, 10, 13, 16, 20, 23, 26};
    for (const std::size_t position : harborPositions)
    {
        const auto& ends = Topology().Endpoints(coast[position]);
        const auto first = layout.portAtVertex[static_cast<std::size_t>(ends[0].id)];
        const auto second = layout.portAtVertex[static_cast<std::size_t>(ends[1].id)];
        ASSERT_TRUE(first.has_value()) << "coast edge " << position;
        EXPECT_EQ(first, second) << "coast edge " << position;
    }
}

TEST(BoardGeneratorTests, PortVerticesAreAllOnTheCoast)
{
    const BoardLayout layout = Layout();
    for (int vertex = 0; vertex < IBoard::VERTEX_COUNT; ++vertex)
        if (layout.portAtVertex[static_cast<std::size_t>(vertex)])
            EXPECT_LE(Topology().HexesOfVertex(VertexId{vertex}).size(), 2u) << "vertex " << vertex;
}

TEST(BoardGeneratorTests, TwoHarborsNeverShareAVertex)
{
    const BoardLayout layout = Layout();
    const std::vector<EdgeId> coast = BoardGenerator::CoastEdgesClockwise(Topology());
    const std::size_t harborPositions[] = {0, 3, 6, 10, 13, 16, 20, 23, 26};
    std::set<VertexId> vertices;
    for (const std::size_t position : harborPositions)
        for (const VertexId end : Topology().Endpoints(coast[position]))
            EXPECT_TRUE(vertices.insert(end).second) << "vertex " << end.id;
    EXPECT_EQ(vertices.size(), 18u);
}

#pragma endregion
