#pragma once

#include "grid.hpp"

#include <optional>
#include <string>
#include <string_view>

[[nodiscard]] std::string serializeGrid(const Grid& grid);
[[nodiscard]] std::optional<Grid> deserializeGrid(std::string_view text);

void saveGridToFile(const Grid& grid, const std::string& path);
[[nodiscard]] Grid loadGridFromFile(const std::string& path);
