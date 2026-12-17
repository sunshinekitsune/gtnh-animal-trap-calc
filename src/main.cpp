#include "grid.hpp"
#include "solver.hpp"

#include <algorithm>
#include <optional>
#include <raylib.h>

namespace {
[[nodiscard]] constexpr Color getColorForCell(Cell cell) noexcept {
  switch (cell) {
  case Cell::Obstacle:
    return Color{180, 180, 180, 255};
  case Cell::Grass:
    return Color{83, 127, 72, 255};
  case Cell::Candidate:
    return Color{107, 149, 202, 255};
  case Cell::Trap:
    return Color{103, 60, 13, 255};
  }
  return Color{255, 0, 0, 255};
}

struct RectI {
  int x;
  int y;
  int width;
  int height;
};

[[nodiscard]] RectI centeredGridBounds(const Grid& grid, Vec2i screenSize) noexcept {
  constexpr float screenFraction = 0.9F;
  const int availableWidth = static_cast<int>(static_cast<float>(screenSize.x) * screenFraction);
  const int availableHeight = static_cast<int>(static_cast<float>(screenSize.y) * screenFraction);
  const int cellSize =
      std::max(1, std::min(availableWidth / grid.width, availableHeight / grid.height));
  const int width = cellSize * grid.width;
  const int height = cellSize * grid.height;
  return {(screenSize.x - width) / 2, (screenSize.y - height) / 2, width, height};
}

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

[[nodiscard]] constexpr std::optional<Vec2i>
hoveredCell(const Grid& grid, RectI bounds, Vec2i mouse) noexcept {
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

  constexpr Color borderColor{0, 0, 0, 255};
  for (int column = 0; column <= grid.width; ++column) {
    const int x = gridLine(bounds.x, bounds.width, column, grid.width);
    DrawRectangle(x, bounds.y, 1, bounds.height, borderColor);
  }
  for (int row = 0; row <= grid.height; ++row) {
    const int y = gridLine(bounds.y, bounds.height, row, grid.height);
    DrawRectangle(bounds.x, y, bounds.width, 1, borderColor);
  }
}
} // namespace

int main() {
  constexpr int initialSize = 12;
  constexpr int resetSize = 32;
  constexpr int obstaclePadding = 2;
  constexpr Color backgroundColor{28, 28, 28, 255};
  constexpr Color highlightColor{255, 255, 255, 67};
  Grid grid = makeGrid(initialSize, initialSize, obstaclePadding, Cell::Candidate, Cell::Obstacle);

  SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
  InitWindow(800, 1000, "GTNH Animal Trap Calculator");
  SetWindowMinSize(400, 400);

  Cell brush = Cell::Obstacle;
  while (!WindowShouldClose()) {
    if (IsKeyPressed(KEY_ONE)) {
      brush = Cell::Obstacle;
    }
    if (IsKeyPressed(KEY_TWO)) {
      brush = Cell::Grass;
    }
    if (IsKeyPressed(KEY_THREE)) {
      brush = Cell::Candidate;
    }
    if (IsKeyPressed(KEY_FOUR)) {
      brush = Cell::Trap;
    }

    const bool resetRequested = IsKeyPressed(KEY_R);
    if (resetRequested) {
      grid = makeGrid(resetSize, resetSize, obstaclePadding, Cell::Candidate, Cell::Obstacle);
    }

    const RectI bounds = centeredGridBounds(grid, {GetScreenWidth(), GetScreenHeight()});
    const auto hovered = hoveredCell(grid, bounds, {GetMouseX(), GetMouseY()});
    if (!resetRequested && hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
      grid.set(*hovered, brush);
    }

    if (IsKeyPressed(KEY_SPACE) && isGridValid(grid)) {
      grid = solve(grid);
    }

    BeginDrawing();
    ClearBackground(backgroundColor);
    drawGrid(grid, bounds);
    if (hovered) {
      drawCell(grid, bounds, *hovered, highlightColor);
    }
    EndDrawing();
  }

  CloseWindow();
  return 0;
}
