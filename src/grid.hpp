#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

struct Vec2i {
  int x;
  int y;

  [[nodiscard]] constexpr Vec2i operator+(Vec2i other) const noexcept {
    return Vec2i{x + other.x, y + other.y};
  }
};

enum class Cell : std::uint8_t { Obstacle, Grass, Candidate, Trap, Invalid };

class Grid {
public:
  int width;
  int height;
  std::vector<Cell> cells;

  [[nodiscard]] constexpr bool inBounds(int x, int y) const noexcept {
    return x >= 0 && y >= 0 && x < width && y < height;
  }

  [[nodiscard]] constexpr bool inBounds(Vec2i position) const noexcept {
    return inBounds(position.x, position.y);
  }

  [[nodiscard]] constexpr std::size_t index(int x, int y) const noexcept {
    assert(inBounds(x, y));
    return (static_cast<std::size_t>(y) * static_cast<std::size_t>(width)) +
           static_cast<std::size_t>(x);
  }

  [[nodiscard]] constexpr std::size_t index(Vec2i position) const noexcept {
    return index(position.x, position.y);
  }

  [[nodiscard]] Vec2i indexToVec2i(std::size_t cellIndex) const noexcept {
    assert(cellIndex < cells.size());

    const auto w = static_cast<std::size_t>(width);
    return Vec2i{static_cast<int>(cellIndex % w), static_cast<int>(cellIndex / w)};
  }

  [[nodiscard]] Cell get(int x, int y) const noexcept {
    return cells[index(x, y)];
  }

  [[nodiscard]] Cell get(Vec2i position) const noexcept {
    return get(position.x, position.y);
  }

  void set(int x, int y, Cell cell) noexcept {
    cells[index(x, y)] = cell;
  }
  void set(Vec2i position, Cell cell) noexcept {
    set(position.x, position.y, cell);
  }

  [[nodiscard]] int count(Cell cellToSearchFor) const noexcept {
    return static_cast<int>(std::count(cells.begin(), cells.end(), cellToSearchFor));
  }

  [[nodiscard]] int countArea(int minX, int minY, int maxX, int maxY, Cell cell) const noexcept {
    int i = 0;
    for (int y = minY; y <= maxY; ++y) {
      for (int x = minX; x <= maxX; ++x) {
        if (get(x, y) == cell) {
          ++i;
        }
      }
    }
    return i;
  }

  [[nodiscard]] int countArea(Vec2i min, Vec2i max, Cell cell) const noexcept {
    return countArea(min.x, min.y, max.x, max.y, cell);
  }
};

[[nodiscard]] Grid makeGrid(int width, int height, int padding, Cell innerCell, Cell outerCell);
