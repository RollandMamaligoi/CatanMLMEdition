#pragma once

#include "structs/DiceRoll.h"

namespace CatanGame {

// Abstracted so tests can inject a MockDice with fixed values.
class IDice {
  public:
    virtual ~IDice() = default;
    virtual DiceRoll Roll() = 0;
};

} // namespace catan
