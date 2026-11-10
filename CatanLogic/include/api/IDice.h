#pragma once

namespace catan
{

struct DiceRoll
{
    int first = 0;
    int second = 0;

    int Total() const
    {
        return first + second;
    }
};

// Abstracted so tests can inject a MockDice with fixed values.
class IDice
{
  public:
    virtual ~IDice() = default;
    virtual DiceRoll Roll() = 0;
};

} // namespace catan
