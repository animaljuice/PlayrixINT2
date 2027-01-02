#include "core/session.h"

#include <stdexcept>
#include <utility>

namespace
{

constexpr int kScorePerTile = 10;

const LevelConfig& Validated(const LevelConfig& config)
{
    if (config.rows < LevelConfig::kMinSide || config.cols < LevelConfig::kMinSide)
        throw std::invalid_argument("LevelConfig: board is too small");
    if (config.colors < LevelConfig::kMinColors || config.colors > LevelConfig::kMaxColors)
        throw std::invalid_argument("LevelConfig: unsupported number of colors");
    if (config.moves <= 0 || config.targetScore <= 0)
        throw std::invalid_argument("LevelConfig: moves and targetScore must be positive");
    return config;
}

Board Validated(Board board, const LevelConfig& config)
{
    if (board.Rows() != config.rows || board.Cols() != config.cols)
        throw std::invalid_argument("GameSession: board size does not match the config");
    for (int row = 0; row < board.Rows(); ++row)
    {
        for (int col = 0; col < board.Cols(); ++col)
        {
            const int color = board.At({ row, col }).color;
            if (color < 0 || color >= config.colors)
                throw std::invalid_argument("GameSession: board has an empty cell or an unknown color");
        }
    }
    if (!FindMatches(board).empty())
        throw std::invalid_argument("GameSession: board already has matches");
    return board;
}

} // namespace

GameSession::GameSession(const LevelConfig& config)
    : m_config(Validated(config))
    , m_rng(config.seed)
    , m_board(GenerateBoard(config.rows, config.cols, config.colors, m_rng))
    , m_movesLeft(config.moves)
{
}

GameSession::GameSession(const LevelConfig& config, Board board)
    : m_config(Validated(config))
    , m_rng(config.seed)
    , m_board(Validated(std::move(board), config))
    , m_phase(FindPossibleMove(m_board) ? Phase::Idle : Phase::Settle)
    , m_movesLeft(config.moves)
{
}

bool GameSession::RequestSwap(Cell a, Cell b)
{
    if (!IsWaitingForMove() || !m_board.Contains(a) || !m_board.Contains(b) || !AreAdjacent(a, b))
        return false;
    m_swap = { a, b };
    m_phase = Phase::Swap;
    return true;
}

std::optional<Step> GameSession::Advance()
{
    switch (m_phase)
    {
    case Phase::Idle:   return std::nullopt;
    case Phase::Swap:   return DoSwap();
    case Phase::Clear:  return DoClear();
    case Phase::Fall:   return DoFall();
    case Phase::Settle: return DoSettle();
    }
    return std::nullopt;
}

SwapStep GameSession::DoSwap()
{
    const auto [a, b] = m_swap;
    SwapStep step{ { m_board.At(a), a, b }, { m_board.At(b), b, a } };

    m_board.Swap(a, b);
    if (FindMatches(m_board).empty())
    {
        m_board.Swap(a, b);
        step.reverted = true;
        m_phase = Phase::Idle;
        return step;
    }

    --m_movesLeft;
    m_cascade = 0;
    m_phase = Phase::Clear;
    return step;
}

ClearStep GameSession::DoClear()
{
    ++m_cascade;
    ClearStep step{ ClearCells(m_board, FindMatches(m_board)) };
    step.score = static_cast<int>(step.tiles.size()) * kScorePerTile * m_cascade;
    m_score += step.score;
    m_phase = Phase::Fall;
    return step;
}

FallStep GameSession::DoFall()
{
    FallStep step{ DropAndRefill(m_board, m_config.colors, m_rng) };
    m_phase = FindMatches(m_board).empty() ? Phase::Settle : Phase::Clear;
    return step;
}

std::optional<Step> GameSession::DoSettle()
{
    m_phase = Phase::Idle;
    if (m_score >= m_config.targetScore)
    {
        m_status = GameStatus::Won;
        return std::nullopt;
    }
    if (m_movesLeft == 0)
    {
        m_status = GameStatus::Lost;
        return std::nullopt;
    }
    if (!FindPossibleMove(m_board))
        return ShuffleStep{ ShuffleBoard(m_board, m_config.colors, m_rng) };
    return std::nullopt;
}
