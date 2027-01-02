#include "core/rules.h"

#include <cstddef>
#include <cstdint>
#include <utility>

namespace
{

constexpr int kMinRun = 3;
constexpr int kMaxShuffleAttempts = 100;

// std::uniform_int_distribution gives different results in different standard libraries,
// which would break "same seed, same game". The modulo bias is negligible for such small ranges.
std::size_t RandomIndex(Rng& rng, std::size_t count)
{
    return static_cast<std::size_t>(rng()) % count;
}

Cell Offset(Cell cell, Cell step, int distance)
{
    return { cell.row + step.row * distance, cell.col + step.col * distance };
}

// Marks the cells of every run in one row or column.
void MarkRuns(const Board& board, Cell start, Cell step, int length, Board& marks)
{
    int runStart = 0;
    for (int i = 1; i <= length; ++i)
    {
        const Tile tile = board.At(Offset(start, step, runStart));
        if (i < length && board.At(Offset(start, step, i)) == tile)
            continue;

        if (!tile.IsEmpty() && i - runStart >= kMinRun)
        {
            for (int j = runStart; j < i; ++j)
                marks.At(Offset(start, step, j)) = tile;
        }
        runStart = i;
    }
}

int CountSame(const Board& board, Cell cell, Cell step)
{
    const Tile tile = board.At(cell);
    int count = 0;
    for (Cell next = Offset(cell, step, 1); board.Contains(next) && board.At(next) == tile; next = Offset(next, step, 1))
        ++count;
    return count;
}

bool IsInMatch(const Board& board, Cell cell)
{
    if (board.At(cell).IsEmpty())
        return false;
    const int horizontal = 1 + CountSame(board, cell, { 0, -1 }) + CountSame(board, cell, { 0, 1 });
    const int vertical = 1 + CountSame(board, cell, { -1, 0 }) + CountSame(board, cell, { 1, 0 });
    return horizontal >= kMinRun || vertical >= kMinRun;
}

// Boards are filled row by row, so only the tiles to the left and above can form a run.
bool CompletesRun(const Board& board, Cell cell, Tile tile)
{
    const auto extendsRun = [&](Cell step)
    {
        for (int i = 1; i < kMinRun; ++i)
        {
            const Cell previous = Offset(cell, step, i);
            if (!board.Contains(previous) || board.At(previous) != tile)
                return false;
        }
        return true;
    };
    return extendsRun({ 0, -1 }) || extendsRun({ -1, 0 });
}

// Places the tiles in random order without creating matches. On success each move's `to` is its new cell.
bool TryArrange(Board& board, std::vector<TileMove>& tiles, Rng& rng)
{
    std::vector<std::size_t> candidates;
    std::size_t placed = 0;
    for (int row = 0; row < board.Rows(); ++row)
    {
        for (int col = 0; col < board.Cols(); ++col)
        {
            const Cell cell{ row, col };
            candidates.clear();
            for (std::size_t i = placed; i < tiles.size(); ++i)
            {
                if (!CompletesRun(board, cell, tiles[i].tile))
                    candidates.push_back(i);
            }
            if (candidates.empty())
                return false;

            std::swap(tiles[placed], tiles[candidates[RandomIndex(rng, candidates.size())]]);
            tiles[placed].to = cell;
            board.At(cell) = tiles[placed].tile;
            ++placed;
        }
    }
    return true;
}

} // namespace

std::vector<Cell> FindMatches(const Board& board)
{
    Board marks(board.Rows(), board.Cols());
    for (int row = 0; row < board.Rows(); ++row)
        MarkRuns(board, { row, 0 }, { 0, 1 }, board.Cols(), marks);
    for (int col = 0; col < board.Cols(); ++col)
        MarkRuns(board, { 0, col }, { 1, 0 }, board.Rows(), marks);

    std::vector<Cell> matches;
    for (int row = 0; row < board.Rows(); ++row)
    {
        for (int col = 0; col < board.Cols(); ++col)
        {
            if (!marks.At({ row, col }).IsEmpty())
                matches.push_back({ row, col });
        }
    }
    return matches;
}

std::optional<CellPair> FindPossibleMove(const Board& board)
{
    Board scratch = board;
    for (int row = 0; row < board.Rows(); ++row)
    {
        for (int col = 0; col < board.Cols(); ++col)
        {
            const Cell cell{ row, col };
            for (const Cell neighbor : { Cell{ row, col + 1 }, Cell{ row + 1, col } })
            {
                if (!scratch.Contains(neighbor))
                    continue;
                scratch.Swap(cell, neighbor);
                const bool matched = IsInMatch(scratch, cell) || IsInMatch(scratch, neighbor);
                scratch.Swap(cell, neighbor);
                if (matched)
                    return CellPair{ cell, neighbor };
            }
        }
    }
    return std::nullopt;
}

std::vector<ClearedTile> ClearCells(Board& board, const std::vector<Cell>& cells)
{
    std::vector<ClearedTile> cleared;
    cleared.reserve(cells.size());
    for (const Cell cell : cells)
        cleared.push_back({ std::exchange(board.At(cell), Tile{}), cell });
    return cleared;
}

std::vector<TileMove> DropAndRefill(Board& board, int colors, Rng& rng)
{
    std::vector<TileMove> moves;
    for (int col = 0; col < board.Cols(); ++col)
    {
        int target = board.Rows() - 1;
        for (int row = board.Rows() - 1; row >= 0; --row)
        {
            const Cell from{ row, col };
            if (board.At(from).IsEmpty())
                continue;
            if (row != target)
            {
                const Cell to{ target, col };
                board.Swap(from, to);
                moves.push_back({ board.At(to), from, to });
            }
            --target;
        }

        const int missing = target + 1;
        for (int row = target; row >= 0; --row)
        {
            const Cell to{ row, col };
            const Tile tile{ static_cast<int>(RandomIndex(rng, static_cast<std::size_t>(colors))) };
            board.At(to) = tile;
            moves.push_back({ tile, { row - missing, col }, to });
        }
    }
    return moves;
}

Board GenerateBoard(int rows, int cols, int colors, Rng& rng)
{
    std::vector<Tile> candidates;
    while (true)
    {
        Board board(rows, cols);
        for (int row = 0; row < rows; ++row)
        {
            for (int col = 0; col < cols; ++col)
            {
                // At most two colors are excluded (left and above), so three colors are always enough.
                const Cell cell{ row, col };
                candidates.clear();
                for (int color = 0; color < colors; ++color)
                {
                    if (!CompletesRun(board, cell, Tile{ color }))
                        candidates.push_back(Tile{ color });
                }
                board.At(cell) = candidates[RandomIndex(rng, candidates.size())];
            }
        }
        if (FindPossibleMove(board))
            return board;
    }
}

std::vector<TileMove> ShuffleBoard(Board& board, int colors, Rng& rng)
{
    const int rows = board.Rows();
    const int cols = board.Cols();

    std::vector<TileMove> tiles;
    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
            tiles.push_back({ board.At({ row, col }), { row, col }, { row, col } });
    }

    for (int attempt = 0; attempt < kMaxShuffleAttempts; ++attempt)
    {
        Board arranged(rows, cols);
        if (!TryArrange(arranged, tiles, rng) || !FindPossibleMove(arranged))
            continue;

        board = std::move(arranged);
        std::erase_if(tiles, [](const TileMove& move) { return move.from == move.to; });
        return tiles;
    }

    board = GenerateBoard(rows, cols, colors, rng);
    tiles.clear();
    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
            tiles.push_back({ board.At({ row, col }), { row - rows, col }, { row, col } });
    }
    return tiles;
}
