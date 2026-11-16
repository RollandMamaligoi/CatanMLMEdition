#pragma once

namespace catan::ui
{

enum class PlayerIntent
{
    RollDice,
    BuildRoad,
    BuildSettlement,
    BuildCity,
    BuyDevelopmentCard,
    Trade,
    MoveRobber,
    EndTurn
};

enum class RejectionReason
{
    LogicNotConnected,
    NotAllowedNow,
    InvalidTarget,
    NotEnoughResources
};

} // namespace catan::ui
