#pragma once
#include <cstdint>
#include <random>

namespace CatanGame
{
// Where the economy code gets its random numbers from, so tests can decide what "random" gives.
class IRandomSource
{
  public:
    virtual ~IRandomSource() = default;

    // A number from 0 to bound - 1. Precondition: bound > 0.
    virtual int NextInt(int bound) = 0;
};

// The real thing: a seeded engine, so a game can be replayed from its seed.
class SeededRandomSource : public IRandomSource
{
  public:
    explicit SeededRandomSource(std::uint32_t seed);

    int NextInt(int bound) override;

  private:
    std::mt19937 m_engine;
};
} // namespace CatanGame
