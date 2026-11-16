#pragma once

#include "core/Vec2.h"

namespace catan::ui
{

struct ScreenLayout
{
    Rect topBar;
    Rect playersPanel;
    Rect board;
    Rect handPanel;
    Rect actionsPanel;
    Rect eventLogPanel;
};

ScreenLayout ComputeScreenLayout(Vec2 windowSize, float uiScale);

} // namespace catan::ui
