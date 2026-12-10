#include "grid.hpp"
#include "solver.hpp"

#include <algorithm>
#include <cassert>
#include <raylib.h>

// static_assert(__cplusplus == 201703L, "Not C++17");

Color getColorForcell(Cell cell) {
  switch (cell) {
  case Cell::Obstacle:
    return Color{180, 180, 180, 255};
  case Cell::Grass:
    return Color{83, 127, 72, 255};
  case Cell::Candidate:
    return Color{107, 149, 202, 255};
  case Cell::Trap:
    return Color{103, 60, 13, 255};
  default:
    return Color{255, 0, 0, 255};
  }
}

void drawGrid(const Grid& grid, int posX, int posY, int width, int height) {
  if (grid.width <= 0 || grid.height <= 0 || width <= 0 || height <= 0) {
    return;
  }

  int cellWidth = width - 1;
  int cellHeight = height - 1;

  for (int i = 0; i < grid.width; ++i) {
    int startX = posX + ((i * cellWidth) / grid.width);
    int endX = posX + (((i + 1) * cellWidth) / grid.width);
    for (int j = 0; j < grid.height; ++j) {
      int startY = posY + ((j * cellHeight) / grid.height);
      int endY = posY + (((j + 1) * cellHeight) / grid.height);
      Cell cell = grid.get(i, j);
      DrawRectangle(startX, startY, endX - startX, endY - startY, getColorForcell(cell));
    }
  }

  constexpr Color borderColor{0, 0, 0, 255};
  for (int i = 0; i <= grid.width; ++i) {
    int x = posX + ((i * cellWidth) / grid.width);
    DrawRectangle(x, posY, 1, height, borderColor);
  }
  for (int j = 0; j <= grid.height; ++j) {
    int y = posY + ((j * cellHeight) / grid.height);
    DrawRectangle(posX, y, width, 1, borderColor);
  }
}

int main() {
  Grid grid = makeGrid(32, 32, 2, Cell::Candidate, Cell::Obstacle);
  Grid solvedGrid = solve(grid);

  SetConfigFlags(/*FLAG_MSAA_4X_HINT | */ FLAG_WINDOW_RESIZABLE);
  // SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
  InitWindow(800, 1000, "GTNH Animal Trap Calculator");
  SetWindowMinSize(400, 400);
  SetTargetFPS(60);

  while (!WindowShouldClose()) {
    const int screenWidth = GetScreenWidth();
    const int screenHeight = GetScreenHeight();

    const int width = static_cast<int>(static_cast<float>(screenWidth) * 0.9F);
    const int height = static_cast<int>(static_cast<float>(screenHeight) * 0.9F);

    const int cellSize =
        std::max(1, std::min(width / solvedGrid.width, height / solvedGrid.height));

    const int gridWidth = cellSize * solvedGrid.width;
    const int gridHeight = cellSize * solvedGrid.height;
    const int x = (screenWidth - gridWidth) / 2;
    const int y = (screenHeight - gridHeight) / 2;

    BeginDrawing();
    ClearBackground(Color{28, 28, 28, 255});
    drawGrid(solvedGrid, x, y, gridWidth, gridHeight);
    EndDrawing();
  }

  CloseWindow();

  /*Grid grid = makeGrid(4, 4, 1, Cell::Candidate, Cell::Grass);

  std::cout << "Input grid:\n";

  printGrid(grid);

  std::cout << "\nSolved grid:\n";

  std::chrono::time_point startTime = std::chrono::steady_clock::now();

  Grid solvedGrid = solve(grid);
  printGrid(solvedGrid);

  std::chrono::time_point endTime = std::chrono::steady_clock::now();

  std::cout << "\nTime elapsed: "
            << std::chrono::duration<double, std::milli>(endTime - startTime).count() << "ms\n";
  std::cout << "\nIs grid valid?: " << (isGridValid(solvedGrid) ? "Yes" : "No");
  std::cout << "\nTraps: " << solvedGrid.count(Cell::Trap);*/

  return 0;
}
