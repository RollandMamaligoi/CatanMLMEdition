#pragma once
#include <string_view>
namespace CatanGame {
    enum class ActionResult {
        OK,
        WRONG_PHASE,
        NOT_YOUR_TURN,
        NOT_ENOUGH_RESOURCES,
        INVALID_POSITION,
        NOT_IMPLEMENTED,
        TRADE_NOT_FOUND,
        TRADE_NOT_FOR_YOU,
        TRADE_ALREADY_PENDING,
        INVALID_PLAYER,
        POSITION_OCCUPIED,
        TOO_CLOSE_TO_SETTLEMENT,
        NOT_CONNECTED,
        NO_SETTLEMENT_TO_UPGRADE,
        NO_PIECES_LEFT,
        ROBBER_ALREADY_THERE,
        ROAD_EXPECTED,
        SETTLEMENT_EXPECTED,
        CARD_NOT_PLAYABLE,
        NO_DEV_CARDS_LEFT,
        BANK_CANNOT_PAY,
        INVALID_DISCARD,
        INVALID_TRADE
    };

    constexpr std::string_view ToString(ActionResult actionResult) {
        switch (actionResult) {
            case ActionResult::OK:                         return "OK";
            case ActionResult::WRONG_PHASE:                return "WRONG_PHASE";
            case ActionResult::NOT_YOUR_TURN:              return "NOT_YOUR_TURN";
            case ActionResult::NOT_ENOUGH_RESOURCES:       return "NOT_ENOUGH_RESOURCES";
            case ActionResult::INVALID_POSITION:           return "INVALID_POSITION";
            case ActionResult::NOT_IMPLEMENTED:            return "NOT_IMPLEMENTED";
            case ActionResult::TRADE_NOT_FOUND:            return "TRADE_NOT_FOUND";
            case ActionResult::TRADE_NOT_FOR_YOU:          return "TRADE_NOT_FOR_YOU";
            case ActionResult::TRADE_ALREADY_PENDING:      return "TRADE_ALREADY_PENDING";
            case ActionResult::INVALID_PLAYER:             return "INVALID_PLAYER";
            case ActionResult::POSITION_OCCUPIED:          return "POSITION_OCCUPIED";
            case ActionResult::TOO_CLOSE_TO_SETTLEMENT:    return "TOO_CLOSE_TO_SETTLEMENT";
            case ActionResult::NOT_CONNECTED:              return "NOT_CONNECTED";
            case ActionResult::NO_SETTLEMENT_TO_UPGRADE:   return "NO_SETTLEMENT_TO_UPGRADE";
            case ActionResult::NO_PIECES_LEFT:             return "NO_PIECES_LEFT";
            case ActionResult::ROBBER_ALREADY_THERE:       return "ROBBER_ALREADY_THERE";
            case ActionResult::ROAD_EXPECTED:              return "ROAD_EXPECTED";
            case ActionResult::SETTLEMENT_EXPECTED:        return "SETTLEMENT_EXPECTED";
            case ActionResult::CARD_NOT_PLAYABLE:          return "CARD_NOT_PLAYABLE";
            case ActionResult::NO_DEV_CARDS_LEFT:          return "NO_DEV_CARDS_LEFT";
            case ActionResult::BANK_CANNOT_PAY:            return "BANK_CANNOT_PAY";
            case ActionResult::INVALID_DISCARD:            return "INVALID_DISCARD";
            case ActionResult::INVALID_TRADE:              return "INVALID_TRADE";
        }
        return "UNKNOWN";
    }
}
