#pragma once

#include "core/session.h"
#include "view/board_view.h"

// Entry point for the candidate's code.
// main.cpp owns the window / DX11 / ImGui frame; Game only updates and draws via ImGui.
class Game
{
public:
    void Init();
    void Update(float dt);
    void Draw();
    void Shutdown();

private:
    static GameSession CreateSession();
    void Restart();

    GameSession m_session = CreateSession();
    BoardView m_boardView;
};
