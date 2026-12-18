#include "grid.hpp"
#include "solver.hpp"
#include "ui.hpp"

#include <raylib.h>

int main() {
  Grid grid = makeGrid(12, 12, 2, Cell::Candidate, Cell::Obstacle);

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
      grid = makeGrid(12, 12, 2, Cell::Candidate, Cell::Obstacle);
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
    ClearBackground(UIColors::background);
    drawGrid(grid, bounds);
    if (hovered) {
      drawCell(grid, bounds, *hovered, UIColors::hoverHighlight);
    }
    EndDrawing();
  }

  CloseWindow();
  return 0;
}
