#pragma once

#include "grid.hpp"

#include <cstddef>

[[nodiscard]] bool isGridValid(const Grid& grid) noexcept;

[[nodiscard]] Grid
solve(const Grid& grid, std::size_t heuristicThreshold = 20, int annealingIterations = 5000);
