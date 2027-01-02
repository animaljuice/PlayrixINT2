#include "game.h"

#include "view/hud.h"

#include "imgui.h"

#include <algorithm>
#include <random>
#include <utility>

namespace
{

// The first frame after the window was minimized lasts as long as the whole pause.
constexpr float kMaxFrameTime = 0.05f;

constexpr float kFontSize = 24.0f;

} // namespace

GameSession Game::CreateSession()
{
    LevelConfig config;
    config.seed = std::random_device{}();
    return GameSession(config);
}

void Game::Init()
{
    ImGuiIO& io = ImGui::GetIO();
    // The main window always fills the viewport, so there is no layout to remember between runs.
    io.IniFilename = nullptr;
    // The default bitmap font is blurry at this size.
    io.Fonts->AddFontDefaultVector();

    // main.cpp has already scaled the default sizes, so the new ones need the same factor.
    ImGuiStyle& style = ImGui::GetStyle();
    const float scale = style.FontScaleDpi;
    style.FontSizeBase = kFontSize;
    style.FramePadding = ImVec2(12.0f * scale, 5.0f * scale);
    style.FrameRounding = 6.0f * scale;
    style.Colors[ImGuiCol_PopupBg].w = 1.0f;
    style.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.55f);
}

void Game::Update(float dt)
{
    m_boardView.Update(std::min(dt, kMaxFrameTime));
    if (m_boardView.IsAnimating())
        return;
    if (auto step = m_session.Advance())
        m_boardView.Play(std::move(*step));
}

void Game::Draw()
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::Begin("Match3", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground
            | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    const bool restartFromHud = DrawHud(m_session);
    if (const auto swap = m_boardView.Draw(m_session.GetBoard(), m_session.IsWaitingForMove()))
        m_session.RequestSwap(swap->a, swap->b);
    const bool restartFromResult = DrawResult(m_session);
    ImGui::End();

    if (restartFromHud || restartFromResult)
        Restart();
}

void Game::Restart()
{
    m_session = CreateSession();
    m_boardView = BoardView{}; // drops the running animation and the selection
}

void Game::Shutdown()
{
}
