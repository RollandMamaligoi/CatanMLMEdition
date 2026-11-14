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
        INVALID_PLAYER
    };

    constexpr std::string_view ToString(ActionResult actionResult) {
        switch (actionResult) {
            case ActionResult::OK:                      return "OK";
            case ActionResult::WRONG_PHASE:             return "WRONG_PHASE";
            case ActionResult::NOT_YOUR_TURN:           return "NOT_YOUR_TURN";
            case ActionResult::NOT_ENOUGH_RESOURCES:    return "NOT_ENOUGH_RESOURCES";
            case ActionResult::INVALID_POSITION:        return "INVALID_POSITION";
            case ActionResult::NOT_IMPLEMENTED:         return "NOT_IMPLEMENTED";
            case ActionResult::TRADE_NOT_FOUND:         return "TRADE_NOT_FOUND";
            case ActionResult::TRADE_NOT_FOR_YOU:       return "TRADE_NOT_FOR_YOU";
            case ActionResult::TRADE_ALREADY_PENDING:   return "TRADE_ALREADY_PENDING";
            case ActionResult::INVALID_PLAYER:          return "INVALID_PLAYER";
        }
        return "UNKNOWN";
    }
}
