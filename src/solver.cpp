#include "solver.hpp"

#include "grid.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <future>
#include <iostream>
#include <memory>
#include <random>
#include <thread>
#include <utility>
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

constexpr int requiredGrassCells = 5;

[[nodiscard]] bool canKeepTrapAt(const Grid& grid, Vec2i position) noexcept {
  if (countCardinalGrass(grid, position) < requiredGrassCells) {
    return false;
  }

  return std::all_of(
      cardinalOffsets.begin(), cardinalOffsets.end(), [&grid, position](const Vec2i& offset) {
        const Vec2i neighbor = position + offset;
        return !grid.inBounds(neighbor) || grid.get(neighbor) != Cell::Trap ||
               countCardinalGrass(grid, neighbor) >= requiredGrassCells;
      });
}

[[nodiscard]] int greedyFill(Grid& grid, std::vector<Vec2i>& candidates, std::mt19937& rng) {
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

void searchPlacements(SearchState& state, std::size_t index, int currentTraps) {
  if (index == state.candidates.size()) {
    assert(isGridValid(state.grid));
    if (currentTraps > state.bestTraps) {
      state.bestTraps = currentTraps;
      state.bestGrid = state.grid;
    }
    return;
  }

  const int remainingCandidates = static_cast<int>(state.candidates.size() - index);
  if (currentTraps + remainingCandidates <= state.bestTraps) {
    return;
  }

  const Vec2i position = state.candidates[index];
  state.grid.set(position, Cell::Trap);
  if (canKeepTrapAt(state.grid, position)) {
    searchPlacements(state, index + 1, currentTraps + 1);
  }

  state.grid.set(position, Cell::Candidate);

  searchPlacements(state, index + 1, currentTraps);
}

[[nodiscard]] int
ruinRegion(Grid& grid, const Grid& initialGrid, Vec2i center, int radius) noexcept {
  int trapsRemoved = 0;
  for (int dy = -radius; dy <= radius; ++dy) {
    for (int dx = -radius; dx <= radius; ++dx) {
      const int nx = center.x + dx;
      const int ny = center.y + dy;
      if (grid.inBounds(nx, ny) && grid.get(nx, ny) == Cell::Trap &&
          initialGrid.get(nx, ny) == Cell::Candidate) {
        grid.set(nx, ny, Cell::Candidate);
        ++trapsRemoved;
      }
    }
  }
  return trapsRemoved;
}

[[nodiscard]] int greedyFillRegion(
    Grid& grid, Vec2i center, int radius, std::vector<Vec2i>& localCandidates, std::mt19937& rng) {
  localCandidates.clear();
  for (int y = -radius; y <= radius; ++y) {
    for (int x = -radius; x <= radius; ++x) {
      const int nx = center.x + x;
      const int ny = center.y + y;
      if (grid.inBounds(nx, ny) && grid.get(nx, ny) == Cell::Candidate) {
        localCandidates.push_back({nx, ny});
      }
    }
  }
  return greedyFill(grid, localCandidates, rng);
}

[[nodiscard]] bool optimizePatch(Grid& grid, const std::vector<Vec2i>& patch) {
  Grid before = grid;
  int beforeTraps = 0;
  for (const Vec2i& position : patch) {
    if (grid.get(position) == Cell::Trap) {
      ++beforeTraps;
    }
    before.set(position, Cell::Candidate);
  }

  SearchState state{std::move(before), patch, grid, beforeTraps};
  searchPlacements(state, 0, 0);
  grid = std::move(state.bestGrid);
  return state.bestTraps > beforeTraps;
}

[[nodiscard]] Grid runSimulatedAnnealing(const Grid& initialGrid,
                                         std::vector<Vec2i>& candidates,
                                         int iterations,
                                         std::mt19937& rng) {
  Grid currentGrid = initialGrid;

  int currentTraps = initialGrid.count(Cell::Trap) + greedyFill(currentGrid, candidates, rng);

  Grid bestGrid = currentGrid;
  int bestTraps = currentTraps;

  constexpr int ruinRadius = 2;
  constexpr int refillRadius = ruinRadius + 2;
  constexpr std::size_t localWidth = (2 * refillRadius) + 1;
  constexpr std::size_t maxLocalCells = localWidth * localWidth;
  std::vector<Vec2i> localCandidates;
  localCandidates.reserve(maxLocalCells);

  std::uniform_int_distribution<std::size_t> pickIndex(0, candidates.size() - 1);
  std::uniform_real_distribution<double> pickProbability(0, 1);
  constexpr double startTemperature = 1.5;
  constexpr double endTemperature = 0.05;
  for (int i = 0; i < iterations; ++i) {
    const double progress = static_cast<double>(i) / static_cast<double>(iterations - 1);
    const double temperature =
        startTemperature * std::pow(endTemperature / startTemperature, progress);

    Grid attempt = currentGrid;
    const Vec2i center = candidates[pickIndex(rng)];
    const int removed = ruinRegion(attempt, initialGrid, center, ruinRadius);
    const int added = greedyFillRegion(attempt, center, refillRadius, localCandidates, rng);
    const int attemptTraps = currentTraps - removed + added;

    const int delta = attemptTraps - currentTraps;
    if (delta >= 0 || pickProbability(rng) < std::exp(static_cast<double>(delta) / temperature)) {
      currentGrid = std::move(attempt);
      currentTraps = attemptTraps;
      if (attemptTraps > bestTraps) {
        bestGrid = currentGrid;
        bestTraps = attemptTraps;
      }
    }
  }

  return bestGrid;
}

void collectWindowPatch(
    const Grid& initialGrid, int startX, int startY, int windowSize, std::vector<Vec2i>& patch) {
  patch.clear();
  for (int wy = startY; wy < startY + windowSize; ++wy) {
    for (int wx = startX; wx < startX + windowSize; ++wx) {
      if (initialGrid.get(wx, wy) == Cell::Candidate) {
        patch.push_back(Vec2i{wx, wy});
      }
    }
  }
}

[[nodiscard]] bool runPolishPass(Grid& grid,
                                 const Grid& initialGrid,
                                 int optimizationWindow,
                                 std::vector<Vec2i>& patch) {
  if (grid.width < optimizationWindow || grid.height < optimizationWindow) {
    return false;
  }

  bool improved = false;
  for (int y = 0; y <= grid.height - optimizationWindow; ++y) {
    for (int x = 0; x <= grid.width - optimizationWindow; ++x) {
      collectWindowPatch(initialGrid, x, y, optimizationWindow, patch);
      if (!patch.empty() && optimizePatch(grid, patch)) {
        improved = true;
      }
    }
  }
  return improved;
}

void polishWithSlidingWindow(Grid& grid, const Grid& initialGrid, int optimizationWindow = 4) {
  std::vector<Vec2i> patch;
  patch.reserve(static_cast<std::size_t>(optimizationWindow) *
                static_cast<std::size_t>(optimizationWindow));

  bool improved = true;
  while (improved) {
    improved = runPolishPass(grid, initialGrid, optimizationWindow, patch);
  }
}

[[nodiscard]] Grid
runHeuristicWorker(const Grid& grid, std::vector<Vec2i> candidates, int iterations) {
  std::random_device device;
  std::mt19937 rng(device());

  Grid result = runSimulatedAnnealing(grid, candidates, iterations, rng);
  polishWithSlidingWindow(result, grid);
  return result;
}

[[nodiscard]] Grid
runParallelSearch(const Grid& grid, const std::vector<Vec2i>& candidates, int annealingIterations) {
  constexpr unsigned int fallbackWorkers = 4;
  constexpr unsigned int maximumWorkers = 8;
  const unsigned int threads = std::thread::hardware_concurrency();
  const unsigned int workerCount =
      threads == 0 ? fallbackWorkers : std::min(threads, maximumWorkers);

  std::cout << "[solver] Launching " << workerCount << " worker threads\n";

  std::vector<std::future<Grid>> futures;
  futures.reserve(workerCount);
  for (unsigned int worker = 0; worker < workerCount; ++worker) {
    futures.push_back(std::async(std::launch::async, [&grid, &candidates, annealingIterations] {
      return runHeuristicWorker(grid, candidates, annealingIterations);
    }));
  }

  Grid bestGrid = futures.front().get();
  int bestTraps = bestGrid.count(Cell::Trap);
  for (std::size_t worker = 1; worker < futures.size(); ++worker) {
    Grid proposal = futures[worker].get();
    const int trapCount = proposal.count(Cell::Trap);
    if (trapCount > bestTraps) {
      bestTraps = trapCount;
      bestGrid = std::move(proposal);
    }
  }
  return bestGrid;
}

[[nodiscard]] Grid runExactSearch(const Grid& grid, const std::vector<Vec2i>& candidates) {
  SearchState state{grid, candidates, grid, 0};
  searchPlacements(state, 0, 0);
  return state.bestGrid;
}

} // namespace

Grid ExactSolver::solveGrid(const Grid& grid, const std::vector<Vec2i>& candidates) const {
  return runExactSearch(grid, candidates);
}

Grid HeuristicSolver::solveGrid(const Grid& grid, const std::vector<Vec2i>& candidates) const {
  return runParallelSearch(grid, candidates, iterations);
}

int countCardinalGrass(const Grid& grid, Vec2i position) noexcept {
  assert(grid.inBounds(position));
  int count = 0;
  for (const Vec2i offset : cardinalOffsets) {
    const Vec2i neighbor = position + offset;
    if (!grid.inBounds(neighbor)) {
      continue;
    }
    const Cell cell = grid.get(neighbor);
    if (cell == Cell::Grass || cell == Cell::Candidate) {
      ++count;
    }
  }
  return count;
}

bool isGridValid(const Grid& grid) noexcept {
  for (int y = 0; y < grid.height; ++y) {
    for (int x = 0; x < grid.width; ++x) {
      const Cell cell = grid.get(x, y);
      if (cell == Cell::Invalid ||
          (cell == Cell::Trap && countCardinalGrass(grid, {x, y}) < requiredGrassCells)) {
        return false;
      }
    }
  }
  return true;
}

bool setInvalidTraps(Grid& grid) noexcept {
  bool isValid = true;
  for (int yy = 0; yy < grid.height; ++yy) {
    for (int xx = 0; xx < grid.width; ++xx) {
      const Cell cell = grid.get(xx, yy);
      if (cell == Cell::Invalid) {
        isValid = false;
      } else if (cell == Cell::Trap && countCardinalGrass(grid, {xx, yy}) < requiredGrassCells) {
        grid.set(xx, yy, Cell::Invalid);
        isValid = false;
      }
    }
  }
  return isValid;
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

  std::cout << "[solver] Solving " << grid.width << 'x' << grid.height << " ("
            << candidateCells.size() << " candidates) via "
            << (candidateCells.size() <= heuristicThreshold ? "exact search" : "parallel SA+LNS")
            << '\n';

  std::unique_ptr<Solver> solver;
  if (candidateCells.size() <= heuristicThreshold) {
    solver = std::make_unique<ExactSolver>();
  } else {
    solver = std::make_unique<HeuristicSolver>(annealingIterations);
  }
  Grid bestGrid = solver->solveGrid(grid, candidateCells);

  for (const Vec2i& position : candidateCells) {
    if (bestGrid.get(position) == Cell::Candidate) {
      bestGrid.set(position, Cell::Grass);
    }
  }

  assert(bestGrid.count(Cell::Candidate) == 0);

  return bestGrid;
}
