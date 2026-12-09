#include "grid.hpp"
#include "solver.hpp"

#include <iostream>

// static_assert(__cplusplus == 201703L, "Not C++17");

int main() {
  Grid grid = makeGrid(12, 12, 1, Cell::Candidate, Cell::Grass);

  std::cout << "Input grid:\n";

  printGrid(grid);

  std::cout << "\nSolved grid:\n";

  Grid solvedGrid = solve(grid);
  printGrid(solvedGrid);

  std::cout << "\nIs grid valid?: " << (isGridValid(solvedGrid) ? "Yes" : "No");
  std::cout << "\nTraps: " << countTraps(solvedGrid);

  return 0;
}
