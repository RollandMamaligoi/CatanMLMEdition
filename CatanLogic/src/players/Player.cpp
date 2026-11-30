#include "players/Player.h"

#include "economy/ResourceOps.h"

namespace CatanGame
{
namespace
{
int CountOf(const std::map<DevCardType, int>& cards, DevCardType type)
{
    const auto found = cards.find(type);
    return found == cards.end() ? 0 : found->second;
}
} // namespace

Player::Player(PlayerId id) : m_id(id)
{
}

PlayerId Player::Id() const
{
    return m_id;
}

#pragma region Resource cards
const ResourceBundle& Player::Hand() const
{
    return m_hand;
}

int Player::HandSize() const
{
    return ResourceOps::Total(m_hand);
}

bool Player::CanAfford(const ResourceBundle& cost) const
{
    return !ResourceOps::HasNegative(cost) && ResourceOps::Contains(m_hand, cost);
}

bool Player::AddResources(const ResourceBundle& cards)
{
    if (ResourceOps::HasNegative(cards))
        return false;
    m_hand = ResourceOps::Add(m_hand, cards);
    return true;
}

bool Player::RemoveResources(const ResourceBundle& cards)
{
    if (!CanAfford(cards))
        return false;
    m_hand = ResourceOps::Subtract(m_hand, cards);
    return true;
}

bool Player::Pay(Bank& bank, const ResourceBundle& cost)
{
    if (!CanAfford(cost))
        return false;
    RemoveResources(cost);
    bank.Deposit(cost);
    return true;
}

#pragma endregion

#pragma region Pieces
int Player::RoadsLeft() const
{
    return m_roadsLeft;
}

int Player::SettlementsLeft() const
{
    return m_settlementsLeft;
}

int Player::CitiesLeft() const
{
    return m_citiesLeft;
}

bool Player::TakeRoad()
{
    if (m_roadsLeft == 0)
        return false;
    --m_roadsLeft;
    return true;
}

bool Player::TakeSettlement()
{
    if (m_settlementsLeft == 0)
        return false;
    --m_settlementsLeft;
    return true;
}

bool Player::UpgradeToCity()
{
    const bool hasSettlementOnBoard = m_settlementsLeft < SETTLEMENTS_PER_PLAYER;
    if (m_citiesLeft == 0 || !hasSettlementOnBoard)
        return false;
    --m_citiesLeft;
    ++m_settlementsLeft;
    return true;
}

int Player::BuildingVictoryPoints() const
{
    const int settlementsOnBoard = SETTLEMENTS_PER_PLAYER - m_settlementsLeft;
    const int citiesOnBoard = CITIES_PER_PLAYER - m_citiesLeft;
    return settlementsOnBoard + 2 * citiesOnBoard;
}

#pragma endregion

#pragma region Development cards
void Player::AddDevCard(DevCardType type)
{
    ++m_devCards[type];
    ++m_devCardsBoughtThisTurn[type];
}

int Player::DevCardCount(DevCardType type) const
{
    return CountOf(m_devCards, type);
}

bool Player::CanPlayDevCard(DevCardType type) const
{
    if (type == DevCardType::VICTORY_POINT || m_playedDevCardThisTurn)
        return false;
    const int playableCards = CountOf(m_devCards, type) - CountOf(m_devCardsBoughtThisTurn, type);
    return playableCards > 0;
}

bool Player::PlayDevCard(DevCardType type)
{
    if (!CanPlayDevCard(type))
        return false;
    --m_devCards[type];
    m_playedDevCardThisTurn = true;
    if (type == DevCardType::KNIGHT)
        ++m_knightsPlayed;
    return true;
}

int Player::KnightsPlayed() const
{
    return m_knightsPlayed;
}

void Player::StartTurn()
{
    m_devCardsBoughtThisTurn.clear();
    m_playedDevCardThisTurn = false;
}
#pragma endregion
} // namespace CatanGame
