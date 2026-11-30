#pragma once
#include "api/enums/ResourceType.h"
#include "api/structs/ResourceBundle.h"

namespace CatanGame
{
// The supply: the face-up stacks of resource cards (19 of each resource at the start).
class Bank
{
  public:
    static constexpr int INITIAL_STOCK_PER_RESOURCE = 19;

    Bank();

    int Available(ResourceType type) const;
    const ResourceBundle& Stock() const;

    // True if the supply holds every card of `amount`. A bundle with a negative amount is never payable.
    bool CanPay(const ResourceBundle& amount) const;

    // Takes the cards out of the supply. Returns false and changes nothing if the supply cannot cover
    // them (partial withdrawals never happen), or if `amount` has a negative entry.
    bool Withdraw(const ResourceBundle& amount);

    // Puts cards back into the supply. Returns false and changes nothing if `amount` has a negative entry.
    bool Deposit(const ResourceBundle& amount);

  private:
    ResourceBundle m_stock;
};
} // namespace CatanGame
