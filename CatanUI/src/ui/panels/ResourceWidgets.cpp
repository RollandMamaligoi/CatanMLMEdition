#include "ui/panels/ResourceWidgets.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Labels.h"
#include "ui/Palette.h"

#include <imgui.h>

namespace catan::ui
{

namespace
{

constexpr float kNameColumnWidth = 6.0f;

} // namespace

void DrawResourceCounters(const char* id, ResourceCounts& counts, const ResourceCounts& limits)
{
    ImGui::PushID(id);
    const float nameWidth = ImGui::GetFontSize() * kNameColumnWidth;
    for (int index = 0; index < kResourceCount; ++index)
    {
        const auto resource = static_cast<Resource>(index);
        int& count = counts[static_cast<std::size_t>(index)];
        const int limit = limits[static_cast<std::size_t>(index)];
        ImGui::PushID(index);

        DrawColorChip(palette::ForResource(resource), ImGui::GetFontSize() * 0.8f);
        ImGui::SameLine();
        const float nameStart = ImGui::GetCursorPosX();
        ImGui::TextUnformatted(labels::ForResource(resource));
        ImGui::SameLine(nameStart + nameWidth);

        ImGui::BeginDisabled(count <= 0);
        if (ImGui::Button("-", ImVec2(ImGui::GetFrameHeight(), 0.0f)))
        {
            --count;
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::Text("%2d", count);
        ImGui::SameLine();
        ImGui::BeginDisabled(count >= limit);
        if (ImGui::Button("+", ImVec2(ImGui::GetFrameHeight(), 0.0f)))
        {
            ++count;
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::TextDisabled("/ %d", limit);

        ImGui::PopID();
    }
    ImGui::PopID();
}

void DrawResourceSelector(const char* id, Resource& selected)
{
    ImGui::PushID(id);
    for (int index = 0; index < kResourceCount; ++index)
    {
        const auto resource = static_cast<Resource>(index);
        const Color color = palette::ForResource(resource);
        const bool isSelected = resource == selected;
        if (index > 0)
        {
            ImGui::SameLine();
        }
        ImGui::PushStyleColor(ImGuiCol_Button, ToImVec4(isSelected ? color : color.Scaled(0.55f)));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ToImVec4(color.Scaled(1.1f)));
        ImGui::PushStyleColor(ImGuiCol_Text, ToImVec4(palette::TextOn(isSelected ? color : color.Scaled(0.55f))));
        if (ImGui::Button(labels::ForResource(resource)))
        {
            selected = resource;
        }
        ImGui::PopStyleColor(3);
    }
    ImGui::PopID();
}

} // namespace catan::ui
