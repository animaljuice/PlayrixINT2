#include "core/rules.h"
#include "testing.h"

#include <algorithm>
#include <vector>

namespace
{

using Cells = std::vector<Cell>;

std::vector<int> SortedColors(const Board& board)
{
    std::vector<int> colors;
    for (int row = 0; row < board.Rows(); ++row)
    {
        for (int col = 0; col < board.Cols(); ++col)
            colors.push_back(board.At({ row, col }).color);
    }
    std::sort(colors.begin(), colors.end());
    return colors;
}

bool AllColorsInRange(const Board& board, int colors)
{
    const std::vector<int> sorted = SortedColors(board);
    return sorted.front() >= 0 && sorted.back() < colors;
}

bool SameMove(const TileMove& move, int color, Cell from, Cell to)
{
    return move.tile.color == color && move.from == from && move.to == to;
}

} // namespace

TEST(FindMatches_NoRuns)
{
    CHECK(FindMatches(MakeBoard({ "AABB", "BBAA", "AABB" })).empty());
}

TEST(FindMatches_HorizontalRunAtEdges)
{
    CHECK(FindMatches(MakeBoard({ "AAAB", "BCBC", "CBBB" })) == Cells{ { 0, 0 }, { 0, 1 }, { 0, 2 }, { 2, 1 }, { 2, 2 }, { 2, 3 } });
}

TEST(FindMatches_VerticalRunOfFour)
{
    CHECK(FindMatches(MakeBoard({ "BAC", "CAB", "BAC", "CAB" })) == Cells{ { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 } });
}

TEST(FindMatches_LShapeListsCornerOnce)
{
    CHECK(FindMatches(MakeBoard({ "ABC", "ACB", "AAA" })) == Cells{ { 0, 0 }, { 1, 0 }, { 2, 0 }, { 2, 1 }, { 2, 2 } });
}

TEST(FindMatches_TShapeListsCenterOnce)
{
    CHECK(FindMatches(MakeBoard({ "AAA", "BAC", "CAB" })) == Cells{ { 0, 0 }, { 0, 1 }, { 0, 2 }, { 1, 1 }, { 2, 1 } });
}

TEST(FindMatches_ShortTailIsNotIncluded)
{
    // The A at (1, 0) touches the run but is not part of any run itself.
    CHECK(FindMatches(MakeBoard({ "AAA", "ABC", "BCB" })) == Cells{ { 0, 0 }, { 0, 1 }, { 0, 2 } });
}

TEST(FindMatches_RunDoesNotWrapToNextRow)
{
    CHECK(FindMatches(MakeBoard({ "BCAA", "ABCB", "CBBC" })).empty());
}

TEST(FindMatches_EmptyCellsAreNotAMatch)
{
    CHECK(FindMatches(MakeBoard({ "...", "ABA", "BAB" })).empty());
}

TEST(FindPossibleMove_FindsTheOnlyMove)
{
    const Board board = MakeBoard({ "AAB", "CDA", "DCB" });
    const auto move = FindPossibleMove(board);
    CHECK(move.has_value());
    CHECK(move && move->a == Cell{ 0, 2 } && move->b == Cell{ 1, 2 });
}

TEST(FindPossibleMove_FindsMoveDownAndRight)
{
    // The match appears at the second cell of the pair, not at the first one.
    const auto down = FindPossibleMove(MakeBoard({ "DCB", "CDA", "AAB" }));
    CHECK(down && down->a == Cell{ 1, 2 } && down->b == Cell{ 2, 2 });
    const auto right = FindPossibleMove(MakeBoard({ "DCA", "CDA", "BAB" }));
    CHECK(right && right->a == Cell{ 2, 1 } && right->b == Cell{ 2, 2 });
}

TEST(FindPossibleMove_FindsMoveIntoTheMiddle)
{
    CHECK(FindPossibleMove(MakeBoard({ "ABA", "CAD", "DCB" })).has_value());
}

TEST(FindPossibleMove_DeadBoard)
{
    CHECK(FindMatches(MakeDeadBoard(8, 8)).empty());
    CHECK(!FindPossibleMove(MakeDeadBoard(8, 8)));
}

TEST(ClearCells_EmptiesCellsAndReturnsTiles)
{
    Board board = MakeBoard({ "AB", "CD" });
    const auto cleared = ClearCells(board, { { 0, 1 }, { 1, 0 } });
    CHECK(board == MakeBoard({ "A.", ".D" }));
    CHECK(cleared.size() == 2);
    CHECK(cleared[0].tile.color == 1 && cleared[0].cell == Cell{ 0, 1 });
    CHECK(cleared[1].tile.color == 2 && cleared[1].cell == Cell{ 1, 0 });
}

TEST(DropAndRefill_DropsThroughSeveralGaps)
{
    Board board = MakeBoard({ "A", ".", "B", "." });
    Rng rng(1);
    const auto moves = DropAndRefill(board, 3, rng);

    CHECK(moves.size() == 4);
    CHECK(SameMove(moves[0], 1, { 2, 0 }, { 3, 0 }));
    CHECK(SameMove(moves[1], 0, { 0, 0 }, { 2, 0 }));
    // New tiles enter from above and keep their order while falling.
    CHECK(SameMove(moves[2], board.At({ 1, 0 }).color, { -1, 0 }, { 1, 0 }));
    CHECK(SameMove(moves[3], board.At({ 0, 0 }).color, { -2, 0 }, { 0, 0 }));
    CHECK(AllColorsInRange(board, 3));
}

TEST(DropAndRefill_FullBoardDoesNotMove)
{
    Board board = MakeBoard({ "AB", "CD" });
    Rng rng(1);
    CHECK(DropAndRefill(board, 4, rng).empty());
    CHECK(board == MakeBoard({ "AB", "CD" }));
}

TEST(GenerateBoard_IsPlayable)
{
    struct Size
    {
        int rows, cols, colors;
    };
    for (const Size size : { Size{ 8, 8, 6 }, Size{ 5, 9, 4 }, Size{ 3, 3, 3 }, Size{ 3, 3, 8 }, Size{ 12, 12, 3 } })
    {
        for (unsigned seed = 0; seed < 200; ++seed)
        {
            Rng rng(seed);
            const Board board = GenerateBoard(size.rows, size.cols, size.colors, rng);
            CHECK(board.Rows() == size.rows && board.Cols() == size.cols);
            CHECK(AllColorsInRange(board, size.colors));
            CHECK(FindMatches(board).empty());
            CHECK(FindPossibleMove(board).has_value());
        }
    }
}

TEST(ShuffleBoard_KeepsTilesAndMakesBoardPlayable)
{
    for (unsigned seed = 0; seed < 200; ++seed)
    {
        const Board before = MakeDeadBoard(8, 8);
        Board after = before;
        Rng rng(seed);
        const auto moves = ShuffleBoard(after, 3, rng);

        CHECK(SortedColors(after) == SortedColors(before));
        CHECK(FindMatches(after).empty());
        CHECK(FindPossibleMove(after).has_value());
        for (const TileMove& move : moves)
        {
            CHECK(move.from != move.to);
            CHECK(before.Contains(move.from) && before.At(move.from) == move.tile);
            CHECK(after.At(move.to) == move.tile);
        }
    }
}

TEST(ShuffleBoard_ReplacesTilesThatCannotBeArranged)
{
    // Only two tiles share a color: no arrangement has a possible move.
    Board board = MakeBoard({ "ABC", "DEF", "GHA" });
    Rng rng(1);
    const auto moves = ShuffleBoard(board, 8, rng);

    CHECK(FindMatches(board).empty());
    CHECK(FindPossibleMove(board).has_value());
    CHECK(moves.size() == 9);
    for (const TileMove& move : moves)
    {
        CHECK(move.from == Cell{ move.to.row - 3, move.to.col });
        CHECK(board.At(move.to) == move.tile);
    }
}
