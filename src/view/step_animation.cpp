#include "view/step_animation.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <variant>

namespace
{

// Seconds.
constexpr float kSwapTime = 0.18f;
constexpr float kRevertedSwapTime = 0.32f;
constexpr float kClearTime = 0.2f;
constexpr float kShuffleTime = 0.5f;

constexpr float kGravity = 40.0f; // cells per second squared

template <typename... Functions>
struct Overloaded : Functions...
{
    using Functions::operator()...;
};
template <typename... Functions>
Overloaded(Functions...) -> Overloaded<Functions...>;

float SmoothStep(float progress)
{
    return progress * progress * (3.0f - 2.0f * progress);
}

float Duration(const Step& step)
{
    return std::visit(Overloaded{
        [](const SwapStep& swap) { return swap.reverted ? kRevertedSwapTime : kSwapTime; },
        [](const ClearStep&) { return kClearTime; },
        [](const FallStep& fall)
        {
            int longest = 0;
            for (const TileMove& move : fall.moves)
                longest = std::max(longest, move.to.row - move.from.row);
            return std::sqrt(2.0f * static_cast<float>(longest) / kGravity);
        },
        [](const ShuffleStep&) { return kShuffleTime; },
    }, step);
}

TileSprite Between(const TileMove& move, float progress)
{
    return {
        move.tile,
        std::lerp(static_cast<float>(move.from.row), static_cast<float>(move.to.row), progress),
        std::lerp(static_cast<float>(move.from.col), static_cast<float>(move.to.col), progress),
    };
}

} // namespace

StepAnimation::StepAnimation(Step step)
    : m_step(std::move(step))
    , m_duration(Duration(m_step))
{
}

void StepAnimation::Update(float dt)
{
    m_time = std::min(m_time + dt, m_duration);
}

std::vector<TileSprite> StepAnimation::Sprites() const
{
    std::vector<TileSprite> sprites;
    const float progress = m_time / m_duration;
    std::visit(Overloaded{
        [&](const SwapStep& swap)
        {
            // A reverted swap goes all the way there and back.
            const float there = swap.reverted ? 1.0f - std::abs(2.0f * progress - 1.0f) : progress;
            sprites.push_back(Between(swap.b, SmoothStep(there)));
            sprites.push_back(Between(swap.a, SmoothStep(there))); // the tile moved by the player is on top
        },
        [&](const ClearStep& clear)
        {
            for (const ClearedTile& cleared : clear.tiles)
                sprites.push_back({ cleared.tile, static_cast<float>(cleared.cell.row), static_cast<float>(cleared.cell.col), 1.0f - progress * progress });
        },
        [&](const FallStep& fall)
        {
            // All tiles start together and accelerate equally, so tiles of one column never overlap.
            const float distance = 0.5f * kGravity * m_time * m_time;
            for (const TileMove& move : fall.moves)
            {
                const float row = std::min(static_cast<float>(move.from.row) + distance, static_cast<float>(move.to.row));
                sprites.push_back({ move.tile, row, static_cast<float>(move.to.col) });
            }
        },
        [&](const ShuffleStep& shuffle)
        {
            for (const TileMove& move : shuffle.moves)
                sprites.push_back(Between(move, SmoothStep(progress)));
        },
    }, m_step);
    return sprites;
}

Board StepAnimation::RestingTiles(Board board) const
{
    const auto hideMoving = [&](const std::vector<TileMove>& moves)
    {
        for (const TileMove& move : moves)
            board.At(move.to) = Tile{};
    };
    std::visit(Overloaded{
        // Works for a reverted swap too: the two tiles have each other's cells as targets.
        [&](const SwapStep& swap) { hideMoving({ swap.a, swap.b }); },
        [](const ClearStep&) {}, // the cells are already empty
        [&](const FallStep& fall) { hideMoving(fall.moves); },
        [&](const ShuffleStep& shuffle) { hideMoving(shuffle.moves); },
    }, m_step);
    return board;
}
