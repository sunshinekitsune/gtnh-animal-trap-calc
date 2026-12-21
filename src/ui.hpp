#pragma once

#include "grid.hpp"

#include <optional>
#include <raylib.h>

namespace UIColors {
// active grid colors
inline constexpr Color background{28, 28, 28, 255};
inline constexpr Color gridBorder{0, 0, 0, 255};
inline constexpr Color hoverHighlight{255, 255, 255, 67};

// cell colors
inline constexpr Color obstacle{180, 180, 180, 255};
inline constexpr Color grass{83, 127, 72, 255};
inline constexpr Color candidate{107, 149, 202, 255};
inline constexpr Color trap{103, 60, 13, 255};
inline constexpr Color invalid{255, 0, 0, 200};
inline constexpr Color unknown{255, 255, 0, 255};

// ui colors
inline constexpr Color badgeBg{46, 46, 52, 255};
inline constexpr Color textMuted{170, 170, 178, 255};
} // namespace UIColors

struct RectI {
  int x;
  int y;
  int width;
  int height;
};

[[nodiscard]] Color getColorForCell(Cell cell) noexcept;

[[nodiscard]] std::optional<Vec2i>
hoveredCell(const Grid& grid, RectI bounds, Vec2i mouse) noexcept;

void drawCell(const Grid& grid, RectI bounds, Vec2i position, Color color);
void drawGrid(const Grid& grid, RectI bounds);

[[nodiscard]] RectI centeredGridBounds(const Grid& grid, RectI area) noexcept;

void drawTopBar(int screenWidth, Cell activeBrush, int gridWidth, int gridHeight);
