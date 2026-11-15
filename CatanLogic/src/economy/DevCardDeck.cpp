#include "economy/DevCardDeck.h"

#include <algorithm>
#include <random>
#include <utility>

namespace CatanGame
{
namespace
{
void AddCopies(std::vector<DevCardType>& cards, DevCardType type, int count)
{
    cards.insert(cards.end(), static_cast<std::size_t>(count), type);
}
} // namespace

DevCardDeck::DevCardDeck(unsigned int seed)
{
    m_cards.reserve(static_cast<std::size_t>(TOTAL_CARDS));
    AddCopies(m_cards, DevCardType::KNIGHT, KNIGHT_CARDS);
    AddCopies(m_cards, DevCardType::VICTORY_POINT, VICTORY_POINT_CARDS);
    AddCopies(m_cards, DevCardType::ROAD_BUILDING, ROAD_BUILDING_CARDS);
    AddCopies(m_cards, DevCardType::YEAR_OF_PLENTY, YEAR_OF_PLENTY_CARDS);
    AddCopies(m_cards, DevCardType::MONOPOLY, MONOPOLY_CARDS);

    std::mt19937 generator(seed);
    std::shuffle(m_cards.begin(), m_cards.end(), generator);
}

DevCardDeck::DevCardDeck(std::vector<DevCardType> cardsInDrawOrder) : m_cards(std::move(cardsInDrawOrder))
{
}

std::optional<DevCardType> DevCardDeck::Draw()
{
    if (m_nextIndex >= m_cards.size())
        return std::nullopt;
    return m_cards[m_nextIndex++];
}

int DevCardDeck::Remaining() const
{
    return static_cast<int>(m_cards.size() - m_nextIndex);
}
} // namespace CatanGame
