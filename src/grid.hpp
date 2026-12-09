#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

struct Vec2i {
  int x;
  int y;
};

enum class Cell : std::uint8_t { Any, Grass, Candidate, Trap };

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

  [[nodiscard]] int count(Cell cellToSearchFor) const {
    return static_cast<int>(std::count(cells.begin(), cells.end(), cellToSearchFor));
  }

  void set(int x, int y, Cell cell) {
    assert(inBounds(x, y));

    cells[index(x, y)] = cell;
  }
};

char getCharForCell(Cell cell);

void printGrid(const Grid& grid);

Grid makeGrid(int width, int height, int padding, Cell innerCell, Cell outerCell);
