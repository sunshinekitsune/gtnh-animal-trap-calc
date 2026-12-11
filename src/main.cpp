#include "grid.hpp"
#include "solver.hpp"

#include <algorithm>
#include <optional>
#include <raylib.h>

// static_assert(__cplusplus == 201703L, "Not C++17");

Color getColorForCell(Cell cell) {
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

struct RectI {
  int x;
  int y;
  int width;
  int height;
};

RectI cellToRectI(const Grid& grid, Vec2i cellPos, int posX, int posY, int width, int height) {
  const int spanX = width - 1;
  const int spanY = height - 1;
  const int startX = posX + ((cellPos.x * spanX) / grid.width);
  const int endX = posX + (((cellPos.x + 1) * spanX) / grid.width);
  const int startY = posY + ((cellPos.y * spanY) / grid.height);
  const int endY = posY + (((cellPos.y + 1) * spanY) / grid.height);
  return RectI{
      startX,
      startY,
      endX - startX,
      endY - startY,
  };
}

std::optional<Vec2i> mouseToGridCellPos(
    const Grid& grid, int mouseX, int mouseY, int posX, int posY, int width, int height) {
  if (width <= 1 || height <= 1 || mouseX < posX || mouseX >= posX + width || mouseY < posY ||
      mouseY >= posY + height) {
    return std::nullopt;
  }

  mouseX -= posX;
  mouseY -= posY;
  const int spanX = width - 1;
  const int spanY = height - 1;

  return Vec2i{
      std::min((((mouseX + 1) * grid.width) - 1) / spanX, grid.width - 1),
      std::min((((mouseY + 1) * grid.height) - 1) / spanY, grid.height - 1),
  };
}

void drawGrid(const Grid& grid, int posX, int posY, int width, int height) {
  if (grid.width <= 1 || grid.height <= 1 || width <= 1 || height <= 1) {
    return;
  }

  const int spanX = width - 1;
  const int spanY = height - 1;

  for (int i = 0; i < grid.width; ++i) {
    const int startX = posX + ((i * spanX) / grid.width);
    const int endX = posX + (((i + 1) * spanX) / grid.width);
    for (int j = 0; j < grid.height; ++j) {
      const int startY = posY + ((j * spanY) / grid.height);
      const int endY = posY + (((j + 1) * spanY) / grid.height);
      Cell cell = grid.get(i, j);
      DrawRectangle(startX, startY, endX - startX, endY - startY, getColorForCell(cell));
    }
  }

  constexpr Color borderColor{0, 0, 0, 255};
  for (int i = 0; i <= grid.width; ++i) {
    const int x = posX + ((i * spanX) / grid.width);
    DrawRectangle(x, posY, 1, height, borderColor);
  }
  for (int j = 0; j <= grid.height; ++j) {
    const int y = posY + ((j * spanY) / grid.height);
    DrawRectangle(posX, y, width, 1, borderColor);
  }
}

int main() {
  Grid grid = makeGrid(12, 12, 2, Cell::Candidate, Cell::Obstacle);

  SetConfigFlags(/*FLAG_MSAA_4X_HINT | */ FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
  // SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
  InitWindow(800, 1000, "GTNH Animal Trap Calculator");
  SetWindowMinSize(400, 400);

  Cell brush = Cell::Obstacle;

  while (!WindowShouldClose()) {
    const int screenWidth = GetScreenWidth();
    const int screenHeight = GetScreenHeight();
    const int mouseX = GetMouseX();
    const int mouseY = GetMouseY();

    const int width = static_cast<int>(static_cast<float>(screenWidth) * 0.9F);
    const int height = static_cast<int>(static_cast<float>(screenHeight) * 0.9F);
    const int cellSize = std::max(1, std::min(width / grid.width, height / grid.height));
    const int gridWidth = cellSize * grid.width;
    const int gridHeight = cellSize * grid.height;
    const int x = (screenWidth - gridWidth) / 2;
    const int y = (screenHeight - gridHeight) / 2;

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

    const auto hovered = mouseToGridCellPos(grid, mouseX, mouseY, x, y, gridWidth, gridHeight);
    if (hovered) {
      if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        grid.set(*hovered, brush);
      }
    }

    if (IsKeyPressed(KEY_R)) {
      grid = makeGrid(32, 32, 2, Cell::Candidate, Cell::Obstacle);
    }

    if (IsKeyPressed(KEY_SPACE) && isGridValid(grid)) {
      grid = solve(grid);
    }

    BeginDrawing();
    ClearBackground(Color{28, 28, 28, 255});
    drawGrid(grid, x, y, gridWidth, gridHeight);
    if (hovered) {
      const RectI r = cellToRectI(grid, *hovered, x, y, gridWidth, gridHeight);
      DrawRectangle(r.x, r.y, r.width, r.height, Color{255, 255, 255, 67});
    }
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
