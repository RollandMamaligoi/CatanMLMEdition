#include "players/Player.h"
#include "players/TitleTracker.h"

#include <gtest/gtest.h>
#include <vector>

using namespace CatanGame;

namespace
{
constexpr PlayerId ALICE{0};
constexpr PlayerId BOB{1};
constexpr PlayerId CAROL{2};

using Standing = TitleTracker::Standing;
using Standings = std::vector<Standing>;
} // namespace

#pragma region Largest Army

TEST(TitleTrackerTests, NoOneHoldsTheTilesAtTheStart)
{
    const TitleTracker tracker;
    EXPECT_FALSE(tracker.LargestArmyHolder().has_value());
    EXPECT_FALSE(tracker.LongestRoadHolder().has_value());
}

TEST(TitleTrackerTests, LargestArmyNeedsThreeKnights)
{
    TitleTracker tracker;
    EXPECT_FALSE(tracker.UpdateLargestArmy({{ALICE, 2}, {BOB, 1}}));
    EXPECT_FALSE(tracker.LargestArmyHolder().has_value());

    EXPECT_TRUE(tracker.UpdateLargestArmy({{ALICE, 3}, {BOB, 1}}));
    EXPECT_EQ(tracker.LargestArmyHolder(), ALICE);
}

TEST(TitleTrackerTests, LargestArmyOnlyChangesHandsForStrictlyMoreKnights)
{
    TitleTracker tracker;
    tracker.UpdateLargestArmy({{ALICE, 3}, {BOB, 0}});

    EXPECT_FALSE(tracker.UpdateLargestArmy({{ALICE, 3}, {BOB, 3}})); // a tie keeps it
    EXPECT_EQ(tracker.LargestArmyHolder(), ALICE);

    EXPECT_TRUE(tracker.UpdateLargestArmy({{ALICE, 3}, {BOB, 4}}));
    EXPECT_EQ(tracker.LargestArmyHolder(), BOB);
}

TEST(TitleTrackerTests, TheHolderPlayingMoreKnightsChangesNothing)
{
    TitleTracker tracker;
    tracker.UpdateLargestArmy({{ALICE, 3}});
    EXPECT_FALSE(tracker.UpdateLargestArmy({{ALICE, 4}, {BOB, 2}}));
    EXPECT_EQ(tracker.LargestArmyHolder(), ALICE);
}

TEST(TitleTrackerTests, LargestArmyIsNotAwardedOnATieBetweenChallengers)
{
    TitleTracker tracker;
    EXPECT_FALSE(tracker.UpdateLargestArmy({{ALICE, 3}, {BOB, 3}}));
    EXPECT_FALSE(tracker.LargestArmyHolder().has_value());
}

#pragma endregion

#pragma region Longest Road

TEST(TitleTrackerTests, LongestRoadNeedsFiveRoads)
{
    TitleTracker tracker;
    EXPECT_FALSE(tracker.UpdateLongestRoad({{ALICE, 4}, {BOB, 2}}));
    EXPECT_FALSE(tracker.LongestRoadHolder().has_value());

    EXPECT_TRUE(tracker.UpdateLongestRoad({{ALICE, 5}, {BOB, 2}}));
    EXPECT_EQ(tracker.LongestRoadHolder(), ALICE);
}

TEST(TitleTrackerTests, LongestRoadOnlyChangesHandsForAStrictlyLongerRoad)
{
    TitleTracker tracker;
    tracker.UpdateLongestRoad({{ALICE, 6}, {BOB, 3}});

    EXPECT_FALSE(tracker.UpdateLongestRoad({{ALICE, 6}, {BOB, 6}})); // a tie keeps it
    EXPECT_EQ(tracker.LongestRoadHolder(), ALICE);

    EXPECT_TRUE(tracker.UpdateLongestRoad({{ALICE, 6}, {BOB, 7}}));
    EXPECT_EQ(tracker.LongestRoadHolder(), BOB);
}

TEST(TitleTrackerTests, ABrokenRoadPassesTheTileToTheSingleLongestRoad)
{
    TitleTracker tracker;
    tracker.UpdateLongestRoad({{ALICE, 7}, {BOB, 6}}); // the example from the rulebook
    EXPECT_TRUE(tracker.UpdateLongestRoad({{ALICE, 4}, {BOB, 6}}));
    EXPECT_EQ(tracker.LongestRoadHolder(), BOB);
}

TEST(TitleTrackerTests, ABrokenRoadWithATieForTheLongestLeavesTheTileUnclaimed)
{
    TitleTracker tracker;
    tracker.UpdateLongestRoad({{ALICE, 7}, {BOB, 6}, {CAROL, 6}});
    EXPECT_TRUE(tracker.UpdateLongestRoad({{ALICE, 4}, {BOB, 6}, {CAROL, 6}}));
    EXPECT_FALSE(tracker.LongestRoadHolder().has_value());

    EXPECT_TRUE(tracker.UpdateLongestRoad({{ALICE, 4}, {BOB, 7}, {CAROL, 6}}));
    EXPECT_EQ(tracker.LongestRoadHolder(), BOB);
}

TEST(TitleTrackerTests, ABrokenRoadStillTiedForTheLongestKeepsTheTile)
{
    TitleTracker tracker;
    tracker.UpdateLongestRoad({{ALICE, 7}, {BOB, 6}});
    EXPECT_FALSE(tracker.UpdateLongestRoad({{ALICE, 6}, {BOB, 6}}));
    EXPECT_EQ(tracker.LongestRoadHolder(), ALICE);
}

TEST(TitleTrackerTests, ABrokenRoadShorterThanFiveLeavesTheTileUnclaimedWhenNobodyElseQualifies)
{
    TitleTracker tracker;
    tracker.UpdateLongestRoad({{ALICE, 5}, {BOB, 3}});
    EXPECT_TRUE(tracker.UpdateLongestRoad({{ALICE, 4}, {BOB, 3}}));
    EXPECT_FALSE(tracker.LongestRoadHolder().has_value());
}

TEST(TitleTrackerTests, NothingChangesWhenTheRoadsStayTheSame)
{
    TitleTracker tracker;
    tracker.UpdateLongestRoad({{ALICE, 5}});
    EXPECT_FALSE(tracker.UpdateLongestRoad({{ALICE, 5}}));
    EXPECT_FALSE(TitleTracker{}.UpdateLongestRoad({{ALICE, 2}}));
}

#pragma endregion

#pragma region Victory points

namespace
{
// A player with `settlements` settlements on the board, `cities` of which are upgraded to cities.
Player MakePlayerWithBuildings(PlayerId id, int settlements, int cities)
{
    Player player(id);
    for (int i = 0; i < settlements; ++i)
        player.TakeSettlement();
    for (int i = 0; i < cities; ++i)
        player.UpgradeToCity();
    return player;
}
} // namespace

TEST(TitleTrackerTests, EachTileIsWorthTwoPoints)
{
    TitleTracker tracker;
    EXPECT_EQ(tracker.TitlePoints(ALICE), 0);

    tracker.UpdateLargestArmy({{ALICE, 3}});
    EXPECT_EQ(tracker.TitlePoints(ALICE), 2);
    EXPECT_EQ(tracker.TitlePoints(BOB), 0);

    tracker.UpdateLongestRoad({{ALICE, 5}});
    EXPECT_EQ(tracker.TitlePoints(ALICE), 4);

    tracker.UpdateLongestRoad({{ALICE, 5}, {BOB, 6}});
    EXPECT_EQ(tracker.TitlePoints(ALICE), 2);
    EXPECT_EQ(tracker.TitlePoints(BOB), 2);
}

TEST(TitleTrackerTests, VisiblePointsAreBuildingsPlusTiles)
{
    TitleTracker tracker;
    tracker.UpdateLargestArmy({{ALICE, 3}});
    Player player = MakePlayerWithBuildings(ALICE, 3, 1); // 2 settlements + 1 city = 4 points
    player.AddDevCard(DevCardType::VICTORY_POINT);
    EXPECT_EQ(tracker.VisibleVictoryPoints(player), 4 + 2);
}

TEST(TitleTrackerTests, TotalPointsAlsoCountTheHiddenVictoryPointCards)
{
    TitleTracker tracker;
    tracker.UpdateLargestArmy({{ALICE, 3}});
    Player player = MakePlayerWithBuildings(ALICE, 3, 1);
    player.AddDevCard(DevCardType::VICTORY_POINT);
    player.AddDevCard(DevCardType::VICTORY_POINT);
    player.AddDevCard(DevCardType::KNIGHT);
    EXPECT_EQ(tracker.TotalVictoryPoints(player), 4 + 2 + 2);
}

TEST(TitleTrackerTests, TenPointsWinTheGameAndNineDoNot)
{
    const TitleTracker tracker;
    Player player = MakePlayerWithBuildings(ALICE, 5, 4); // 1 settlement + 4 cities = 9 points
    EXPECT_EQ(tracker.TotalVictoryPoints(player), 9);
    EXPECT_FALSE(tracker.HasWon(player));

    player.AddDevCard(DevCardType::VICTORY_POINT);
    EXPECT_EQ(tracker.TotalVictoryPoints(player), 10);
    EXPECT_TRUE(tracker.HasWon(player));
}

TEST(TitleTrackerTests, ATileCanDecideTheGame)
{
    TitleTracker tracker;
    const Player player = MakePlayerWithBuildings(ALICE, 5, 3); // 2 settlements + 3 cities = 8 points
    EXPECT_FALSE(tracker.HasWon(player));
    tracker.UpdateLongestRoad({{ALICE, 5}});
    EXPECT_TRUE(tracker.HasWon(player));
}

#pragma endregion
