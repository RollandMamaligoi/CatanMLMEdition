#include "players/TitleTracker.h"

#include <algorithm>

namespace CatanGame
{
namespace
{
using Standing = TitleTracker::Standing;

int ValueOf(const std::vector<Standing>& standings, PlayerId player)
{
    const auto found = std::ranges::find(standings, player, &Standing::player);
    return found == standings.end() ? 0 : found->value;
}

// The highest value that reaches `minimum`, or nothing if nobody does.
std::optional<int> BestValue(const std::vector<Standing>& standings, int minimum)
{
    std::optional<int> best;
    for (const Standing& standing : standings)
    {
        if (standing.value >= minimum && (!best || standing.value > *best))
            best = standing.value;
    }
    return best;
}

std::vector<PlayerId> PlayersWithValue(const std::vector<Standing>& standings, int value)
{
    std::vector<PlayerId> players;
    for (const Standing& standing : standings)
    {
        if (standing.value == value)
            players.push_back(standing.player);
    }
    return players;
}
} // namespace

#pragma region Titles
bool TitleTracker::UpdateLargestArmy(const std::vector<Standing>& knightsPlayed)
{
    const std::optional<int> best = BestValue(knightsPlayed, MIN_KNIGHTS_FOR_LARGEST_ARMY);
    if (!best)
        return false;
    if (m_largestArmy && ValueOf(knightsPlayed, *m_largestArmy) >= *best)
        return false; // the holder keeps it unless somebody has strictly more

    const std::vector<PlayerId> leaders = PlayersWithValue(knightsPlayed, *best);
    if (leaders.size() != 1)
        return false; // a tie between challengers never takes the tile from the holder
    m_largestArmy = leaders.front();
    return true;
}

bool TitleTracker::UpdateLongestRoad(const std::vector<Standing>& roadLengths)
{
    const std::optional<PlayerId> previousHolder = m_longestRoad;

    const std::optional<int> best = BestValue(roadLengths, MIN_ROADS_FOR_LONGEST_ROAD);
    if (!best)
    {
        m_longestRoad.reset();
    }
    else if (!(m_longestRoad && ValueOf(roadLengths, *m_longestRoad) == *best))
    {
        const std::vector<PlayerId> leaders = PlayersWithValue(roadLengths, *best);
        if (leaders.size() == 1)
            m_longestRoad = leaders.front();
        else
            m_longestRoad.reset();
    }
    return m_longestRoad != previousHolder;
}

std::optional<PlayerId> TitleTracker::LargestArmyHolder() const
{
    return m_largestArmy;
}

std::optional<PlayerId> TitleTracker::LongestRoadHolder() const
{
    return m_longestRoad;
}
#pragma endregion

#pragma region Victory points
int TitleTracker::TitlePoints(PlayerId player) const
{
    int points = 0;
    if (m_largestArmy == player)
        points += TITLE_VICTORY_POINTS;
    if (m_longestRoad == player)
        points += TITLE_VICTORY_POINTS;
    return points;
}

int TitleTracker::VisibleVictoryPoints(const Player& player) const
{
    return player.BuildingVictoryPoints() + TitlePoints(player.Id());
}

int TitleTracker::TotalVictoryPoints(const Player& player) const
{
    return VisibleVictoryPoints(player) + player.DevCardCount(DevCardType::VICTORY_POINT);
}

bool TitleTracker::HasWon(const Player& player) const
{
    return TotalVictoryPoints(player) >= VICTORY_POINTS_TO_WIN;
}
#pragma endregion
} // namespace CatanGame
