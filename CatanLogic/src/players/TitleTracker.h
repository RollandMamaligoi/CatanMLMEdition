#pragma once
#include "api/structs/PlayerId.h"
#include "players/Player.h"

#include <optional>
#include <vector>

namespace CatanGame
{
// Who holds the Largest Army and the Longest Road tiles, and how many victory points a player has.
// Game feeds it the current numbers (knights played, longest road per player) after each change.
class TitleTracker
{
  public:
    static constexpr int MIN_KNIGHTS_FOR_LARGEST_ARMY = 3;
    static constexpr int MIN_ROADS_FOR_LONGEST_ROAD = 5;
    static constexpr int TITLE_VICTORY_POINTS = 2;
    static constexpr int VICTORY_POINTS_TO_WIN = 10;

    // One player's number: knights played, or length of their longest continuous road.
    struct Standing
    {
        PlayerId player;
        int value;
    };

#pragma region Titles
    // The tile goes to the first player with at least 3 knights, and only changes hands when another player
    // has strictly more. Returns true if the holder changed.
    bool UpdateLargestArmy(const std::vector<Standing>& knightsPlayed);

    // Same, with at least 5 roads. The holder keeps the tile on a tie. If the holder's road was broken and is no
    // longer the single longest one (or is shorter than 5), the tile goes to the single player with the longest
    // road of at least 5, and to nobody if several players tie. Returns true if the holder changed.
    bool UpdateLongestRoad(const std::vector<Standing>& roadLengths);

    std::optional<PlayerId> LargestArmyHolder() const;
    std::optional<PlayerId> LongestRoadHolder() const;
#pragma endregion

#pragma region Victory points
    // 0, 2 or 4: each tile is worth 2.
    int TitlePoints(PlayerId player) const;

    // What everybody can see: settlements, cities and tiles.
    int VisibleVictoryPoints(const Player& player) const;

    // Visible points plus the player's hidden victory point cards.
    int TotalVictoryPoints(const Player& player) const;

    // 10 or more points, counting the hidden cards.
    bool HasWon(const Player& player) const;
#pragma endregion

  private:
    std::optional<PlayerId> m_largestArmy;
    std::optional<PlayerId> m_longestRoad;
};
} // namespace CatanGame
