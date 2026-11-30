#include "api/structs/EdgeId.h"
#include "api/structs/HexId.h"
#include "api/structs/VertexId.h"

#include <gtest/gtest.h>

#include <set>

using namespace CatanGame;

TEST(BoardIdTests, DefaultIdIsZero)
{
    EXPECT_EQ(HexId{}.id, 0);
    EXPECT_EQ(VertexId{}.id, 0);
    EXPECT_EQ(EdgeId{}.id, 0);
}

TEST(BoardIdTests, IdsWithTheSameValueAreEqual)
{
    EXPECT_EQ(HexId{18}, HexId{18});
    EXPECT_EQ(VertexId{53}, VertexId{53});
    EXPECT_EQ(EdgeId{71}, EdgeId{71});
}

TEST(BoardIdTests, IdsWithDifferentValuesAreNotEqual)
{
    EXPECT_NE(HexId{3}, HexId{4});
    EXPECT_NE(VertexId{0}, VertexId{53});
    EXPECT_NE(EdgeId{10}, EdgeId{11});
}

TEST(BoardIdTests, IdsAreOrderedByTheirValue)
{
    EXPECT_LT(HexId{2}, HexId{5});
    EXPECT_GT(VertexId{40}, VertexId{7});
    EXPECT_LE(EdgeId{9}, EdgeId{9});
    EXPECT_GE(EdgeId{9}, EdgeId{9});
}

TEST(BoardIdTests, IdsWorkAsKeysOfAnOrderedSet)
{
    const std::set<VertexId> vertices{VertexId{5}, VertexId{1}, VertexId{5}, VertexId{3}};
    ASSERT_EQ(vertices.size(), 3u);
    EXPECT_EQ(vertices.begin()->id, 1);
    EXPECT_EQ(vertices.rbegin()->id, 5);
}
