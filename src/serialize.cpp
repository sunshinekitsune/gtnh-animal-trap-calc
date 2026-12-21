#include "serialize.hpp"

#include "grid.hpp"

#include <cctype>
#include <charconv>
#include <cstddef>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace {
[[nodiscard]] bool parseSize(std::string_view sv, int& out) {
  if (sv.empty()) {
    return false;
  }
  const auto [ptr, ec] = std::from_chars(sv.data(), sv.data() + sv.size(), out);
  return ec == std::errc{} && ptr == sv.data() + sv.size();
}
} // namespace

std::string serializeGrid(const Grid& grid) {
  std::string out = std::to_string(grid.width) + 'x' + std::to_string(grid.height) + ':';
  out.reserve(out.size() + grid.cells.size());
  for (const Cell cell : grid.cells) {
    switch (cell) {
    case Cell::Obstacle:
      out.push_back('o');
      break;
    case Cell::Grass:
      out.push_back('g');
      break;
    case Cell::Candidate:
      out.push_back('c');
      break;
    case Cell::Trap:
      out.push_back('t');
      break;
    case Cell::Invalid:
      out.push_back('i');
      break;
    }
  }
  return out;
}

std::optional<Grid> deserializeGrid(std::string_view text) {
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0) {
    text.remove_prefix(1);
  }
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())) != 0) {
    text.remove_suffix(1);
  }

  const std::size_t x = text.find('x');
  const std::size_t c = text.find(':');
  if (x == std::string_view::npos || c == std::string_view::npos || x >= c) {
    return std::nullopt;
  }

  int w = 0;
  int h = 0;
  if (!parseSize(text.substr(0, x), w) || !parseSize(text.substr(x + 1, c - x - 1), h)) {
    return std::nullopt;
  }
  if (w < 5 || w > 64 || h < 5 || h > 64) {
    return std::nullopt;
  }

  const std::string_view body = text.substr(c + 1);
  const auto expectedCells = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
  if (body.size() != expectedCells) {
    return std::nullopt;
  }

  std::vector<Cell> cells;
  cells.reserve(expectedCells);
  for (const char ch : body) {
    switch (ch) {
    case 'o':
      cells.push_back(Cell::Obstacle);
      break;
    case 'g':
      cells.push_back(Cell::Grass);
      break;
    case 'c':
      cells.push_back(Cell::Candidate);
      break;
    case 't':
      cells.push_back(Cell::Trap);
      break;
    case 'i':
      cells.push_back(Cell::Invalid);
      break;
    default:
      return std::nullopt;
    }
  }

  return Grid{w, h, std::move(cells)};
}

void saveGridToFile(const Grid& grid, const std::string& path) {
  std::ofstream out(path);
  if (!out || !(out << serializeGrid(grid) << '\n')) {
    throw std::runtime_error("could not write " + path);
  }
}

Grid loadGridFromFile(const std::string& path) {
  std::ifstream in(path);
  if (!in) {
    throw std::runtime_error("could not open file " + path);
  }

  std::ostringstream buffer;
  buffer << in.rdbuf();
  auto grid = deserializeGrid(buffer.str());
  if (!grid) {
    throw std::runtime_error("invalid layout in file " + path);
  }
  return std::move(*grid);
}
