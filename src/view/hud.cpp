#include "view/hud.h"

#include "imgui.h"

#include <algorithm>
#include <cfloat>
#include <string>

namespace
{

constexpr ImU32 kScoreBarColor = IM_COL32(46, 134, 80, 255);
constexpr ImVec4 kWinColor{ 1.0f, 0.81f, 0.23f, 1.0f };
constexpr ImVec4 kLossColor{ 0.91f, 0.45f, 0.5f, 1.0f };

std::string ScoreText(const GameSession& session)
{
    return "Score: " + std::to_string(session.Score()) + " / " + std::to_string(session.Config().targetScore);
}

void CenteredText(const char* text)
{
    ImGui::SetCursorPosX((ImGui::GetWindowWidth() - ImGui::CalcTextSize(text).x) * 0.5f);
    ImGui::TextUnformatted(text);
}

// ImGui::ProgressBar moves its text along with the bar, so the text is drawn separately.
void DrawScoreBar(const GameSession& session, float width)
{
    const float progress = static_cast<float>(session.Score()) / static_cast<float>(session.Config().targetScore);
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, kScoreBarColor);
    ImGui::ProgressBar(std::min(progress, 1.0f), ImVec2(width, ImGui::GetFrameHeight()), "");
    ImGui::PopStyleColor();

    const std::string text = ScoreText(session);
    const ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    const ImVec2 position{ (min.x + max.x - textSize.x) * 0.5f, (min.y + max.y - textSize.y) * 0.5f };
    ImGui::GetWindowDrawList()->AddText(position, ImGui::GetColorU32(ImGuiCol_Text), text.c_str());
}

} // namespace

bool DrawHud(const GameSession& session)
{
    const ImGuiStyle& style = ImGui::GetStyle();

    // Sized for the largest number, so the bar does not move when the number gets shorter.
    const std::string widestMoves = "Moves: " + std::to_string(session.Config().moves);
    const float movesWidth = ImGui::CalcTextSize(widestMoves.c_str()).x + style.ItemSpacing.x;
    const float buttonWidth = ImGui::CalcTextSize("Restart").x + style.FramePadding.x * 2.0f;
    const float fixedWidth = movesWidth + buttonWidth + style.ItemSpacing.x;
    const float minBarWidth = ImGui::CalcTextSize(ScoreText(session).c_str()).x + style.FramePadding.x * 2.0f;

    // As wide as a square board that takes the rest of the window, but the texts must not overlap.
    const ImVec2 available = ImGui::GetContentRegionAvail();
    const float boardWidth = std::min(available.x, available.y - ImGui::GetFrameHeightWithSpacing());
    const float barWidth = std::max(boardWidth - fixedWidth, minBarWidth);
    const float width = fixedWidth + barWidth;
    const float left = ImGui::GetCursorPosX() + std::max((available.x - width) * 0.5f, 0.0f);

    ImGui::SetCursorPosX(left);
    ImGui::AlignTextToFramePadding();
    ImGui::Text("Moves: %d", session.MovesLeft());
    ImGui::SameLine(left + movesWidth);
    DrawScoreBar(session, barWidth);
    ImGui::SameLine(left + width - buttonWidth);
    return ImGui::Button("Restart");
}

bool DrawResult(const GameSession& session)
{
    constexpr const char* kPopup = "Result";
    if (session.Status() == GameStatus::Playing)
        return false;
    if (!ImGui::IsPopupOpen(kPopup))
        ImGui::OpenPopup(kPopup);

    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(ImGui::GetFontSize() * 15.0f, 0.0f));
    const float padding = ImGui::GetFontSize() * 0.8f;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(padding, padding));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, padding * 0.5f);
    const bool visible = ImGui::BeginPopupModal(kPopup, nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleVar(2);
    if (!visible)
        return false;

    const bool won = session.Status() == GameStatus::Won;
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.8f);
    ImGui::PushStyleColor(ImGuiCol_Text, won ? kWinColor : kLossColor);
    CenteredText(won ? "You win!" : "Out of moves");
    ImGui::PopStyleColor();
    ImGui::PopFont();
    CenteredText(ScoreText(session).c_str());
    ImGui::Spacing();

    // Default focus is not enough: ImGui ignores it while the player uses the mouse.
    ImGui::SetNextItemShortcut(ImGuiKey_Enter);
    const bool restart = ImGui::Button("Play again", ImVec2(-FLT_MIN, 0.0f));
    if (restart)
        ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
    return restart;
}
