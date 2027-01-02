#include "view/board_view.h"

#include "core/session.h"

#include "imgui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <utility>

namespace
{

constexpr float kPi = std::numbers::pi_v<float>;

// All sizes are fractions of the cell size.
constexpr float kDragDistance = 0.4f;
constexpr float kTileRadius = 0.36f;
constexpr float kSelectedScale = 1.12f;
constexpr float kOutlineThickness = 0.04f;
constexpr float kCellRounding = 0.12f;
constexpr float kCellGap = 0.02f;

constexpr ImU32 kCellColors[] = { IM_COL32(44, 52, 70, 255), IM_COL32(52, 61, 82, 255) };
constexpr ImU32 kHoveredCellColor = IM_COL32(74, 86, 114, 255);
constexpr ImU32 kSelectionColor = IM_COL32(255, 255, 255, 255);

struct TileStyle
{
    ImU32 fill;
    ImU32 outline;
    int corners;       // 0 is a circle
    float angle;       // direction of the first corner
    float innerRadius; // below 1 makes a star: every second point is pulled towards the center
    float scale;       // evens out the visual size of different shapes
    float shiftY;      // evens out the visual center, in tile radii
};

// Every color has its own shape, so tiles can be told apart without relying on color.
constexpr std::array<TileStyle, LevelConfig::kMaxColors> kTileStyles = { {
    { IM_COL32(232, 72, 85, 255), IM_COL32(148, 34, 48, 255), 0, 0.0f, 1.0f, 0.95f, 0.0f },               // circle
    { IM_COL32(64, 140, 255, 255), IM_COL32(28, 78, 166, 255), 4, kPi * 0.25f, 1.0f, 1.2f, 0.0f },        // square
    { IM_COL32(76, 200, 106, 255), IM_COL32(32, 118, 56, 255), 3, -kPi * 0.5f, 1.0f, 1.2f, 0.25f },       // triangle
    { IM_COL32(255, 206, 58, 255), IM_COL32(170, 122, 14, 255), 5, -kPi * 0.5f, 0.5f, 1.2f, 0.05f },      // star
    { IM_COL32(178, 102, 240, 255), IM_COL32(104, 48, 156, 255), 4, 0.0f, 1.0f, 1.15f, 0.0f },            // diamond
    { IM_COL32(255, 146, 52, 255), IM_COL32(168, 82, 16, 255), 6, 0.0f, 1.0f, 1.05f, 0.0f },              // hexagon
    { IM_COL32(64, 212, 220, 255), IM_COL32(20, 122, 130, 255), 3, kPi * 0.5f, 1.0f, 1.2f, -0.25f },      // triangle down
    { IM_COL32(236, 238, 244, 255), IM_COL32(134, 142, 160, 255), 4, -kPi * 0.5f, 0.42f, 1.15f, 0.0f },   // 4-point star
} };

void DrawTile(ImDrawList& drawList, Tile tile, ImVec2 center, float cellSize, float scale)
{
    const TileStyle& style = kTileStyles[static_cast<std::size_t>(tile.color)];
    const float radius = cellSize * kTileRadius * style.scale * scale;
    const float thickness = cellSize * kOutlineThickness * scale;
    center.y += style.shiftY * radius;

    if (style.corners == 0)
    {
        drawList.AddCircleFilled(center, radius, style.fill);
        drawList.AddCircle(center, radius, style.outline, 0, thickness);
        return;
    }

    const bool isStar = style.innerRadius < 1.0f;
    const int pointCount = isStar ? style.corners * 2 : style.corners;
    std::array<ImVec2, 16> points;
    for (int i = 0; i < pointCount; ++i)
    {
        const float angle = style.angle + 2.0f * kPi * static_cast<float>(i) / static_cast<float>(pointCount);
        const float distance = isStar && i % 2 == 1 ? radius * style.innerRadius : radius;
        points[static_cast<std::size_t>(i)] = { center.x + std::cos(angle) * distance, center.y + std::sin(angle) * distance };
    }

    if (isStar)
        drawList.AddConcavePolyFilled(points.data(), pointCount, style.fill);
    else
        drawList.AddConvexPolyFilled(points.data(), pointCount, style.fill);
    drawList.AddPolyline(points.data(), pointCount, style.outline, thickness, ImDrawFlags_Closed);
}

} // namespace

struct BoardView::Layout
{
    ImVec2 origin;
    float cellSize;
    int rows;
    int cols;

    // Fractional rows and columns are positions between the cells.
    ImVec2 TopLeft(float row, float col) const
    {
        return { origin.x + col * cellSize, origin.y + row * cellSize };
    }

    ImVec2 Center(float row, float col) const { return TopLeft(row + 0.5f, col + 0.5f); }

    std::optional<Cell> CellAt(ImVec2 position) const
    {
        const float col = std::floor((position.x - origin.x) / cellSize);
        const float row = std::floor((position.y - origin.y) / cellSize);
        // Checked before the conversion: ImGui reports a missing mouse as a huge negative position.
        if (col < 0.0f || col >= static_cast<float>(cols) || row < 0.0f || row >= static_cast<float>(rows))
            return std::nullopt;
        return Cell{ static_cast<int>(row), static_cast<int>(col) };
    }
};

void BoardView::Play(Step step)
{
    m_animation.emplace(std::move(step));
}

void BoardView::Update(float dt)
{
    if (!m_animation)
        return;
    m_animation->Update(dt);
    if (m_animation->IsFinished())
        m_animation.reset();
}

std::optional<CellPair> BoardView::Draw(const Board& board, bool interactive)
{
    const ImVec2 available = ImGui::GetContentRegionAvail();
    const float cellSize = std::floor(std::min(available.x / static_cast<float>(board.Cols()), available.y / static_cast<float>(board.Rows())));
    if (cellSize < 1.0f)
        return std::nullopt;

    const ImVec2 size{ cellSize * static_cast<float>(board.Cols()), cellSize * static_cast<float>(board.Rows()) };
    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    const Layout layout{
        { std::floor(cursor.x + (available.x - size.x) * 0.5f), std::floor(cursor.y + (available.y - size.y) * 0.5f) },
        cellSize,
        board.Rows(),
        board.Cols(),
    };

    // One item for the whole board: clicks on other widgets never reach the tiles, and a drag that
    // leaves the board still belongs to it.
    ImGui::SetCursorScreenPos(layout.origin);
    ImGui::InvisibleButton("board", size);

    std::optional<CellPair> swap;
    std::optional<Cell> hovered;
    if (interactive && !IsAnimating())
    {
        swap = HandleInput(board, layout);
        if (ImGui::IsItemHovered())
            hovered = layout.CellAt(ImGui::GetMousePos());
    }
    else
    {
        m_selected.reset();
        m_pressed.reset();
    }

    if (m_animation)
    {
        DrawCells(m_animation->RestingTiles(board), layout, hovered);

        // New tiles start above the board and must not be visible there.
        ImDrawList& drawList = *ImGui::GetWindowDrawList();
        drawList.PushClipRect(layout.origin, { layout.origin.x + size.x, layout.origin.y + size.y }, true);
        for (const TileSprite& sprite : m_animation->Sprites())
            DrawTile(drawList, sprite.tile, layout.Center(sprite.row, sprite.col), cellSize, sprite.scale);
        drawList.PopClipRect();
    }
    else
    {
        DrawCells(board, layout, hovered);
    }
    return swap;
}

std::optional<CellPair> BoardView::HandleInput(const Board& board, const Layout& layout)
{
    const ImVec2 mouse = ImGui::GetMousePos();
    if (ImGui::IsItemActivated())
        m_pressed = layout.CellAt(mouse);
    if (!m_pressed)
        return std::nullopt;

    if (ImGui::IsItemActive())
    {
        if (!ImGui::IsMousePosValid(&mouse))
            return std::nullopt;

        const ImVec2 start = ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Left];
        const float dx = mouse.x - start.x;
        const float dy = mouse.y - start.y;
        if (std::max(std::abs(dx), std::abs(dy)) < layout.cellSize * kDragDistance)
            return std::nullopt;

        // The direction matters, not the cell under the mouse: a fast drag may skip the neighbor.
        Cell target = *m_pressed;
        if (std::abs(dx) > std::abs(dy))
            target.col += dx > 0.0f ? 1 : -1;
        else
            target.row += dy > 0.0f ? 1 : -1;
        if (!board.Contains(target))
            return std::nullopt;

        const Cell from = *m_pressed;
        m_pressed.reset();
        m_selected.reset();
        return CellPair{ from, target };
    }

    // The button is released without a drag: a click, unless the mouse has moved away.
    const Cell clicked = *std::exchange(m_pressed, std::nullopt);
    if (layout.CellAt(mouse) != clicked)
        return std::nullopt;

    const std::optional<Cell> previous = std::exchange(m_selected, std::nullopt);
    if (previous && AreAdjacent(*previous, clicked))
        return CellPair{ *previous, clicked };
    if (previous != clicked)
        m_selected = clicked;
    return std::nullopt;
}

void BoardView::DrawCells(const Board& board, const Layout& layout, std::optional<Cell> hovered) const
{
    ImDrawList& drawList = *ImGui::GetWindowDrawList();
    const float cellSize = layout.cellSize;
    const float gap = cellSize * kCellGap;
    const float rounding = cellSize * kCellRounding;

    for (int row = 0; row < board.Rows(); ++row)
    {
        for (int col = 0; col < board.Cols(); ++col)
        {
            const Cell cell{ row, col };
            const ImVec2 topLeft = layout.TopLeft(static_cast<float>(row), static_cast<float>(col));
            const ImVec2 min{ topLeft.x + gap, topLeft.y + gap };
            const ImVec2 max{ topLeft.x + cellSize - gap, topLeft.y + cellSize - gap };
            const bool selected = cell == m_selected || cell == m_pressed;

            drawList.AddRectFilled(min, max, cell == hovered ? kHoveredCellColor : kCellColors[(row + col) % 2], rounding);
            if (selected)
                drawList.AddRect(min, max, kSelectionColor, rounding, cellSize * kOutlineThickness);

            const Tile tile = board.At(cell);
            if (!tile.IsEmpty())
            {
                const ImVec2 center = layout.Center(static_cast<float>(row), static_cast<float>(col));
                DrawTile(drawList, tile, center, cellSize, selected ? kSelectedScale : 1.0f);
            }
        }
    }
}
