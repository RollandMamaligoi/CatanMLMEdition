#pragma once

#include <string_view>

namespace CatanGame {
    enum class GamePhase {
        SETUP,
        ROLL_DICE,
        MAIN,
        DISCARD_CARDS,
        MOVE_ROBBER,
        STEAL,
        FINISHED
    };

    constexpr std::string_view ToString(GamePhase phase) {
        switch (phase) {
            case GamePhase::SETUP:          return "SETUP";
            case GamePhase::ROLL_DICE:      return "ROLL_DICE";
            case GamePhase::MAIN:           return "MAIN";
            case GamePhase::MOVE_ROBBER:    return "MOVE_ROBBER";
            case GamePhase::DISCARD_CARDS:  return "DISCARD_CARDS";
            case GamePhase::FINISHED:       return "FINISHED";
            case GamePhase::STEAL:          return "STEAL";
        }
        return "UNKNOWN";
    }
}
