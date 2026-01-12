#pragma once

#include "cellular.h"

#include <cstddef>
#include <cstdint>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>

namespace ct_test {

namespace gol {

enum class State : std::uint8_t {
  DEAD,
  LIVE,
};

using Grid = ct::GridView<const State>;

struct Rule {
  static State operator()(Grid grid, std::size_t x, std::size_t y) noexcept {
    std::uint32_t live_neighbours = 0;

    for (std::ptrdiff_t dx = -1; dx <= 1; ++dx) {
      for (std::ptrdiff_t dy = -1; dy <= 1; ++dy) {
        if (dx == 0 && dy == 0) {
          continue;
        }

        const auto nx = static_cast<std::ptrdiff_t>(x) + dx;
        const auto ny = static_cast<std::ptrdiff_t>(y) + dy;

        const auto size_x = static_cast<std::ptrdiff_t>(grid.extent(0));
        const auto size_y = static_cast<std::ptrdiff_t>(grid.extent(1));

        if (nx < 0 || ny < 0) {
          continue;
        }
        if (nx >= size_x || ny >= size_y) {
          continue;
        }

        if (grid[nx, ny] == State::LIVE) {
          ++live_neighbours;
        }
      }
    }

    if (live_neighbours == 2) {
      return grid[x, y];
    }
    if (live_neighbours == 3) {
      return State::LIVE;
    }
    return State::DEAD;
  }
};

using Automaton = ct::CellularAutomaton<State, Rule>;

inline void print(Grid grid, std::ostream& out) {
  for (std::size_t x = 0; x < grid.extent(0); ++x) {
    for (std::size_t y = 0; y < grid.extent(1); ++y) {
      switch (grid[x, y]) {
      case State::DEAD:
        out << '.';
        break;
      case State::LIVE:
        out << '#';
        break;
      }
    }
    out << '\n';
  }
}

inline std::string to_string(Grid grid) {
  std::ostringstream ss;
  print(grid, ss);
  return std::move(ss).str();
}

inline std::size_t population_count(Grid grid) {
  std::size_t count = 0;
  for (std::size_t x = 0; x < grid.extent(0); ++x) {
    for (std::size_t y = 0; y < grid.extent(1); ++y) {
      if (grid[x, y] == State::LIVE) {
        ++count;
      }
    }
  }
  return count;
}

} // namespace gol

using GameOfLife = gol::Automaton;

} // namespace ct_test
