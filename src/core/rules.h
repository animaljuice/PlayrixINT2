#pragma once

#include "core/board.h"

#include <optional>
#include <random>
#include <vector>

// Match-3 rules as free functions over Board: no timing, no rendering, no hidden state.
// All randomness comes from the generator passed in, so a seed fully defines the result.

using Rng = std::mt19937;

// A tile that changed its place. from.row < 0 means a new tile that enters from above the board.
struct TileMove
{
    Tile tile;
    Cell from;
    Cell to;
};

struct ClearedTile
{
    Tile tile;
    Cell cell;
};

struct CellPair
{
    Cell a;
    Cell b;
};

// Cells of all horizontal and vertical runs of 3+ same-colored tiles.
// Each cell is listed once even if runs cross (L, T and + shapes); order is row by row.
std::vector<Cell> FindMatches(const Board& board);

// Any swap of adjacent tiles that produces a match. Expects a board without matches.
std::optional<CellPair> FindPossibleMove(const Board& board);

std::vector<ClearedTile> ClearCells(Board& board, const std::vector<Cell>& cells);

// Drops tiles into the empty cells below them and fills the rest with random new tiles.
// Returns only the tiles that moved.
std::vector<TileMove> DropAndRefill(Board& board, int colors, Rng& rng);

// Random board without matches and with at least one possible move.
Board GenerateBoard(int rows, int cols, int colors, Rng& rng);

// Rearranges the tiles so that there are no matches and at least one possible move.
// If the existing tiles do not allow that, replaces the whole board with new ones.
// Returns only the tiles that moved.
std::vector<TileMove> ShuffleBoard(Board& board, int colors, Rng& rng);
