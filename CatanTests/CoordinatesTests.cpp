#include "board/Coordinates.h"

#include <gtest/gtest.h>
#include <set>

using namespace CatanGame;
using Coordinates::Axial;
using Coordinates::Point;

TEST(CoordinatesTests, BoardHasNineteenDistinctHexes)
{
    const std::vector<Axial> hexes = Coordinates::AllHexes();
    EXPECT_EQ(hexes.size(), 19u);
    EXPECT_EQ(std::set<Axial>(hexes.begin(), hexes.end()).size(), 19u);
}

TEST(CoordinatesTests, HexesAreListedRowByRowInRowsOfThreeFourFiveFourThree)
{
    const std::vector<Axial> hexes = Coordinates::AllHexes();
    const int expectedRowSizes[] = {3, 4, 5, 4, 3};
    std::size_t index = 0;
    for (int row = 0; row < 5; ++row)
        for (int i = 0; i < expectedRowSizes[row]; ++i, ++index)
            EXPECT_EQ(hexes[index].r, row - 2) << "hex " << index;
    EXPECT_EQ(index, hexes.size());
}

TEST(CoordinatesTests, HexesInARowGoFromLeftToRight)
{
    const std::vector<Axial> hexes = Coordinates::AllHexes();
    for (std::size_t i = 1; i < hexes.size(); ++i)
        if (hexes[i].r == hexes[i - 1].r)
            EXPECT_EQ(hexes[i].q, hexes[i - 1].q + 1) << "hex " << i;
}

TEST(CoordinatesTests, FirstAndLastHexOfEveryRow)
{
    const std::vector<Axial> hexes = Coordinates::AllHexes();
    EXPECT_EQ(hexes[0], (Axial{0, -2}));
    EXPECT_EQ(hexes[3], (Axial{-1, -1}));
    EXPECT_EQ(hexes[7], (Axial{-2, 0}));
    EXPECT_EQ(hexes[9], (Axial{0, 0}));
    EXPECT_EQ(hexes[11], (Axial{2, 0}));
    EXPECT_EQ(hexes[12], (Axial{-2, 1}));
    EXPECT_EQ(hexes[16], (Axial{-2, 2}));
    EXPECT_EQ(hexes[18], (Axial{0, 2}));
}

TEST(CoordinatesTests, NeighborsOfTheCenterFollowTheSideNumbering)
{
    const Axial center{0, 0};
    EXPECT_EQ(Coordinates::Neighbor(center, 0), (Axial{1, -1})); // upper right
    EXPECT_EQ(Coordinates::Neighbor(center, 1), (Axial{1, 0}));  // right
    EXPECT_EQ(Coordinates::Neighbor(center, 2), (Axial{0, 1}));  // lower right
    EXPECT_EQ(Coordinates::Neighbor(center, 3), (Axial{-1, 1})); // lower left
    EXPECT_EQ(Coordinates::Neighbor(center, 4), (Axial{-1, 0})); // left
    EXPECT_EQ(Coordinates::Neighbor(center, 5), (Axial{0, -1})); // upper left
}

TEST(CoordinatesTests, NeighborAcrossASideAndBackAcrossTheOppositeSideIsTheSameHex)
{
    for (const Axial& hex : Coordinates::AllHexes())
        for (int side = 0; side < 6; ++side)
            EXPECT_EQ(Coordinates::Neighbor(Coordinates::Neighbor(hex, side), (side + 3) % 6), hex);
}

TEST(CoordinatesTests, NeighborsOutsideTheBoardAreStillComputed)
{
    EXPECT_EQ(Coordinates::Neighbor(Axial{0, -2}, 5), (Axial{0, -3}));
}

TEST(CoordinatesTests, CornersOfTheCenterHexAreInClockwiseOrderStartingAtTheTop)
{
    const Axial center{0, 0};
    EXPECT_EQ(Coordinates::Corner(center, 0), (Point{0, -2}));  // top
    EXPECT_EQ(Coordinates::Corner(center, 1), (Point{1, -1}));  // upper right
    EXPECT_EQ(Coordinates::Corner(center, 2), (Point{1, 1}));   // lower right
    EXPECT_EQ(Coordinates::Corner(center, 3), (Point{0, 2}));   // bottom
    EXPECT_EQ(Coordinates::Corner(center, 4), (Point{-1, 1}));  // lower left
    EXPECT_EQ(Coordinates::Corner(center, 5), (Point{-1, -1})); // upper left
}

TEST(CoordinatesTests, NeighborHexesShareExactlyTheTwoCornersOfTheirCommonSide)
{
    for (const Axial& hex : Coordinates::AllHexes())
        for (int side = 0; side < 6; ++side)
        {
            const Axial neighbor = Coordinates::Neighbor(hex, side);
            for (int k = 0; k < 2; ++k)
                EXPECT_EQ(Coordinates::Corner(hex, (side + k) % 6), Coordinates::Corner(neighbor, (side + 4 - k) % 6));
        }
}

TEST(CoordinatesTests, PointsAreOrderedTopToBottomThenLeftToRight)
{
    EXPECT_LT((Point{5, -2}), (Point{-5, 0}));
    EXPECT_LT((Point{-1, 3}), (Point{2, 3}));
    EXPECT_EQ((Point{2, 3}), (Point{2, 3}));
}

TEST(CoordinatesTests, CornersWithInvalidIndexAreRejected)
{
    EXPECT_THROW(Coordinates::Corner(Axial{}, 6), std::out_of_range);
    EXPECT_THROW(Coordinates::Neighbor(Axial{}, -1), std::out_of_range);
}
