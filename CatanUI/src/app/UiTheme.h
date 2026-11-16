#pragma once

#include "ui/UiFonts.h"

namespace catan::ui
{

inline constexpr float kBaseFontSize = 17.0f;

void ApplyUiTheme(ImGuiStyle& style);

UiFonts LoadUiFonts(ImFontAtlas& atlas);

} // namespace catan::ui
