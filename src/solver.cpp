#include "solver.hpp"

#include "grid.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <future>
#include <random>
#include <thread>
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

int greedyFill(Grid& grid, std::vector<Vec2i>& candidates, std::mt19937& rng) {
  int trapsAdded = 0;
  std::shuffle(candidates.begin(), candidates.end(), rng);
  for (const Vec2i& position : candidates) {
    if (grid.get(position) != Cell::Candidate) {
      continue;
    }

    grid.set(position, Cell::Trap);
    if (canKeepTrapAt(grid, position)) {
      ++trapsAdded;
    } else {
      grid.set(position, Cell::Candidate);
    }
  }
  return trapsAdded;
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
  state.grid.set(position, Cell::Trap);
  if (canKeepTrapAt(state.grid, position)) {
    search(state, index + 1, currentTraps + 1);
  }
  state.grid.set(position, Cell::Candidate);

  search(state, index + 1, currentTraps);
}

int ruinRegion(Grid& grid, Vec2i center, int radius) {
  int trapsRemoved = 0;
  for (int dy = -radius; dy <= radius; ++dy) {
    for (int dx = -radius; dx <= radius; ++dx) {
      int nx = center.x + dx;
      int ny = center.y + dy;
      if (grid.inBounds(nx, ny) && grid.get(nx, ny) == Cell::Trap) {
        grid.set(nx, ny, Cell::Candidate);
        ++trapsRemoved;
      }
    }
  }
  return trapsRemoved;
}

int greedyFillRegion(
    Grid& grid, Vec2i center, int radius, std::vector<Vec2i>& localCandidates, std::mt19937& rng) {
  localCandidates.clear();
  for (int y = -radius; y <= radius; ++y) {
    for (int x = -radius; x <= radius; ++x) {
      int nx = center.x + x;
      int ny = center.y + y;
      if (grid.inBounds(nx, ny) && grid.get(nx, ny) == Cell::Candidate) {
        localCandidates.push_back(Vec2i{nx, ny});
      }
    }
  }
  return greedyFill(grid, localCandidates, rng);
}

bool optimize(Grid& grid, const std::vector<Vec2i>& patch) {
  Grid before = grid;
  int beforeTraps = 0;
  for (const Vec2i& position : patch) {
    if (grid.get(position) == Cell::Trap) {
      beforeTraps++;
    }
    grid.set(position, Cell::Candidate);
  }

  SearchState state{grid, patch, before, beforeTraps};
  search(state, 0, 0);
  grid = state.bestGrid;
  return state.bestTraps > beforeTraps;
}

Grid runSimulatedAnnealing(const Grid& initialGrid,
                           std::vector<Vec2i>& candidates,
                           int iterations,
                           std::mt19937& rng) {
  Grid currentGrid = initialGrid;

  greedyFill(currentGrid, candidates, rng);
  int currentTraps = currentGrid.count(Cell::Trap);

  Grid bestGrid = currentGrid;
  int bestTraps = currentTraps;

  constexpr int ruinRadius = 2;
  constexpr std::size_t localWidth = (2 * (ruinRadius + 2)) + 1;
  constexpr std::size_t maxLocalCells = localWidth * localWidth;
  std::vector<Vec2i> localCandidates;
  localCandidates.reserve(maxLocalCells);

  std::uniform_int_distribution<std::size_t> pickIndex(0, candidates.size() - 1);
  std::uniform_real_distribution<double> pickProbability(0, 1);
  double startTemperature = 1.5;
  double endTemperature = 0.05;
  for (int i = 0; i < iterations; ++i) {
    double progress = static_cast<double>(i) / static_cast<double>(iterations - 1);
    double temperature = startTemperature * std::pow(endTemperature / startTemperature, progress);

    Grid attempt = currentGrid;
    Vec2i center = candidates[pickIndex(rng)];
    int removed = ruinRegion(attempt, center, ruinRadius);
    int added = greedyFillRegion(attempt, center, ruinRadius + 2, localCandidates, rng);
    int attemptTraps = currentTraps - removed + added;

    int delta = attemptTraps - currentTraps;
    if (delta >= 0 || pickProbability(rng) < std::exp(static_cast<double>(delta) / temperature)) {
      currentGrid = attempt;
      currentTraps = attemptTraps;
      if (attemptTraps > bestTraps) {
        bestGrid = attempt;
        bestTraps = attemptTraps;
      }
    }
  }

  return bestGrid;
}

void collectWindowPatch(
    Grid& grid, int startX, int startY, int windowSize, std::vector<Vec2i>& patch) {
  patch.clear();
  for (int wy = startY; wy < startY + windowSize; ++wy) {
    for (int wx = startX; wx < startX + windowSize; ++wx) {
      Cell c = grid.get(wx, wy);
      if (c == Cell::Trap || c == Cell::Candidate) {
        patch.push_back(Vec2i{wx, wy});
      }
    }
  }
}

bool runPolishPass(Grid& grid, int optimizationWindow, std::vector<Vec2i>& patch) {
  if (grid.width < optimizationWindow || grid.height < optimizationWindow) {
    return false;
  }

  bool improved = false;
  for (int y = 0; y <= grid.height - optimizationWindow; ++y) {
    for (int x = 0; x <= grid.width - optimizationWindow; ++x) {
      collectWindowPatch(grid, x, y, optimizationWindow, patch);
      if (!patch.empty() && optimize(grid, patch)) {
        improved = true;
      }
    }
  }
  return improved;
}

void polishWithSlidingWindow(Grid& grid, int optimizationWindow = 4) {
  std::vector<Vec2i> patch;
  patch.reserve(static_cast<std::size_t>(optimizationWindow) *
                static_cast<std::size_t>(optimizationWindow));

  bool improved = true;
  while (improved) {
    improved = runPolishPass(grid, optimizationWindow, patch);
  }
}

Grid runHeuristicWorker(const Grid& grid, std::vector<Vec2i> candidates, int iterations) {
  std::random_device device;
  std::mt19937 rng(device());

  Grid result = runSimulatedAnnealing(grid, candidates, iterations, rng);
  polishWithSlidingWindow(result);
  return result;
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

Grid solve(const Grid& grid, std::size_t heuristicThreshold, int annealingIterations) {
  assert(isGridValid(grid));
  assert(annealingIterations > 1);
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
    unsigned int threads = std::thread::hardware_concurrency();
    unsigned int iterations = threads == 0 ? 4 : static_cast<unsigned int>(std::min(threads, 8U));
    std::vector<std::future<Grid>> futures;
    futures.reserve(iterations);
    for (unsigned int i = 0; i < iterations; ++i) {
      futures.push_back(std::async(std::launch::async, [&] {
        return runHeuristicWorker(grid, candidateCells, annealingIterations);
      }));
    }

    int bestTraps = -1;
    for (std::future<Grid>& future : futures) {
      Grid proposal = future.get();
      int traps = proposal.count(Cell::Trap);
      if (traps > bestTraps) {
        bestTraps = traps;
        bestGrid = proposal;
      }
    }
  }

  for (const Vec2i& position : candidateCells) {
    if (bestGrid.get(position) == Cell::Candidate) {
      bestGrid.set(position, Cell::Grass);
    }
  }
  return bestGrid;
}
