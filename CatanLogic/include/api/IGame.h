#pragma once
#include "structs/ResourceBundle.h"
#include "IBoard.h"
#include "enums/ActionResult.h"
#include "observers/IGameObserver.h"
#include "structs/EdgeId.h"
#include "structs/Harbor.h"
#include "structs/HexId.h"
#include "structs/TradeOffer.h"
#include "structs/VertexId.h"
#include "enums/DevCardType.h"
#include "enums/GameAction.h"
#include "enums/ResourceType.h"
#include <optional>
#include <string>
#include <vector>

#include "IPlayer.h"

namespace CatanGame {
    class IGame {
    public:
        virtual ~IGame() = default;

        virtual void AddObserver(IGameObserver *observer) = 0;
        virtual void RemoveObserver(IGameObserver *observer) = 0;

        virtual ActionResult RollDice(PlayerId player) = 0;
        virtual ActionResult EndTurn(PlayerId player) = 0;
        virtual ActionResult MoveRobber(PlayerId player, const HexId& hex) = 0;
        virtual ActionResult StealFrom(PlayerId stealer, PlayerId from) = 0;
        virtual ActionResult DiscardCards(PlayerId player, const ResourceBundle& cards) = 0;

#pragma region Builds
        virtual ActionResult BuildRoad(PlayerId player, const EdgeId& edge) = 0;
        virtual ActionResult BuildSettlement(PlayerId player, const VertexId& vertex) = 0;
        virtual ActionResult BuildCity(PlayerId player, const VertexId& vertex) = 0;
#pragma endregion

#pragma region Cards
        virtual ActionResult BuyDevCard(PlayerId player) = 0;
        virtual ActionResult PlayKnight(PlayerId player) = 0;
        virtual ActionResult PlayRoadBuilding(PlayerId player, EdgeId first, std::optional<EdgeId> second) = 0;
        virtual ActionResult PlayYearOfPlenty(PlayerId player, ResourceType first, ResourceType second) = 0;
        virtual ActionResult PlayMonopoly(PlayerId player, ResourceType resource) = 0;
#pragma endregion

#pragma region Trades
        virtual ActionResult TradeWithBank(PlayerId player, ResourceType give, ResourceType receive) = 0;
        virtual ActionResult ProposeTrade(PlayerId player, const TradeOffer& offer) = 0;
        virtual ActionResult AcceptTrade(PlayerId player) = 0;
        virtual ActionResult RejectTrade(PlayerId player) = 0;
#pragma endregion

#pragma region Queries
        virtual GamePhase GetPhase() const = 0;
        virtual PlayerId GetCurrentPlayer() const = 0;
        virtual std::optional<DiceRoll> GetLastRoll() const = 0;
        virtual const IBoard& GetBoard() const = 0;
        // The queries taking a PlayerId throw std::out_of_range for an id that is not in the game.
        virtual std::vector<PlayerId> GetPlayers() const = 0;
        virtual std::string GetPlayerName(PlayerId player) const = 0;
        virtual const IPlayer& GetPlayer(PlayerId player) const = 0;
        virtual int GetVisiblePoints(PlayerId player) const = 0;
        virtual std::optional<PlayerId> GetLongestRoadHolder() const = 0;
        virtual std::optional<PlayerId> GetLargestArmyHolder() const = 0;
        virtual std::optional<PlayerId> GetWinner() const = 0;
        virtual std::vector<PlayerId> GetPlayersToDiscard() const = 0;
        virtual int GetCardsToDiscard(PlayerId player) const = 0;
        virtual std::vector<PlayerId> GetStealCandidates(const HexId& hex) const = 0;
        virtual std::optional<TradeOffer> GetPendingTrade() const = 0;
        virtual std::vector<PlayerId> GetPlayersWhoCanAnswerTrade() const = 0;

        virtual bool IsActionAvailable(PlayerId player, GameAction action) const = 0;
        // Where `player` may build or move the robber right now; empty when it is not their move.
        virtual std::vector<EdgeId> GetValidRoadEdges(PlayerId player) const = 0;
        virtual std::vector<VertexId> GetValidSettlementVertices(PlayerId player) const = 0;
        virtual std::vector<VertexId> GetValidCityVertices(PlayerId player) const = 0;
        virtual std::vector<HexId> GetValidRobberHexes(PlayerId player) const = 0;
        virtual std::vector<Harbor> GetHarbors() const = 0;
#pragma endregion
    };
}
