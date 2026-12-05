#pragma once

#include "economy/RandomSource.h"

#include <gmock/gmock.h>

namespace CatanGame
{

class MockRandomSource : public IRandomSource
{
  public:
    MOCK_METHOD(int, NextInt, (int bound), (override));
};

} // namespace CatanGame
