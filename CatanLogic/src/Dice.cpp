#include "Dice.h"

namespace CatanGame
{

Dice::Dice(std::uint32_t seed) : m_engine(seed)
{
}

DiceRoll Dice::Roll()
{
    const int first = m_die(m_engine);
    const int second = m_die(m_engine);
    return {first, second};
}

} // namespace catan
