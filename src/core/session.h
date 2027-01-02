#pragma once

#include "core/board.h"
#include "core/rules.h"

#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

struct LevelConfig
{
    static constexpr int kMinSide = 3;
    static constexpr int kMinColors = 3;
    static constexpr int kMaxColors = 8;

    int rows = 8;
    int cols = 8;
    int colors = 6;
    int moves = 20;
    int targetScore = 2000; // random play reaches it in about 1 game of 10 with the other defaults
    std::uint32_t seed = 0;
};

// Each step describes one change that is already applied to the board.

struct SwapStep
{
    TileMove a;
    TileMove b;
    bool reverted = false; // no match: the tiles went there and back, the board is unchanged
};

struct ClearStep
{
    std::vector<ClearedTile> tiles;
    int score = 0;
};

struct FallStep
{
    std::vector<TileMove> moves;
};

struct ShuffleStep
{
    std::vector<TileMove> moves;
};

using Step = std::variant<SwapStep, ClearStep, FallStep, ShuffleStep>;

enum class GameStatus
{
    Playing,
    Won,
    Lost,
};

// One level from the first move to win or loss. Knows nothing about time: the caller asks for the next
// step when it has finished showing the previous one, or drains all steps at once in tests.
class GameSession
{
public:
    // Both constructors throw std::invalid_argument on a bad config or board.
    explicit GameSession(const LevelConfig& config);
    // The board must match the config and have no empty cells or ready matches.
    GameSession(const LevelConfig& config, Board board);

    // Starts a player's move; its steps are then returned by Advance().
    // Returns false if the cells are not adjacent or the session is not waiting for a move.
    bool RequestSwap(Cell a, Cell b);

    // Applies and returns the next step, or nullopt if the session waits for a move or is over.
    std::optional<Step> Advance();

    const Board& GetBoard() const { return m_board; }
    const LevelConfig& Config() const { return m_config; }
    GameStatus Status() const { return m_status; }
    int Score() const { return m_score; }
    int MovesLeft() const { return m_movesLeft; }
    bool IsWaitingForMove() const { return m_phase == Phase::Idle && m_status == GameStatus::Playing; }

private:
    enum class Phase
    {
        Idle,
        Swap,
        Clear,
        Fall,
        Settle, // the cascade is over: check win, loss and dead board
    };

    SwapStep DoSwap();
    ClearStep DoClear();
    FallStep DoFall();
    std::optional<Step> DoSettle();

    LevelConfig m_config;
    Rng m_rng;
    Board m_board;
    Phase m_phase = Phase::Idle;
    GameStatus m_status = GameStatus::Playing;
    CellPair m_swap;
    int m_score = 0;
    int m_movesLeft = 0;
    int m_cascade = 0; // clears made by the current move
};
