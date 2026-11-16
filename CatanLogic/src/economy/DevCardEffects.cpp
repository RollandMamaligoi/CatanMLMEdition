#include "economy/DevCardEffects.h"

#include "economy/ResourceOps.h"

#include <algorithm>

namespace CatanGame::DevCardEffects
{
bool ApplyYearOfPlenty(Player& player, Bank& bank, ResourceType first, ResourceType second)
{
    const ResourceBundle requested = ResourceOps::Add(ResourceOps::Single(first), ResourceOps::Single(second));
    if (!bank.Withdraw(requested))
        return false;
    player.AddResources(requested);
    return true;
}

int ApplyMonopoly(std::span<Player> players, PlayerId beneficiary, ResourceType type)
{
    const auto receiver =
        std::ranges::find_if(players, [&](const Player& player) { return player.Id() == beneficiary; });
    if (receiver == players.end())
        return 0;

    int cardsTaken = 0;
    for (Player& other : players)
    {
        if (other.Id() == beneficiary)
            continue;
        const int cards = ResourceOps::Get(other.Hand(), type);
        if (cards > 0 && other.RemoveResources(ResourceOps::Single(type, cards)))
            cardsTaken += cards;
    }
    receiver->AddResources(ResourceOps::Single(type, cardsTaken));
    return cardsTaken;
}

ActionResult ApplyRoadBuilding(Player& player, Board& board, EdgeId first, std::optional<EdgeId> second)
{
    const int roadsLeft = player.RoadsLeft();
    const int roadsToPlace = second ? 2 : 1;
    if (roadsLeft < roadsToPlace)
        return ActionResult::NO_PIECES_LEFT;
    if (roadsLeft >= 2 && !second)
        return ActionResult::INVALID_POSITION;

    // Try both roads on a copy first, so a bad second road leaves the real board untouched.
    Board trial = board;
    if (const ActionResult result = trial.PlaceRoad(player.Id(), first); result != ActionResult::OK)
        return result;
    if (second)
        if (const ActionResult result = trial.PlaceRoad(player.Id(), *second); result != ActionResult::OK)
            return result;

    board.PlaceRoad(player.Id(), first);
    player.TakeRoad();
    if (second)
    {
        board.PlaceRoad(player.Id(), *second);
        player.TakeRoad();
    }
    return ActionResult::OK;
}
} // namespace CatanGame::DevCardEffects
