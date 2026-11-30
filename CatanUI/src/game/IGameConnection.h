#pragma once

#include "game/GameSnapshot.h"
#include "game/IGameListener.h"
#include "game/PlayerIntent.h"

#include <optional>
#include <string>
#include <vector>

namespace catan::ui
{

class IGameConnection
{
  public:
    virtual ~IGameConnection() = default;

    virtual void AddListener(IGameListener* listener) = 0;
    virtual void RemoveListener(IGameListener* listener) = 0;

    virtual const GameSnapshot& GetSnapshot() const = 0;

    virtual void StartGame(const std::vector<std::string>& playerNames) = 0;
    virtual bool IsIntentAvailable(PlayerIntent intent) const = 0;
    virtual std::optional<std::vector<int>> GetValidTargets(PlayerIntent intent) const = 0;
    virtual void SendIntent(PlayerIntent intent, std::optional<int> targetId) = 0;

    virtual void PlayRoadBuilding(int firstEdgeId, std::optional<int> secondEdgeId) = 0;
    virtual void PlayYearOfPlenty(Resource first, Resource second) = 0;
    virtual void PlayMonopoly(Resource resource) = 0;
    virtual void DiscardCards(int playerIndex, const ResourceCounts& cards) = 0;
    virtual void StealFrom(int victimIndex) = 0;
    virtual void TradeWithBank(Resource give, Resource receive) = 0;
    virtual void ProposeTrade(const ResourceCounts& given, const ResourceCounts& asked) = 0;
    virtual void AnswerTrade(int playerIndex, bool accepts) = 0;
};

} // namespace catan::ui
