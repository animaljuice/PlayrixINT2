#pragma once

#include <cstddef>
#include <vector>

// Row 0 is the top row; tiles fall towards larger rows.
struct Cell
{
    int row = 0;
    int col = 0;

    friend bool operator==(const Cell&, const Cell&) = default;
};

bool AreAdjacent(Cell a, Cell b);

struct Tile
{
    static constexpr int kNoColor = -1;

    int color = kNoColor;

    bool IsEmpty() const { return color == kNoColor; }

    friend bool operator==(const Tile&, const Tile&) = default;
};

// Plain grid storage. Game rules live in rules.h.
class Board
{
public:
    Board(int rows, int cols);

    int Rows() const { return m_rows; }
    int Cols() const { return m_cols; }
    bool Contains(Cell cell) const;

    Tile& At(Cell cell) { return m_tiles[Index(cell)]; }
    const Tile& At(Cell cell) const { return m_tiles[Index(cell)]; }

    void Swap(Cell a, Cell b);

    friend bool operator==(const Board&, const Board&) = default;

private:
    std::size_t Index(Cell cell) const;

    int m_rows;
    int m_cols;
    std::vector<Tile> m_tiles;
};
