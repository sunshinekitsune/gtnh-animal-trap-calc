# gtnh-animal-trap-calc
A C++17 animal trap layout optimizer for GregTech: New Horizons.


## Problem
In GTNH, Animal Traps only activate when at least 5 of their neighobring 8 cardinal blocks within distance 2 are grass. Packing maximum traps into arbitrary shapes with obstacles is a NP-hard problem. Optimal compaction in game is beneficial for players who want to play optimally when making farms to mass produce resources.


## Approach
For smaller boards with less than 21 candidates, I do an exact branch and bound search with upper bound and neighbor pruning.

For larger boards I do parallel multistart simulated annealing with 5x5 ruin and local refill followed by a 4x4 exact sliding window polish on the solved board.


## Example
Let's say in GregTech: New Horizons, you have a location you want to optimically pack animal traps such as this:

![Before Screenshot](docs/before.png)

I can copy the layout into the program and get a "solved," ideal layout:

![Program Screenshot](docs/program.png)

Then build it in the game:

![After Screenshot](docs/after.png)

How effecient!


## Concepts Used
I used modern C++17 concepts such as but not limited to `[[nodiscard]]`, `noexcept`, `constexpr`, `std::optional`, `std::string_view`, `std::from_chars`.

The grid is stored in a flat 1D buffer. For parallelization `std::async` and `std::future` make up a worker pool for non-blocking solving.

The graphics are rendered with Raylib using a custom side by side layout.

I use OOP and polymorphism with a Grid class and an abstract Solver class. ExactSolver and HeuristicSolver are subclasses.

Operator overloading is used for Vec2i::operator+ for neighboring offset math and Cell is an enum for tile states.

I use file I/O and exception handling to save the grid on program start and exit, as well as give the user a way to share it easily by copying the input grid layout to and from their clipboard.


## Keyboard Controls
* `[1][2][3][4]`: Select brush (`Obstacle`, `Grass`, `Candidate`, `Trap`)
* `[LMB]`: Paint
* `[RMB]`: Erase
* `[ARROW KEYS]`: Resize (`5×5` through `64×64`)
* `[R]` Reset
* `[SPACE]` Solve
* `[C]`: Copy layout to clipboard
* `[V]`: Paste layout from clipboard


## Build instructions

Requirements to build from source:
```
C++17 compiler (clang++ / g++ / MSVC)
CMake 3.25+ and Ninja
OpenGL 3.3+ capable GPU drivers
```

Compilation steps:

1. Configure CMake:
```powershell
# Debug
cmake --preset debug
cmake --build --preset debug
```

```powershell
# Release
cmake --preset release -DCMAKE_EXE_LINKER_FLAGS="-fuse-ld=lld -static -pthread"
cmake --build --preset release
```

2. Run:
```
./build/gtnh_animal_trap_calc.exe
```
