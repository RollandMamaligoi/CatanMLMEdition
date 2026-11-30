#include "ui/panels/HandPanel.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Labels.h"
#include "ui/Palette.h"

#include <algorithm>
#include <format>
#include <string>

namespace catan::ui
{

namespace
{

constexpr float kCardAspectRatio = 0.7f;
constexpr int kDevelopmentCardSlots = 1;
constexpr int kCardSlotCount = kResourceCount + kDevelopmentCardSlots;
constexpr Color kDevelopmentCard{92, 70, 140};

std::string GetHandTitle(const GameSnapshot& snapshot, bool isHidden)
{
    if (!snapshot.HasStarted())
    {
        return "Cards";
    }
    if (isHidden)
    {
        return "Cards are hidden until the next player confirms";
    }
    return std::format("{}'s cards", snapshot.GetCurrentPlayer().name);
}

} // namespace

void HandPanel::Draw(const Rect& area, const GameSnapshot& snapshot, bool isHidden, const UiFonts& fonts) const
{
    const ScopedPanel panel("##Hand", area, ImGuiWindowFlags_NoScrollbar);
    DrawPanelTitle(fonts.bold, GetHandTitle(snapshot, isHidden).c_str());

    const bool showsCards = snapshot.HasStarted() && !isHidden;
    const Vec2 available = ToVec2(ImGui::GetContentRegionAvail());
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const float widthPerCard = (available.x - gap * static_cast<float>(kCardSlotCount - 1)) / kCardSlotCount;
    const float cardWidth = std::max(1.0f, std::min(widthPerCard, available.y * kCardAspectRatio));
    const Vec2 cardSize{cardWidth, cardWidth / kCardAspectRatio};
    Vec2 cursor = ToVec2(ImGui::GetCursorScreenPos());

    for (int index = 0; index < kResourceCount; ++index)
    {
        const auto resource = static_cast<Resource>(index);
        if (showsCards)
        {
            const int count = snapshot.GetCurrentPlayer().resources[static_cast<std::size_t>(index)];
            DrawCard(cursor, cardSize, palette::ForResource(resource), labels::ForResource(resource),
                     std::to_string(count).c_str(), fonts);
        }
        else
        {
            DrawCard(cursor, cardSize, palette::kCardBack, "", "?", fonts);
        }
        cursor.x += cardSize.x + gap;
    }
    if (showsCards)
    {
        const std::string count = std::to_string(snapshot.GetCurrentPlayer().GetTotalDevelopmentCards());
        DrawCard(cursor, cardSize, kDevelopmentCard, "Development", count.c_str(), fonts);
    }
    else
    {
        DrawCard(cursor, cardSize, palette::kCardBack, "", "?", fonts);
    }

    ImGui::Dummy(ToImVec2(available));
}

void HandPanel::DrawCard(Vec2 topLeft, Vec2 size, Color background, const char* title, const char* value,
                         const UiFonts& fonts)
{
    ImDrawList& drawList = *ImGui::GetWindowDrawList();
    const float rounding = size.x * 0.08f;
    const Color textColor = palette::TextOn(background);

    drawList.AddRectFilled(ToImVec2(topLeft), ToImVec2(topLeft + size), ToImU32(background), rounding);
    drawList.AddRect(ToImVec2(topLeft), ToImVec2(topLeft + size), ToImU32(background.Scaled(0.6f)), rounding, 0,
                     std::max(1.0f, size.x * 0.03f));
    DrawCenteredText(drawList, fonts.regular, size.x * 0.16f, topLeft + Vec2{size.x * 0.5f, size.y * 0.17f},
                     textColor, title);
    DrawCenteredText(drawList, fonts.bold, size.x * 0.45f, topLeft + Vec2{size.x * 0.5f, size.y * 0.58f}, textColor,
                     value);
}

} // namespace catan::ui
