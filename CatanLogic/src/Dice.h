#pragma once

#include "api/IDice.h"

#include <cstdint>
#include <random>

namespace CatanGame
{

class Dice : public IDice
{
  public:
    explicit Dice(std::uint32_t seed);

    DiceRoll Roll() override;

  private:
    std::mt19937 m_engine;
    std::uniform_int_distribution<int> m_die{1, 6};
};

} // namespace catan
