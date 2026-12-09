#include "solver.hpp"

#include "grid.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <random>
#include <vector>

namespace {
struct SearchState {
  Grid grid;
  const std::vector<Vec2i>& candidates;
  Grid bestGrid;
  int bestTraps;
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

bool canKeepTrapAt(const Grid& grid, Vec2i position) {
  if (!checkCardinalGrass(grid, position.x, position.y)) {
    return false;
  }

  return std::all_of(cardinalOffsets.begin(), cardinalOffsets.end(), [&](const Vec2i& offset) {
    int nx = position.x + offset.x;
    int ny = position.y + offset.y;
    return !grid.inBounds(nx, ny) || grid.get(nx, ny) != Cell::Trap ||
           checkCardinalGrass(grid, nx, ny);
  });
}

void greedyFill(Grid& grid, std::vector<Vec2i>& candidates, std::mt19937& rng) {
  std::shuffle(candidates.begin(), candidates.end(), rng);
  for (const Vec2i& position : candidates) {
    if (grid.get(position.x, position.y) != Cell::Candidate) {
      continue;
    }

    grid.set(position.x, position.y, Cell::Trap);
    if (!canKeepTrapAt(grid, position)) {
      grid.set(position.x, position.y, Cell::Candidate);
    }
  }
}

void search(SearchState& state, std::size_t index, int currentTraps) {
  if (index == state.candidates.size()) {
    assert(isGridValid(state.grid));
    if (currentTraps > state.bestTraps) {
      state.bestTraps = currentTraps;
      state.bestGrid = state.grid;
    }
    return;
  }

  if (currentTraps + static_cast<int>(state.candidates.size() - index) <= state.bestTraps) {
    return;
  }

  Vec2i position = state.candidates[index];
  state.grid.set(position.x, position.y, Cell::Trap);
  if (canKeepTrapAt(state.grid, position)) {
    search(state, index + 1, currentTraps + 1);
  }
  state.grid.set(position.x, position.y, Cell::Candidate);

  search(state, index + 1, currentTraps);
}

void ruinRegion(Grid& grid, Vec2i center, int radius) {
  for (int dy = -radius; dy <= radius; ++dy) {
    for (int dx = -radius; dx <= radius; ++dx) {
      int nx = center.x + dx;
      int ny = center.y + dy;
      if (grid.inBounds(nx, ny) && grid.get(nx, ny) == Cell::Trap) {
        grid.set(nx, ny, Cell::Candidate);
      }
    }
  }
}
} // namespace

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

Grid solve(const Grid& grid, std::size_t heuristicThreshold) {
  std::vector<Vec2i> candidateCells;
  for (int y = 0; y < grid.height; ++y) {
    for (int x = 0; x < grid.width; ++x) {
      if (grid.get(x, y) == Cell::Candidate) {
        candidateCells.push_back(Vec2i{x, y});
      }
    }
  }

  Grid bestGrid = grid;
  if (candidateCells.size() <= heuristicThreshold) {
    SearchState state{grid, candidateCells, grid, 0};
    search(state, 0, 0);
    bestGrid = state.bestGrid;
  } else {
    std::random_device rd;
    std::mt19937 rng(rd());

    Grid currentGrid = grid;

    greedyFill(currentGrid, candidateCells, rng);
    int currentTraps = currentGrid.count(Cell::Trap);

    bestGrid = currentGrid;
    int bestTraps = currentTraps;
  }

  for (const Vec2i& position : candidateCells) {
    if (bestGrid.get(position.x, position.y) == Cell::Candidate) {
      bestGrid.set(position.x, position.y, Cell::Grass);
    }
  }
  return bestGrid;
}
