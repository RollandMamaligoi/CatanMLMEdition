#include "ui/ImGuiHelpers.h"

#include <cfloat>

namespace catan::ui
{

ScopedPanel::ScopedPanel(const char* id, const Rect& area, ImGuiWindowFlags extraFlags)
{
    constexpr ImGuiWindowFlags kFixedPanelFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                                  ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                                  ImGuiWindowFlags_NoSavedSettings;
    ImGui::SetNextWindowPos(ToImVec2(area.Min()));
    ImGui::SetNextWindowSize(ToImVec2(area.Size()));
    ImGui::Begin(id, nullptr, kFixedPanelFlags | extraFlags);
}

ScopedPanel::~ScopedPanel()
{
    ImGui::End();
}

ScopedFont::ScopedFont(ImFont* font, float sizeFactor)
{
    ImGui::PushFont(font, ImGui::GetStyle().FontSizeBase * sizeFactor);
}

ScopedFont::~ScopedFont()
{
    ImGui::PopFont();
}

void DrawCenteredText(ImDrawList& drawList, ImFont* font, float fontSize, Vec2 center, Color color, const char* text)
{
    const ImVec2 size = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text);
    drawList.AddText(font, fontSize, ImVec2(center.x - size.x * 0.5f, center.y - size.y * 0.5f), ToImU32(color),
                     text);
}

void DrawPanelTitle(ImFont* boldFont, const char* title)
{
    {
        const ScopedFont font(boldFont, 1.15f);
        ImGui::TextUnformatted(title);
    }
    ImGui::Separator();
    ImGui::Spacing();
}

void DrawColorChip(Color color, float size)
{
    const ImVec2 topLeft = ImGui::GetCursorScreenPos();
    const float offsetY = (ImGui::GetTextLineHeight() - size) * 0.5f;
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(topLeft.x, topLeft.y + offsetY),
                                              ImVec2(topLeft.x + size, topLeft.y + offsetY + size), ToImU32(color),
                                              size * 0.25f);
    ImGui::Dummy(ImVec2(size, ImGui::GetTextLineHeight()));
}

void PrepareCenteredModal()
{
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
}

} // namespace catan::ui
