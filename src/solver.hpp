#pragma once

#include "grid.hpp"

#include <cstddef>

bool isGridValid(const Grid& grid);

Grid solve(const Grid& grid, std::size_t heuristicThreshold = 20, int annealingIterations = 5000);
