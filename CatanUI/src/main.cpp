// Placeholder until the team picks a graphics framework.
// CatanUI may include only "api/..." headers; anything from CatanLogic/src will not compile here.
#include "api/IDice.h"

#include <iostream>

int main()
{
    CatanGame::DiceRoll roll{3, 4};
    std::cout << "CatanUI placeholder. Example roll total: " << roll.Total() << '\n';
    return 0;
}
