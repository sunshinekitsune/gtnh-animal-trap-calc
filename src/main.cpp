#include "grid.hpp"
#include "solver.hpp"
#include "ui.hpp"

#include <chrono>
#include <future>
#include <optional>
#include <ratio>
#include <raylib.h>

struct SolveJob {
  std::future<Grid> future;
  std::chrono::steady_clock::time_point startTime;
};

int main() { // NOLINT(readability-function-cognitive-complexity)
  Grid inputGrid = makeGrid(12, 12, 2, Cell::Candidate, Cell::Obstacle);
  Grid solvedGrid = inputGrid;

  bool hasSolved = false;
  bool solvedOutdated = true;
  bool editedWhileSolving = false;
  double lastSolvedMS = 0.0;
  std::optional<SolveJob> activeSolve;

  SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
  InitWindow(1200, 720, "GTNH Animal Trap Calculator");
  SetWindowMinSize(600, 420);

  Cell brush = Cell::Obstacle;
  while (!WindowShouldClose()) {
    if (activeSolve &&
        activeSolve->future.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
      solvedGrid = activeSolve->future.get();
      lastSolvedMS = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() -
                                                               activeSolve->startTime)
                         .count();
      activeSolve.reset();
      hasSolved = true;
      solvedOutdated = editedWhileSolving;
    }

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

    constexpr int margin = 24;
    constexpr int gap = 24;
    constexpr int topOffset = 80;
    const int halfWidth = (GetScreenWidth() - (margin * 2) - gap) / 2;
    const int availHeight = GetScreenHeight() - topOffset - margin;

    const RectI leftArea{margin, topOffset, halfWidth, availHeight};
    const RectI rightArea{margin + halfWidth + gap, topOffset, halfWidth, availHeight};
    const RectI leftBounds = centeredGridBounds(inputGrid, leftArea);
    const RectI rightBounds = centeredGridBounds(solvedGrid, rightArea);

    const bool resetRequested = IsKeyPressed(KEY_R);
    if (resetRequested) {
      inputGrid = makeGrid(12, 12, 2, Cell::Candidate, Cell::Obstacle);
      solvedOutdated = true;
      editedWhileSolving = true;
    }

    const auto hovered = hoveredCell(inputGrid, leftBounds, {GetMouseX(), GetMouseY()});
    if (!resetRequested && hovered) {
      if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        inputGrid.set(*hovered, brush);
        solvedOutdated = true;
        editedWhileSolving = true;
      } else if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        inputGrid.set(*hovered, Cell::Obstacle);
        solvedOutdated = true;
        editedWhileSolving = true;
      }
    }

    if (IsKeyPressed(KEY_SPACE) && !activeSolve && isGridValid(inputGrid)) {
      editedWhileSolving = false;
      activeSolve = SolveJob{
          std::async(std::launch::async, [copy = inputGrid] { return solve(copy); }),
          std::chrono::steady_clock::now(),
      };
    }

    BeginDrawing();
    ClearBackground(UIColors::background);

    drawGrid(inputGrid, leftBounds);
    if (hovered) {
      drawCell(inputGrid, leftBounds, *hovered, UIColors::hoverHighlight);
    }
    drawGrid(solvedGrid, rightBounds);

    DrawText("LMB: paint   RMB: erase", leftArea.x, topOffset - 28, 20, RAYWHITE);
    if (hasSolved) {
      DrawText(
          TextFormat("Traps: %d  |  Time: %.1f ms", solvedGrid.count(Cell::Trap), lastSolvedMS),
          rightArea.x,
          topOffset - 28,
          20,
          RAYWHITE);
    } else {
      DrawText("...", rightArea.x, topOffset - 28, 20, RAYWHITE);
    }

    const bool inputValid = isGridValid(inputGrid);
    if (activeSolve || !hasSolved || solvedOutdated || !inputValid) {
      DrawRectangle(
          rightBounds.x, rightBounds.y, rightBounds.width, rightBounds.height, Color{0, 0, 0, 140});

      const char* msg = "Layout changed. Press SPACE to solve";
      Color msgColor = RAYWHITE;
      if (activeSolve) {
        msg = "Running solver...";
      } else if (!inputValid) {
        msg = "Invalid manual layout!";
        msgColor = UIColors::invalid;
      } else if (!hasSolved) {
        msg = "Press SPACE to solve";
      }

      constexpr int fontSize = 20;
      const int textWidth = MeasureText(msg, fontSize);
      DrawText(msg,
               rightBounds.x + ((rightBounds.width - textWidth) / 2),
               rightBounds.y + ((rightBounds.height - fontSize) / 2),
               fontSize,
               msgColor);
    }

    EndDrawing();
  }

  CloseWindow();
  return 0;
}
