#pragma once

#include "grid.hpp"

#include <cstddef>

bool isGridValid(const Grid& grid);

int countTraps(const Grid& grid);

Grid solve(const Grid& grid, std::size_t heuristicThreshold = 20);
