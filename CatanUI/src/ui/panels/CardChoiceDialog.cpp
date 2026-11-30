#include "ui/panels/CardChoiceDialog.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Labels.h"
#include "ui/panels/ResourceWidgets.h"

#include <imgui.h>

namespace catan::ui
{

void CardChoiceDialog::Reset(PlayerIntent card)
{
    m_card = card;
    m_first = Resource::Brick;
    m_second = Resource::Brick;
}

PlayerIntent CardChoiceDialog::GetCard() const
{
    return m_card;
}

DialogAnswer CardChoiceDialog::Draw(const UiFonts& fonts)
{
    DrawPanelTitle(fonts.bold, labels::ForIntent(m_card));
    if (m_card == PlayerIntent::PlayYearOfPlenty)
    {
        ImGui::TextUnformatted("Take two resources from the bank:");
        DrawResourceSelector("##First", m_first);
        DrawResourceSelector("##Second", m_second);
    }
    else
    {
        ImGui::TextUnformatted("Every other player gives you all their cards of:");
        DrawResourceSelector("##Monopoly", m_first);
    }

    ImGui::Separator();
    DialogAnswer answer = DialogAnswer::None;
    if (ImGui::Button("Play card"))
    {
        answer = DialogAnswer::Confirmed;
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel"))
    {
        answer = DialogAnswer::Cancelled;
    }
    return answer;
}

Resource CardChoiceDialog::GetFirstResource() const
{
    return m_first;
}

Resource CardChoiceDialog::GetSecondResource() const
{
    return m_second;
}

} // namespace catan::ui
