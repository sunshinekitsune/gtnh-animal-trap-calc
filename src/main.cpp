#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

// static_assert(__cplusplus == 201703L, "Not C++17");

struct Vec2i {
  int x;
  int y;
};

constexpr std::array cardinalOffsets{
    // up
    Vec2i{0, 1},
    Vec2i{0, 2},
    // down
    Vec2i{0, -1},
    Vec2i{0, -2},
    // right
    Vec2i{1, 0},
    Vec2i{2, 0},
    // left
    Vec2i{-1, 0},
    Vec2i{-2, 0},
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

  [[nodiscard]] Vec2i indexToVec2i(std::size_t index) const {
    assert(index < static_cast<std::size_t>(width * height));

    const auto w = static_cast<std::size_t>(width);
    return Vec2i{static_cast<int>(index % w), static_cast<int>(index / w)};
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
    int ox = x + offset.x;
    int oy = y + offset.y;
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

bool isGridValid(const Grid& grid) {
  for (int y = 0; y < grid.height; ++y) {
    for (int x = 0; x < grid.width; ++x) {
      if (grid.get(x, y) == Cell::Trap && !checkCardinalGrass(grid, x, y)) {
        return false;
      }
    }
  }
  return true;
}

struct SearchState {
  Grid grid;
  const std::vector<Vec2i>& candidates;
  Grid bestGrid;
  int bestTraps;
};

void search(SearchState& state, std::size_t index, int currentTraps) {
  if (index == state.candidates.size()) {
    if (currentTraps > state.bestTraps && isGridValid(state.grid)) {
      state.bestTraps = currentTraps;
      state.bestGrid = state.grid;
    }
    return;
  }

  Vec2i position = state.candidates[index];
  state.grid.set(position.x, position.y, Cell::Trap);
  search(state, index + 1, currentTraps + 1);

  state.grid.set(position.x, position.y, Cell::Candidate);
  search(state, index + 1, currentTraps);
}

Grid solver(const Grid& grid) {
  std::vector<Vec2i> candidateCells;
  for (int y = 0; y < grid.height; ++y) {
    for (int x = 0; x < grid.width; ++x) {
      if (grid.get(x, y) == Cell::Candidate) {
        candidateCells.push_back(Vec2i{x, y});
      }
    }
  }

  SearchState state{grid, candidateCells, grid, 0};
  search(state, 0, 0);

  for (const Vec2i& position : candidateCells) {
    if (state.bestGrid.get(position.x, position.y) == Cell::Candidate) {
      state.bestGrid.set(position.x, position.y, Cell::Grass);
    }
  }

  return state.bestGrid;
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
  Grid grid = makeGrid(7, 7, 2, Cell::Candidate, Cell::Grass);

  std::cout << "Input grid:\n";

  printGrid(grid);

  std::cout << "\nSolved grid:\n";

  Grid solvedGrid = solver(grid);
  printGrid(solvedGrid);

  std::cout << "\nIs grid valid?: " << (isGridValid(solvedGrid) ? "Yes" : "No");

  return 0;
}
