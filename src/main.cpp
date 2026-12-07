#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

// static_assert(__cplusplus == 201703L, "Not C++17");

enum class Cell : std::uint8_t { Any, Grass, Candidate, Trap };

struct Grid {
  int width;
  int height;
  std::vector<Cell> cells;

  [[nodiscard]] size_t index(int x, int y) const {
    size_t row = static_cast<size_t>(width) * static_cast<size_t>(y);
    return static_cast<size_t>(x) + row;
  }

  [[nodiscard]] Cell get(int x, int y) const {
    return cells[index(x, y)];
  }

  void set(int x, int y, Cell cell) {
    cells[index(x, y)] = cell;
  }
};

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

void printLayout(const std::vector<Cell>& cells, size_t cellsPerRow) {
  for (size_t i = 0; i < cells.size(); ++i) {
    Cell cell = cells[i];
    std::cout << getCharForCell(cell);
    if ((i + 1) % cellsPerRow == 0) {
      std::cout << '\n';
    } else {
      std::cout << ' ';
    }
  }
}

int main() {
  int width = 9;
  int height = 9;

  std::vector<Cell> cells(static_cast<size_t>(width * height), Cell::Grass);

  printLayout(cells, static_cast<size_t>(width));

  return 0;
}
