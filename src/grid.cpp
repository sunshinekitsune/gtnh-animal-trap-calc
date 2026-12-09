#include "grid.hpp"

#include <cassert>
#include <cstddef>
#include <iostream>
#include <raylib.h>
#include <vector>

char getCharForCell(Cell cell) {
  switch (cell) {
  case Cell::Obstacle:
    return 'O';
  case Cell::Grass:
    return 'G';
  case Cell::Candidate:
    return 'C';
  case Cell::Trap:
    return 'T';
  default:
    return '?';
  }
}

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

void printGrid(const Grid& grid) {
  for (int y = 0; y < grid.height; ++y) {
    for (int x = 0; x < grid.width; ++x) {
      std::cout << getCharForCell(grid.get(x, y));
      if (x + 1 < grid.width) {
        std::cout << " ";
      }
    }
    std::cout << "\n";
  }
}

Grid makeGrid(int width, int height, int padding, Cell innerCell, Cell outerCell) {
  assert(width > 0);
  assert(height > 0);
  assert(padding >= 0);

  Grid grid{
      width,
      height,
      std::vector<Cell>(static_cast<std::size_t>(width) * static_cast<std::size_t>(height),
                        outerCell),
  };

  for (int y = padding; y < grid.height - padding; ++y) {
    for (int x = padding; x < grid.width - padding; ++x) {
      grid.set(x, y, innerCell);
    }
  }

  return grid;
}
