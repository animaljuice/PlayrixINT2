#include "core/session.h"
#include "testing.h"
#include "view/step_animation.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <variant>
#include <vector>

namespace
{

constexpr float kLongTime = 100.0f;

// Puts the picture together as the view would draw it. Tiles above the board or shrunk to nothing are
// not visible. Fails if a tile is between cells or on top of another one.
Board VisibleTiles(const StepAnimation& animation, const Board& boardAfterStep)
{
    Board picture = animation.RestingTiles(boardAfterStep);
    for (const TileSprite& sprite : animation.Sprites())
    {
        const float row = std::round(sprite.row);
        const float col = std::round(sprite.col);
        CHECK(std::abs(sprite.row - row) < 0.001f && std::abs(sprite.col - col) < 0.001f);
        const Cell cell{ static_cast<int>(row), static_cast<int>(col) };
        if (!picture.Contains(cell) || sprite.scale < 0.001f)
            continue;
        CHECK(picture.At(cell).IsEmpty());
        CHECK(std::abs(sprite.scale - 1.0f) < 0.001f);
        picture.At(cell) = sprite.tile;
    }
    return picture;
}

// Every animation must start with the picture before the step and end with the picture after it,
// otherwise tiles would jump between steps.
void CheckContinuity(const Step& step, const Board& before, const Board& after)
{
    StepAnimation animation(step);
    CHECK(!animation.IsFinished());
    CHECK(VisibleTiles(animation, after) == before);
    animation.Update(kLongTime);
    CHECK(animation.IsFinished());
    CHECK(VisibleTiles(animation, after) == after);
}

} // namespace

TEST(Animation_StepsJoinWithoutJumps)
{
    int kinds[4] = {};
    for (const int side : { 4, 8 }) // small boards cover shuffles
    {
        for (std::uint32_t seed = 0; seed < 50; ++seed)
        {
            LevelConfig config;
            config.rows = side;
            config.cols = side + 1;
            config.targetScore = 1'000'000;
            config.seed = seed;
            GameSession session(config);
            while (session.IsWaitingForMove())
            {
                const auto move = FindPossibleMove(session.GetBoard());
                CHECK(move.has_value());
                if (!move || !session.RequestSwap(move->a, move->b))
                    break;
                Board before = session.GetBoard();
                while (const auto step = session.Advance())
                {
                    CheckContinuity(*step, before, session.GetBoard());
                    before = session.GetBoard();
                    ++kinds[step->index()];
                }
            }
        }
    }
    for (const int count : kinds)
        CHECK(count > 0);
}

TEST(Animation_ReplacedTilesComeFromAbove)
{
    // These tiles cannot be arranged into a playable board, so new ones come from above.
    Board board = MakeBoard({ "ABC", "DEF", "GHA" });
    Rng rng(1);
    StepAnimation animation(ShuffleStep{ ShuffleBoard(board, 8, rng) });
    CHECK(VisibleTiles(animation, board) == Board(3, 3));
    animation.Update(kLongTime);
    CHECK(VisibleTiles(animation, board) == board);
}

TEST(Animation_RevertedSwapGoesThereAndBack)
{
    const Board board = MakeBoard({ "AB" });
    const SwapStep step{ { Tile{ 0 }, { 0, 0 }, { 0, 1 } }, { Tile{ 1 }, { 0, 1 }, { 0, 0 } }, true };
    CheckContinuity(step, board, board);

    StepAnimation animation(step);
    float farthest = 0.0f;
    while (!animation.IsFinished())
    {
        animation.Update(0.001f);
        const auto sprites = animation.Sprites();
        CHECK(sprites.size() == 2);
        CHECK(sprites[1].tile.color == 0); // the player's tile is drawn last
        CHECK(std::abs(sprites[0].col + sprites[1].col - 1.0f) < 0.001f);
        farthest = std::max(farthest, sprites[1].col);
    }
    CHECK(farthest > 0.99f);
}

TEST(Animation_FallingTilesDoNotOverlap)
{
    Board board = MakeBoard({ "A", ".", "B", ".", "C", "." });
    Rng rng(1);
    StepAnimation animation(FallStep{ DropAndRefill(board, 3, rng) });
    std::vector<TileSprite> previous = animation.Sprites();
    while (!animation.IsFinished())
    {
        animation.Update(0.01f);
        const std::vector<TileSprite> sprites = animation.Sprites();
        for (std::size_t i = 0; i < sprites.size(); ++i)
        {
            CHECK(sprites[i].row >= previous[i].row);
            // Moves are listed from the bottom tile to the top one.
            if (i > 0)
                CHECK(sprites[i - 1].row - sprites[i].row > 0.999f);
        }
        previous = sprites;
    }
}
