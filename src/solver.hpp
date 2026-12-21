#pragma once

#include "grid.hpp"

#include <cstddef>
#include <vector>

class Solver {
public:
  virtual ~Solver() = default;
  [[nodiscard]] virtual Grid solveGrid(const Grid& grid,
                                       const std::vector<Vec2i>& candidates) const = 0;
};

class ExactSolver : public Solver {
public:
  [[nodiscard]] Grid solveGrid(const Grid& grid,
                               const std::vector<Vec2i>& candidates) const override;
};

class HeuristicSolver : public Solver {
public:
  explicit HeuristicSolver(int annealingIterations = 5000) noexcept
      : iterations(annealingIterations) {}

  [[nodiscard]] Grid solveGrid(const Grid& grid,
                               const std::vector<Vec2i>& candidates) const override;

private:
  int iterations;
};

[[nodiscard]] bool isGridValid(const Grid& grid) noexcept;

[[nodiscard]] Grid
solve(const Grid& grid, std::size_t heuristicThreshold = 20, int annealingIterations = 5000);

[[nodiscard]] int countCardinalGrass(const Grid& grid, Vec2i position) noexcept;
bool setInvalidTraps(Grid& grid) noexcept;
