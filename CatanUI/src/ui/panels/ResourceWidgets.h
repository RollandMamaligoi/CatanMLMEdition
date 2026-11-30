#pragma once

#include "game/GameSnapshot.h"

namespace catan::ui
{

void DrawResourceCounters(const char* id, ResourceCounts& counts, const ResourceCounts& limits);
void DrawResourceSelector(const char* id, Resource& selected);

} // namespace catan::ui
