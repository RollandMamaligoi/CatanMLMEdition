#pragma once

namespace CatanGame {
    struct DiceRoll {
        int first = 0;
        int second = 0;

        int Total() const
        {
            return first + second;
        }
    };
}