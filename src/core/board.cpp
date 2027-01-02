#include "core/board.h"

#include <cassert>
#include <cstdlib>
#include <utility>

bool AreAdjacent(Cell a, Cell b)
{
    return std::abs(a.row - b.row) + std::abs(a.col - b.col) == 1;
}

Board::Board(int rows, int cols)
    : m_rows(rows)
    , m_cols(cols)
    , m_tiles(static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols))
{
}

bool Board::Contains(Cell cell) const
{
    return cell.row >= 0 && cell.row < m_rows && cell.col >= 0 && cell.col < m_cols;
}

void Board::Swap(Cell a, Cell b)
{
    std::swap(At(a), At(b));
}

std::size_t Board::Index(Cell cell) const
{
    assert(Contains(cell));
    return static_cast<std::size_t>(cell.row) * static_cast<std::size_t>(m_cols) + static_cast<std::size_t>(cell.col);
}
