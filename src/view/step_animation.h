#pragma once

#include "core/board.h"
#include "core/session.h"

#include <vector>

// A tile drawn outside the regular grid. Position is in cells and may be above the board.
struct TileSprite
{
    Tile tile;
    float row = 0.0f;
    float col = 0.0f;
    float scale = 1.0f;
};

// Shows how the board got to its current state with one session step.
// Only computes positions, so it does not depend on ImGui and can be tested.
class StepAnimation
{
public:
    explicit StepAnimation(Step step);

    void Update(float dt);
    bool IsFinished() const { return m_time >= m_duration; }

    // Tiles taking part in the step, in drawing order.
    std::vector<TileSprite> Sprites() const;

    // The rest of the tiles. `board` is the session board after the step.
    Board RestingTiles(Board board) const;

private:
    Step m_step;
    float m_duration;
    float m_time = 0.0f;
};
