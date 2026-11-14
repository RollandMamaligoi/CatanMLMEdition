#pragma once

#include "api/IDice.h"

#include <gmock/gmock.h>

namespace CatanGame
{

class MockDice : public IDice
{
  public:
    MOCK_METHOD(DiceRoll, Roll, (), (override));
};

} // namespace catan
