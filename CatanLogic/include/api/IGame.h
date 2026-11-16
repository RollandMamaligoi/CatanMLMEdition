#pragma once
#include "structs/ResourceBundle.h"
#include "IBoard.h"
#include "enums/ActionResult.h"
#include "observers/IGameObserver.h"
#include "structs/EdgeId.h"
#include "structs/HexId.h"
#include "structs/TradeOffer.h"
#include "structs/VertexId.h"
#include "enums/DevCardType.h"
#include "enums/ResourceType.h"
#include <optional>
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
        virtual ActionResult BuildRoad(PlayerId player, const EdgeId& edge) = 0;
        virtual ActionResult BuildSettlement(PlayerId player, const VertexId& vertex) = 0;
        virtual ActionResult BuildCity(PlayerId player, const VertexId& vertex) = 0;
        virtual ActionResult MoveRobber(PlayerId player, const HexId& hex) = 0;
        virtual ActionResult StealFrom(PlayerId stealer, PlayerId from) = 0;
        virtual ActionResult DiscardCards(PlayerId player, const ResourceBundle& cards) = 0;

        virtual ActionResult BuyDevCard(PlayerId player) = 0;
        virtual ActionResult PlayKnight(PlayerId player) = 0;
        virtual ActionResult PlayRoadBuilding(PlayerId player) = 0;
        virtual ActionResult PlayYearOfPlenty(PlayerId player, ResourceType first, ResourceType second) = 0;
        virtual ActionResult PlayMonopoly(PlayerId player, ResourceType resource) = 0;
        virtual ActionResult TradeWithBank(PlayerId player) = 0;
        virtual ActionResult ProposeTrade(PlayerId player, const TradeOffer& offer) = 0;
        virtual ActionResult AcceptTrade(PlayerId player) = 0;
        virtual ActionResult RejectTrade(PlayerId player) = 0;

        virtual GamePhase GetPhase() = 0;
        virtual PlayerId GetCurrentPlayer() = 0;
        virtual std::optional<DiceRoll> GetLastRoll() = 0;

        virtual std::vector<PlayerId> GetStealCandidates(const HexId& hex) const = 0;

        // get player list and names,
        // get a player's resources
        // get visible victory points
        // get a player's dev cards
        virtual const IBoard& GetBoard() const = 0;
    };
}
