#include "game.h"

#include "imgui.h"

void Game::Init()
{
}

void Game::Update(float /*dt*/)
{
}

void Game::Draw()
{
    ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(400, 200), ImGuiCond_FirstUseEver);
    ImGui::Begin("Match3");
    ImGui::TextUnformatted("Environment is ready. Start here: src/game.cpp");
    ImGui::Text("%.1f FPS", ImGui::GetIO().Framerate);
    ImGui::Checkbox("Show ImGui demo", &m_showDemoWindow);
    ImGui::End();

    if (m_showDemoWindow)
        ImGui::ShowDemoWindow(&m_showDemoWindow);
}

void Game::Shutdown()
{
}
