#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

// static_assert(__cplusplus == 201703L, "Not C++17");

struct Offset {
  int dx;
  int dy;
};

constexpr std::array cardinalOffsets{
    // up
    Offset{0, 1},
    Offset{0, 2},
    // down
    Offset{0, -1},
    Offset{0, -2},
    // right
    Offset{1, 0},
    Offset{2, 0},
    // left
    Offset{-1, 0},
    Offset{-2, 0},
};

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
    assert(inBounds(x, y));
    std::size_t row = static_cast<std::size_t>(width) * static_cast<std::size_t>(y);
    return static_cast<std::size_t>(x) + row;
  }

  [[nodiscard]] Cell get(int x, int y) const {
    assert(inBounds(x, y));
    return cells[index(x, y)];
  }

  [[nodiscard]] bool inBounds(int x, int y) const {
    return x >= 0 && y >= 0 && x < width && y < height;
  }

  void set(int x, int y, Cell cell) {
    assert(inBounds(x, y));
    cells[index(x, y)] = cell;
  }
};

bool checkCardinalGrass(const Grid& grid, int x, int y, int threshold = 5) {
  assert(grid.inBounds(x, y));
  assert(threshold > 0);

  int i = 0;
  for (const auto& offset : cardinalOffsets) {
    int ox = x + offset.dx;
    int oy = y + offset.dy;
    if (grid.inBounds(ox, oy)) {
      Cell cell = grid.get(ox, oy);
      if ((cell == Cell::Grass || cell == Cell::Candidate) && (++i == threshold)) {
        return true;
      }
    }
  }
  return false;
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

int main() {
  Grid grid = makeGrid(9, 9, 1, Cell::Candidate, Cell::Grass);

  printGrid(grid);

  return 0;
}
