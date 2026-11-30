#include "economy/RandomSource.h"

namespace CatanGame
{
SeededRandomSource::SeededRandomSource(std::uint32_t seed) : m_engine(seed)
{
}

int SeededRandomSource::NextInt(int bound)
{
    return std::uniform_int_distribution<int>(0, bound - 1)(m_engine);
}
} // namespace CatanGame
