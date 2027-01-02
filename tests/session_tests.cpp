#include "core/session.h"
#include "testing.h"

#include <stdexcept>
#include <variant>
#include <vector>

namespace
{

// Swapping (1, 0) and (1, 1) lines up three A in the first column. When they are gone, the B above
// falls next to the two B in the bottom row, so the second clear does not depend on random tiles.
Board CascadeBoard()
{
    return MakeBoard({ "BCDC", "DACD", "ADCA", "ABBD" });
}
constexpr Cell kCascadeA{ 1, 0 };
constexpr Cell kCascadeB{ 1, 1 };

LevelConfig SmallConfig()
{
    LevelConfig config;
    config.rows = 4;
    config.cols = 4;
    config.colors = 4;
    config.moves = 5;
    config.targetScore = 1'000'000;
    config.seed = 1;
    return config;
}

std::vector<Step> Drain(GameSession& session)
{
    std::vector<Step> steps;
    while (auto step = session.Advance())
        steps.push_back(*step);
    return steps;
}

template <typename Function>
bool ThrowsInvalidArgument(Function function)
{
    try
    {
        function();
    }
    catch (const std::invalid_argument&)
    {
        return true;
    }
    return false;
}

// Repeats the changes using only the data in the steps, the way the view does. If the copy ever
// differs from the session board, the steps are not enough to animate what happened.
class StepReplayer
{
public:
    explicit StepReplayer(const Board& board) : m_board(board) {}

    const Board& GetBoard() const { return m_board; }

    void operator()(const SwapStep& step)
    {
        CHECK(step.a.from == step.b.to && step.b.from == step.a.to);
        CHECK(m_board.At(step.a.from) == step.a.tile);
        CHECK(m_board.At(step.b.from) == step.b.tile);
        if (!step.reverted)
            m_board.Swap(step.a.from, step.b.from);
    }

    void operator()(const ClearStep& step)
    {
        CHECK(step.tiles.size() >= 3);
        CHECK(step.score > 0);
        for (const ClearedTile& cleared : step.tiles)
        {
            CHECK(m_board.At(cleared.cell) == cleared.tile);
            m_board.At(cleared.cell) = Tile{};
        }
    }

    void operator()(const FallStep& step)
    {
        for (const TileMove& move : step.moves)
            CHECK(move.from.col == move.to.col && move.from.row < move.to.row);
        Move(step.moves);
    }

    void operator()(const ShuffleStep& step)
    {
        CHECK(!step.moves.empty());
        Move(step.moves);
    }

private:
    void Move(const std::vector<TileMove>& moves)
    {
        for (const TileMove& move : moves)
        {
            if (!m_board.Contains(move.from))
                continue;
            CHECK(m_board.At(move.from) == move.tile);
            m_board.At(move.from) = Tile{};
        }
        for (const TileMove& move : moves)
            m_board.At(move.to) = move.tile;
    }

    Board m_board;
};

} // namespace

TEST(Session_RejectsBadConfig)
{
    const auto rejects = [](auto change)
    {
        LevelConfig config;
        change(config);
        return ThrowsInvalidArgument([&] { GameSession session(config); });
    };
    CHECK(!rejects([](LevelConfig&) {}));
    CHECK(rejects([](LevelConfig& config) { config.rows = 2; }));
    CHECK(rejects([](LevelConfig& config) { config.cols = -1; }));
    CHECK(rejects([](LevelConfig& config) { config.colors = LevelConfig::kMinColors - 1; }));
    CHECK(rejects([](LevelConfig& config) { config.colors = LevelConfig::kMaxColors + 1; }));
    CHECK(rejects([](LevelConfig& config) { config.moves = 0; }));
    CHECK(rejects([](LevelConfig& config) { config.targetScore = 0; }));
}

TEST(Session_RejectsBadBoard)
{
    const auto rejects = [](const Board& board)
    {
        return ThrowsInvalidArgument([&] { GameSession session(SmallConfig(), board); });
    };
    CHECK(!rejects(CascadeBoard()));
    CHECK(rejects(MakeBoard({ "ABC", "BCA", "CAB" })));                 // wrong size
    CHECK(rejects(MakeBoard({ ".CDC", "DACD", "ADCA", "ABBD" })));      // empty cell
    CHECK(rejects(MakeBoard({ "HCDC", "DACD", "ADCA", "ABBD" })));      // color is out of range
    CHECK(rejects(MakeBoard({ "AAAC", "DACD", "ADCA", "ABBD" })));      // ready match
}

TEST(Session_RejectsImpossibleSwaps)
{
    GameSession session(SmallConfig(), CascadeBoard());
    CHECK(!session.RequestSwap({ 0, 0 }, { 0, 0 }));
    CHECK(!session.RequestSwap({ 0, 0 }, { 1, 1 }));
    CHECK(!session.RequestSwap({ 0, 0 }, { 0, 2 }));
    CHECK(!session.RequestSwap({ 0, 0 }, { -1, 0 }));
    CHECK(!session.RequestSwap({ 3, 3 }, { 3, 4 }));
    CHECK(!session.Advance());
    CHECK(session.IsWaitingForMove());
}

TEST(Session_SwapWithoutMatchIsReverted)
{
    GameSession session(SmallConfig(), CascadeBoard());
    CHECK(session.RequestSwap({ 0, 0 }, { 0, 1 }));
    const auto steps = Drain(session);

    CHECK(steps.size() == 1);
    const auto* swap = std::get_if<SwapStep>(&steps[0]);
    CHECK(swap && swap->reverted);
    CHECK(session.GetBoard() == CascadeBoard());
    CHECK(session.MovesLeft() == 5);
    CHECK(session.Score() == 0);
    CHECK(session.IsWaitingForMove());
}

TEST(Session_CascadeStepsAndScore)
{
    GameSession session(SmallConfig(), CascadeBoard());
    CHECK(session.RequestSwap(kCascadeA, kCascadeB));

    const auto swap = session.Advance();
    CHECK(swap && std::holds_alternative<SwapStep>(*swap) && !std::get<SwapStep>(*swap).reverted);
    CHECK(session.MovesLeft() == 4);
    CHECK(!session.RequestSwap(kCascadeA, kCascadeB)); // the move is still being played

    const auto clear = session.Advance();
    CHECK(clear && std::holds_alternative<ClearStep>(*clear));
    CHECK(std::get<ClearStep>(*clear).tiles.size() == 3);
    CHECK(std::get<ClearStep>(*clear).score == 30);
    CHECK(session.GetBoard() == MakeBoard({ "BCDC", ".DCD", ".DCA", ".BBD" }));

    const auto fall = session.Advance();
    CHECK(fall && std::holds_alternative<FallStep>(*fall));
    CHECK(std::get<FallStep>(*fall).moves.size() == 4);
    CHECK(session.GetBoard().At({ 3, 0 }).color == 1);

    const auto secondClear = session.Advance();
    CHECK(secondClear && std::holds_alternative<ClearStep>(*secondClear));
    const auto& second = std::get<ClearStep>(*secondClear);
    CHECK(second.tiles.size() >= 3);
    CHECK(second.score == static_cast<int>(second.tiles.size()) * 10 * 2);
    CHECK(session.Score() == 30 + second.score);

    Drain(session);
    CHECK(session.IsWaitingForMove());
    CHECK(session.MovesLeft() == 4);
}

TEST(Session_CascadeMultiplierResetsOnNextMove)
{
    GameSession session(SmallConfig(), CascadeBoard());
    CHECK(session.RequestSwap(kCascadeA, kCascadeB));
    Drain(session);

    const auto move = FindPossibleMove(session.GetBoard());
    CHECK(move && session.RequestSwap(move->a, move->b));
    session.Advance();
    const auto step = session.Advance();
    CHECK(step && std::holds_alternative<ClearStep>(*step));
    const auto& clear = std::get<ClearStep>(*step);
    CHECK(clear.score == static_cast<int>(clear.tiles.size()) * 10);
}

TEST(Session_WinIsDeclaredAfterCascade)
{
    LevelConfig config = SmallConfig();
    config.moves = 1; // reaching the target on the last move is a win, not a loss
    config.targetScore = 30;
    GameSession session(config, CascadeBoard());
    CHECK(session.RequestSwap(kCascadeA, kCascadeB));
    session.Advance();
    session.Advance();
    CHECK(session.Score() >= config.targetScore);
    CHECK(session.Status() == GameStatus::Playing);

    Drain(session);
    CHECK(session.Status() == GameStatus::Won);
    CHECK(!session.IsWaitingForMove());
    const auto move = FindPossibleMove(session.GetBoard());
    CHECK(!move || !session.RequestSwap(move->a, move->b));
    CHECK(!session.Advance());
}

TEST(Session_LossWhenMovesRunOut)
{
    LevelConfig config = SmallConfig();
    config.moves = 1;
    GameSession session(config, CascadeBoard());
    CHECK(session.RequestSwap(kCascadeA, kCascadeB));
    Drain(session);
    CHECK(session.MovesLeft() == 0);
    CHECK(session.Status() == GameStatus::Lost);
    CHECK(!session.IsWaitingForMove());
}

TEST(Session_DeadBoardIsShuffled)
{
    LevelConfig config = SmallConfig();
    config.rows = 6;
    config.cols = 6;
    GameSession session(config, MakeDeadBoard(6, 6));
    CHECK(!session.IsWaitingForMove());

    const auto steps = Drain(session);
    CHECK(steps.size() == 1 && std::holds_alternative<ShuffleStep>(steps[0]));
    CHECK(session.IsWaitingForMove());
    CHECK(session.MovesLeft() == config.moves);
    CHECK(FindPossibleMove(session.GetBoard()).has_value());
}

TEST(Session_SameSeedSameGame)
{
    LevelConfig config;
    config.seed = 42;
    GameSession first(config);
    GameSession second(config);
    CHECK(first.GetBoard() == second.GetBoard());
    while (const auto move = first.IsWaitingForMove() ? FindPossibleMove(first.GetBoard()) : std::nullopt)
    {
        CHECK(first.RequestSwap(move->a, move->b));
        CHECK(second.RequestSwap(move->a, move->b));
        Drain(first);
        Drain(second);
        CHECK(first.GetBoard() == second.GetBoard());
        CHECK(first.Score() == second.Score());
    }
    CHECK(first.Status() != GameStatus::Playing);

    config.seed = 43;
    CHECK(!(GameSession(config).GetBoard() == GameSession(LevelConfig{}).GetBoard()));
}

TEST(Session_StepsFullyDescribeWholeGames)
{
    int shuffles = 0;
    // The small board with many colors often runs out of moves and covers in-game shuffles.
    for (const int side : { 4, 8 })
    {
        for (std::uint32_t seed = 0; seed < 100; ++seed)
        {
            LevelConfig config;
            config.rows = side;
            config.cols = side + 1;
            config.targetScore = 1'000'000;
            config.seed = seed;
            GameSession session(config);
            StepReplayer replayer(session.GetBoard());

            int score = 0;
            while (session.IsWaitingForMove())
            {
                CHECK(FindMatches(session.GetBoard()).empty());
                const auto move = FindPossibleMove(session.GetBoard());
                CHECK(move.has_value());
                if (!move || !session.RequestSwap(move->a, move->b))
                    break;
                while (const auto step = session.Advance())
                {
                    std::visit(replayer, *step);
                    CHECK(replayer.GetBoard() == session.GetBoard());
                    if (const auto* clear = std::get_if<ClearStep>(&*step))
                        score += clear->score;
                    if (std::holds_alternative<ShuffleStep>(*step))
                        ++shuffles;
                }
            }
            CHECK(session.Status() == GameStatus::Lost);
            CHECK(session.MovesLeft() == 0);
            CHECK(session.Score() == score);
        }
    }
    CHECK(shuffles > 0);
}
