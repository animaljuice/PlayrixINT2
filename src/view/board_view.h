#pragma once

#include "core/board.h"
#include "core/rules.h"
#include "core/session.h"
#include "view/step_animation.h"

#include <optional>

// Draws the board, animates session steps and turns mouse gestures into swap requests.
// Does not change the board.
class BoardView
{
public:
    // Starts showing a step that is already applied to the board passed to Draw().
    void Play(Step step);
    void Update(float dt);
    bool IsAnimating() const { return m_animation.has_value(); }

    // Draws the board centered in the free space of the current ImGui window.
    // Returns the swap the player has just asked for: by dragging a tile towards its neighbor
    // or by clicking two adjacent tiles. The caller decides whether the swap is allowed.
    // Input is ignored during animations.
    std::optional<CellPair> Draw(const Board& board, bool interactive);

private:
    struct Layout;

    std::optional<CellPair> HandleInput(const Board& board, const Layout& layout);
    void DrawCells(const Board& board, const Layout& layout, std::optional<Cell> hovered) const;

    std::optional<StepAnimation> m_animation;
    std::optional<Cell> m_selected; // first tile of a two-click swap
    std::optional<Cell> m_pressed;  // tile under the mouse button that is still held down
};
