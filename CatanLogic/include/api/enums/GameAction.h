#pragma once
#include <string_view>

namespace CatanGame {
    enum class GameAction {
        ROLL_DICE,
        BUILD_ROAD,
        BUILD_SETTLEMENT,
        BUILD_CITY,
        BUY_DEV_CARD,
        PLAY_KNIGHT,
        PLAY_ROAD_BUILDING,
        PLAY_YEAR_OF_PLENTY,
        PLAY_MONOPOLY,
        TRADE,
        MOVE_ROBBER,
        END_TURN
    };

    constexpr std::string_view ToString(GameAction action) {
        switch (action) {
            case GameAction::ROLL_DICE:           return "ROLL_DICE";
            case GameAction::BUILD_ROAD:          return "BUILD_ROAD";
            case GameAction::BUILD_SETTLEMENT:    return "BUILD_SETTLEMENT";
            case GameAction::BUILD_CITY:          return "BUILD_CITY";
            case GameAction::BUY_DEV_CARD:        return "BUY_DEV_CARD";
            case GameAction::PLAY_KNIGHT:         return "PLAY_KNIGHT";
            case GameAction::PLAY_ROAD_BUILDING:  return "PLAY_ROAD_BUILDING";
            case GameAction::PLAY_YEAR_OF_PLENTY: return "PLAY_YEAR_OF_PLENTY";
            case GameAction::PLAY_MONOPOLY:       return "PLAY_MONOPOLY";
            case GameAction::TRADE:               return "TRADE";
            case GameAction::MOVE_ROBBER:         return "MOVE_ROBBER";
            case GameAction::END_TURN:            return "END_TURN";
        }
        return "UNKNOWN";
    }
}
