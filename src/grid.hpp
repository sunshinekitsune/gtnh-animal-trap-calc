#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <raylib.h>
#include <vector>

struct Vec2i {
  int x;
  int y;
};

enum class Cell : std::uint8_t { Obstacle, Grass, Candidate, Trap };

struct Grid {
  int width;
  int height;
  std::vector<Cell> cells;

  [[nodiscard]] constexpr bool inBounds(int x, int y) const noexcept {
    return x >= 0 && y >= 0 && x < width && y < height;
  }
  [[nodiscard]] constexpr bool inBounds(Vec2i position) const noexcept {
    return inBounds(position.x, position.y);
  }

  [[nodiscard]] constexpr std::size_t index(int x, int y) const {
    assert(inBounds(x, y));
    return (static_cast<std::size_t>(y) * static_cast<std::size_t>(width)) +
           static_cast<std::size_t>(x);
  }
  [[nodiscard]] constexpr std::size_t index(Vec2i position) const {
    return index(position.x, position.y);
  }

  [[nodiscard]] constexpr Vec2i indexToVec2i(std::size_t index) const {
    assert(index < cells.size());

    const auto w = static_cast<std::size_t>(width);
    return Vec2i{static_cast<int>(index % w), static_cast<int>(index / w)};
  }

  [[nodiscard]] Cell get(int x, int y) const {
    return cells[index(x, y)];
  }
  [[nodiscard]] Cell get(Vec2i position) const {
    return get(position.x, position.y);
  }

  void set(int x, int y, Cell cell) {
    cells[index(x, y)] = cell;
  }
  void set(Vec2i position, Cell cell) {
    set(position.x, position.y, cell);
  }

  [[nodiscard]] int count(Cell cellToSearchFor) const {
    return static_cast<int>(std::count(cells.begin(), cells.end(), cellToSearchFor));
  }

  [[nodiscard]] int countArea(int minx, int miny, int maxx, int maxy, Cell cell) const {
    int i = 0;
    for (int y = miny; y <= maxy; ++y) {
      for (int x = minx; x <= maxx; ++x) {
        if (get(x, y) == cell) {
          ++i;
        }
      }
    }
    return i;
  }
  [[nodiscard]] int countArea(Vec2i min, Vec2i max, Cell cell) const {
    return countArea(min.x, min.y, max.x, max.y, cell);
  }
};

char getCharForCell(Cell cell);

Color getColorForcell(Cell cell);

void printGrid(const Grid& grid);

Grid makeGrid(int width, int height, int padding, Cell innerCell, Cell outerCell);
