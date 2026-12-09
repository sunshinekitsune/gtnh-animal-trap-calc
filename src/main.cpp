#include "grid.hpp"
#include "solver.hpp"

#include <chrono>
#include <iostream>
#include <ratio>

// static_assert(__cplusplus == 201703L, "Not C++17");

int main() {
  Grid grid = makeGrid(16, 16, 1, Cell::Candidate, Cell::Grass);

  std::cout << "Input grid:\n";

  printGrid(grid);

  std::cout << "\nSolved grid:\n";

  std::chrono::time_point startTime = std::chrono::steady_clock::now();

  Grid solvedGrid = solve(grid);
  printGrid(solvedGrid);

  std::chrono::time_point endTime = std::chrono::steady_clock::now();

  std::cout << "\nTime elapsed: "
            << std::chrono::duration<double, std::milli>(endTime - startTime).count() << "ms\n";
  std::cout << "\nIs grid valid?: " << (isGridValid(solvedGrid) ? "Yes" : "No");
  std::cout << "\nTraps: " << solvedGrid.count(Cell::Trap);

  return 0;
}
