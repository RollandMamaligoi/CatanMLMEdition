#include "ui/ScreenLayout.h"

#include <algorithm>

namespace catan::ui
{

ScreenLayout ComputeScreenLayout(Vec2 windowSize, float uiScale)
{
    const float gap = 8.0f * uiScale;
    const float topBarHeight = 76.0f * uiScale;
    const float playersWidth = std::clamp(windowSize.x * 0.18f, 220.0f * uiScale, 320.0f * uiScale);
    const float rightWidth = std::clamp(windowSize.x * 0.22f, 270.0f * uiScale, 380.0f * uiScale);
    const float handHeight = std::clamp(windowSize.y * 0.2f, 165.0f * uiScale, 230.0f * uiScale);

    const float contentTop = gap + topBarHeight + gap;
    const float contentHeight = std::max(0.0f, windowSize.y - contentTop - gap);
    const float actionsHeight = std::min(contentHeight * 0.64f, 470.0f * uiScale);
    const float centerLeft = gap + playersWidth + gap;
    const float rightLeft = windowSize.x - gap - rightWidth;
    const float centerWidth = std::max(0.0f, rightLeft - gap - centerLeft);
    const float handTop = windowSize.y - gap - handHeight;

    ScreenLayout layout;
    layout.topBar = {gap, gap, std::max(0.0f, windowSize.x - 2.0f * gap), topBarHeight};
    layout.playersPanel = {gap, contentTop, playersWidth, contentHeight};
    layout.actionsPanel = {rightLeft, contentTop, rightWidth, actionsHeight};
    layout.eventLogPanel = {rightLeft, contentTop + actionsHeight + gap, rightWidth,
                            std::max(0.0f, contentHeight - actionsHeight - gap)};
    layout.handPanel = {centerLeft, handTop, centerWidth, handHeight};
    layout.board = {centerLeft, contentTop, centerWidth, std::max(0.0f, handTop - gap - contentTop)};
    return layout;
}

} // namespace catan::ui
