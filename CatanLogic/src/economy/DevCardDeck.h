#pragma once
#include "api/enums/DevCardType.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace CatanGame
{
// The face-down stack of development cards. Cards never go back into it; once it is empty nobody can buy more.
class DevCardDeck
{
  public:
    static constexpr int KNIGHT_CARDS = 14;
    static constexpr int VICTORY_POINT_CARDS = 5;
    static constexpr int ROAD_BUILDING_CARDS = 2;
    static constexpr int YEAR_OF_PLENTY_CARDS = 2; // "Invention" in the printed rulebook
    static constexpr int MONOPOLY_CARDS = 2;
    static constexpr int TOTAL_CARDS =
        KNIGHT_CARDS + VICTORY_POINT_CARDS + ROAD_BUILDING_CARDS + YEAR_OF_PLENTY_CARDS + MONOPOLY_CARDS;

    // All 25 cards, shuffled. The same seed gives the same order on the same platform.
    explicit DevCardDeck(unsigned int seed);

    // A deck with exactly these cards, the first one is drawn first. Used by tests and by replays.
    explicit DevCardDeck(std::vector<DevCardType> cardsInDrawOrder);

    // The top card, or nothing if the deck is empty.
    std::optional<DevCardType> Draw();

    int Remaining() const;

  private:
    std::vector<DevCardType> m_cards;
    std::size_t m_nextIndex = 0;
};
} // namespace CatanGame
