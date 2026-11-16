#pragma once

#include "core/Color.h"
#include "core/Vec2.h"

#include <imgui.h>

namespace catan::ui
{

inline ImVec2 ToImVec2(Vec2 v)
{
    return {v.x, v.y};
}

inline Vec2 ToVec2(ImVec2 v)
{
    return {v.x, v.y};
}

inline ImU32 ToImU32(Color color)
{
    return IM_COL32(color.r, color.g, color.b, color.a);
}

inline ImVec4 ToImVec4(Color color)
{
    return ImGui::ColorConvertU32ToFloat4(ToImU32(color));
}

class ScopedPanel
{
  public:
    ScopedPanel(const char* id, const Rect& area, ImGuiWindowFlags extraFlags = 0);
    ~ScopedPanel();

    ScopedPanel(const ScopedPanel&) = delete;
    ScopedPanel& operator=(const ScopedPanel&) = delete;
};

class ScopedFont
{
  public:
    ScopedFont(ImFont* font, float sizeFactor = 1.0f);
    ~ScopedFont();

    ScopedFont(const ScopedFont&) = delete;
    ScopedFont& operator=(const ScopedFont&) = delete;
};

void DrawCenteredText(ImDrawList& drawList, ImFont* font, float fontSize, Vec2 center, Color color,
                      const char* text);

void DrawPanelTitle(ImFont* boldFont, const char* title);

void DrawColorChip(Color color, float size);

void PrepareCenteredModal();

} // namespace catan::ui
