#include "ui.hpp"

#include "grid.hpp"

#include <algorithm>
#include <array>
#include <optional>
#include <raylib.h>

namespace {
[[nodiscard]] constexpr int gridLine(int origin, int extent, int line, int cellCount) noexcept {
  return origin + ((line * (extent - 1)) / cellCount);
}

[[nodiscard]] constexpr RectI cellBounds(const Grid& grid, RectI bounds, Vec2i position) noexcept {
  const int left = gridLine(bounds.x, bounds.width, position.x, grid.width);
  const int right = gridLine(bounds.x, bounds.width, position.x + 1, grid.width);
  const int top = gridLine(bounds.y, bounds.height, position.y, grid.height);
  const int bottom = gridLine(bounds.y, bounds.height, position.y + 1, grid.height);
  return {left, top, right - left, bottom - top};
}

[[nodiscard]] constexpr int cellAtPixel(int pixel, int extent, int cellCount) noexcept {
  return std::min((((pixel + 1) * cellCount) - 1) / (extent - 1), cellCount - 1);
}
} // namespace

Color getColorForCell(Cell cell) noexcept {
  switch (cell) {
  case Cell::Obstacle:
    return UIColors::obstacle;
  case Cell::Grass:
    return UIColors::grass;
  case Cell::Candidate:
    return UIColors::candidate;
  case Cell::Trap:
    return UIColors::trap;
  case Cell::Invalid:
    return UIColors::invalid;
  }
  return UIColors::unknown;
}

std::optional<Vec2i> hoveredCell(const Grid& grid, RectI bounds, Vec2i mouse) noexcept {
  const int x = mouse.x - bounds.x;
  const int y = mouse.y - bounds.y;
  if (bounds.width <= 1 || bounds.height <= 1 || x < 0 || x >= bounds.width || y < 0 ||
      y >= bounds.height) {
    return std::nullopt;
  }

  return Vec2i{
      cellAtPixel(x, bounds.width, grid.width),
      cellAtPixel(y, bounds.height, grid.height),
  };
}

void drawCell(const Grid& grid, RectI bounds, Vec2i position, Color color) {
  const RectI rectangle = cellBounds(grid, bounds, position);
  DrawRectangle(rectangle.x, rectangle.y, rectangle.width, rectangle.height, color);
}

void drawGrid(const Grid& grid, RectI bounds) {
  if (grid.width <= 1 || grid.height <= 1 || bounds.width <= 1 || bounds.height <= 1) {
    return;
  }

  for (int y = 0; y < grid.height; ++y) {
    for (int x = 0; x < grid.width; ++x) {
      const Cell cell = grid.get(x, y);
      drawCell(grid, bounds, {x, y}, getColorForCell(cell));
    }
  }

  for (int column = 0; column <= grid.width; ++column) {
    const int x = gridLine(bounds.x, bounds.width, column, grid.width);
    DrawRectangle(x, bounds.y, 1, bounds.height, UIColors::gridBorder);
  }
  for (int row = 0; row <= grid.height; ++row) {
    const int y = gridLine(bounds.y, bounds.height, row, grid.height);
    DrawRectangle(bounds.x, y, bounds.width, 1, UIColors::gridBorder);
  }
}

RectI centeredGridBounds(const Grid& grid, RectI area) noexcept {
  const int cellSize = std::max(1, std::min(area.width / grid.width, area.height / grid.height));
  const int w = cellSize * grid.width;
  const int h = cellSize * grid.height;
  return {
      area.x + ((area.width - w) / 2),
      area.y + ((area.height - h) / 2),
      w,
      h,
  };
}

void drawTopBar(int screenWidth, Cell activeBrush, int gridWidth, int gridHeight) {
  struct BrushBadge {
    Cell cell;
    const char* label;
  };

  constexpr std::array<BrushBadge, 4> badges{
      {
          {Cell::Obstacle, "[1] Obstacle"},
          {Cell::Grass, "[2] Grass"},
          {Cell::Candidate, "[3] Candidate"},
          {Cell::Trap, "[4] Trap"},
      },
  };

  constexpr int mx = 24;
  constexpr int r1y = 10;
  constexpr int bh = 32;
  constexpr int bf = 20;
  constexpr int ss = 14;
  int cx = mx;

  for (const BrushBadge& badge : badges) {
    const int textW = MeasureText(badge.label, bf);
    const int badgeW = ss + textW + 22;

    DrawRectangle(cx, r1y, badgeW, bh, UIColors::badgeBg);
    DrawRectangle(cx + 6, r1y + ((bh - ss) / 2), ss, ss, getColorForCell(badge.cell));
    DrawText(badge.label, cx + 12 + ss, r1y + ((bh - bf) / 2), bf, RAYWHITE);

    if (badge.cell == activeBrush) {
      DrawRectangleLinesEx(
          Rectangle{
              static_cast<float>(cx),
              static_cast<float>(r1y),
              static_cast<float>(badgeW),
              static_cast<float>(bh),
          },
          2.0F,
          RAYWHITE);
    }
    cx += badgeW + 8;
  }

  const char* sizeText = TextFormat("Layout Size: %dx%d", gridWidth, gridHeight);
  const int sizeW = MeasureText(sizeText, 20);
  DrawText(sizeText, screenWidth - mx - sizeW, r1y + 5, 20, RAYWHITE);

  DrawText("[ARROW KEYS] Resize  |  [SPACE] Solve  |  [R] Reset  |  [C] Copy  |  [V] Paste",
           mx,
           r1y + bh + 8,
           20,
           UIColors::textMuted);
}
