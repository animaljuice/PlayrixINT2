#pragma once

#include "core/session.h"

// Moves, score and the restart button in one row at the top of the current ImGui window.
// Returns true if the player asks for a new game.
bool DrawHud(const GameSession& session);

// Win or loss window on top of everything else; draws nothing while the game goes on.
// Returns true if the player asks for a new game.
bool DrawResult(const GameSession& session);
