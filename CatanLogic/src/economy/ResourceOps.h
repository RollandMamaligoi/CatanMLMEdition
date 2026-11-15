#pragma once
#include "api/enums/ResourceType.h"
#include "api/structs/ResourceBundle.h"

// The only place that does arithmetic on resource bundles, so Bank, Player and the trade code
// never repeat the "one line per resource" logic.
namespace CatanGame::ResourceOps
{
int Get(const ResourceBundle& bundle, ResourceType type);

// A bundle holding `amount` cards of a single resource type.
ResourceBundle Single(ResourceType type, int amount = 1);

ResourceBundle Add(const ResourceBundle& first, const ResourceBundle& second);

// Precondition: Contains(first, second). Otherwise some amounts of the result are negative.
ResourceBundle Subtract(const ResourceBundle& first, const ResourceBundle& second);

// True if `have` covers every resource of `need`.
bool Contains(const ResourceBundle& have, const ResourceBundle& need);

int Total(const ResourceBundle& bundle);
bool IsEmpty(const ResourceBundle& bundle);
bool HasNegative(const ResourceBundle& bundle);
} // namespace CatanGame::ResourceOps
