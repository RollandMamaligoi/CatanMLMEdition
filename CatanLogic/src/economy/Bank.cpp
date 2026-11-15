#include "Bank.h"

#include "ResourceOps.h"

namespace CatanGame
{
Bank::Bank()
    : m_stock{INITIAL_STOCK_PER_RESOURCE, INITIAL_STOCK_PER_RESOURCE, INITIAL_STOCK_PER_RESOURCE,
              INITIAL_STOCK_PER_RESOURCE, INITIAL_STOCK_PER_RESOURCE}
{
}

int Bank::Available(ResourceType type) const
{
    return ResourceOps::Get(m_stock, type);
}

const ResourceBundle& Bank::Stock() const
{
    return m_stock;
}

bool Bank::CanPay(const ResourceBundle& amount) const
{
    return !ResourceOps::HasNegative(amount) && ResourceOps::Contains(m_stock, amount);
}

bool Bank::Withdraw(const ResourceBundle& amount)
{
    if (!CanPay(amount))
        return false;

    m_stock = ResourceOps::Subtract(m_stock, amount);
    return true;
}

bool Bank::Deposit(const ResourceBundle& amount)
{
    if (ResourceOps::HasNegative(amount))
        return false;

    m_stock = ResourceOps::Add(m_stock, amount);
    return true;
}
} // namespace CatanGame
