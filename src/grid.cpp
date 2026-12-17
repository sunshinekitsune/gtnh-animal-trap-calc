#include "grid.hpp"

#include <cassert>
#include <cstddef>
#include <vector>

Grid makeGrid(int width, int height, int padding, Cell innerCell, Cell outerCell) {
  assert(width > 0);
  assert(height > 0);
  assert(padding >= 0);

  const auto cellc = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
  Grid grid{
      width,
      height,
      std::vector<Cell>(cellc, outerCell),
  };

  for (int y = padding; y < grid.height - padding; ++y) {
    for (int x = padding; x < grid.width - padding; ++x) {
      grid.set(x, y, innerCell);
    }
  }

  return grid;
}
