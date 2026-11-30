#pragma once
#include <compare>
//USE THIS INSTEAD OF DECLARING A playerId FIELD IN PLAYER CLASS
//Identifies a player, used everywhere a player is referenced;
namespace CatanGame{

struct PlayerId {
    int id;
    auto operator<=>(const PlayerId &) const = default;
    //supraincarca operatori == != < <= > >=
};

}
