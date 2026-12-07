#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

// static_assert(__cplusplus == 201703L, "Not C++17");

enum class Cell : std::uint8_t { Any, Grass, Candidate, Trap };

char getCharForCell(Cell cell) {
  switch (cell) {
  case Cell::Any:
    return 'A';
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

struct Grid {
  int width;
  int height;
  std::vector<Cell> cells;

  [[nodiscard]] std::size_t index(int x, int y) const {
    std::size_t row = static_cast<std::size_t>(width) * static_cast<std::size_t>(y);
    return static_cast<std::size_t>(x) + row;
  }

  [[nodiscard]] Cell get(int x, int y) const {
    return cells[index(x, y)];
  }

  void set(int x, int y, Cell cell) {
    cells[index(x, y)] = cell;
  }
};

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

int main() {
  int width = 5;
  int height = 5;

  Grid grid{
      width,
      height,
      std::vector<Cell>(
          static_cast<std::size_t>(width) * static_cast<std::size_t>(height), Cell::Grass
      ),
  };

  printGrid(grid);

  return 0;
}
