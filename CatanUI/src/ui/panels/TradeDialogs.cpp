#include "ui/panels/TradeDialogs.h"

#include "ui/ImGuiHelpers.h"
#include "ui/Labels.h"
#include "ui/Palette.h"
#include "ui/panels/ResourceWidgets.h"

#include <imgui.h>

#include <format>

namespace catan::ui
{

namespace
{

constexpr int kMaxAskedPerResource = 10;
constexpr ResourceCounts kAskLimits{kMaxAskedPerResource, kMaxAskedPerResource, kMaxAskedPerResource,
                                    kMaxAskedPerResource, kMaxAskedPerResource};

} // namespace

void TradeDialog::Reset()
{
    m_request = {};
}

DialogAnswer TradeDialog::Draw(const PlayerSnapshot& player, const UiFonts& fonts)
{
    DrawPanelTitle(fonts.bold, std::format("{} trades", player.name).c_str());
    if (ImGui::BeginTabBar("##TradeKind"))
    {
        if (ImGui::BeginTabItem("Bank"))
        {
            m_request.isWithBank = true;
            DrawBankTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Players"))
        {
            m_request.isWithBank = false;
            DrawPlayersTab(player);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::Separator();
    const bool isOfferEmpty =
        !m_request.isWithBank && (TotalOf(m_request.given) == 0 || TotalOf(m_request.asked) == 0);
    const bool isSameResource = m_request.isWithBank && m_request.bankGive == m_request.bankReceive;
    DialogAnswer answer = DialogAnswer::None;
    ImGui::BeginDisabled(isOfferEmpty || isSameResource);
    if (ImGui::Button(m_request.isWithBank ? "Trade with bank" : "Offer to players"))
    {
        answer = DialogAnswer::Confirmed;
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Close"))
    {
        answer = DialogAnswer::Cancelled;
    }
    return answer;
}

const TradeRequest& TradeDialog::GetRequest() const
{
    return m_request;
}

void TradeDialog::DrawBankTab()
{
    ImGui::TextUnformatted("Give (4:1, or less with a harbor):");
    DrawResourceSelector("##BankGive", m_request.bankGive);
    ImGui::TextUnformatted("Receive one:");
    DrawResourceSelector("##BankReceive", m_request.bankReceive);
}

void TradeDialog::DrawPlayersTab(const PlayerSnapshot& player)
{
    ImGui::TextUnformatted("You give:");
    DrawResourceCounters("##Given", m_request.given, player.resources);
    ImGui::Spacing();
    ImGui::TextUnformatted("You ask for:");
    DrawResourceCounters("##Asked", m_request.asked, kAskLimits);
}

std::optional<bool> TradeAnswerDialog::Draw(const TradeSnapshot& trade, int answeringPlayer,
                                            const GameSnapshot& snapshot, const UiFonts& fonts) const
{
    const PlayerSnapshot& proposer = snapshot.players.at(static_cast<std::size_t>(trade.proposerIndex));
    const PlayerSnapshot& answerer = snapshot.players.at(static_cast<std::size_t>(answeringPlayer));

    DrawPanelTitle(fonts.bold, std::format("{}, answer {}'s offer", answerer.name, proposer.name).c_str());
    ImGui::Text("%s gives: %s", proposer.name.c_str(), labels::ForResourceCounts(trade.given).c_str());
    ImGui::Text("%s asks for: %s", proposer.name.c_str(), labels::ForResourceCounts(trade.asked).c_str());
    ImGui::TextDisabled("Your cards: %s", labels::ForResourceCounts(answerer.resources).c_str());
    ImGui::Spacing();

    std::optional<bool> accepts;
    if (ImGui::Button("Accept"))
    {
        accepts = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Reject"))
    {
        accepts = false;
    }
    return accepts;
}

} // namespace catan::ui
