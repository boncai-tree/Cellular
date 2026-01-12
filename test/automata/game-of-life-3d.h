#pragma once

#include "cellular.h"

#include <cstddef>
#include <cstdint>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>

namespace ct_test {

namespace gol3d {

enum class State : std::uint8_t {
  DEAD,
  LIVE,
};

using Grid = ct::GridView<const State, 3>;

// Any live cell with between EL and ER live neighbors continues to live
//   on to the next generation; otherwise, the cell dies or expires.
// Any dead cell between FL and FR live neighbors becomes a live cell,
//   as if by fertilization.
template <std::uint32_t EL, std::uint32_t ER, std::uint32_t FL, std::uint32_t FR>
struct Rule {
  static State operator()(Grid grid, std::size_t x, std::size_t y, std::size_t z) noexcept {
    std::uint32_t live_neighbours = 0;

    for (std::ptrdiff_t dx = -1; dx <= 1; ++dx) {
      for (std::ptrdiff_t dy = -1; dy <= 1; ++dy) {
        for (std::ptrdiff_t dz = -1; dz <= 1; ++dz) {
          if (dx == 0 && dy == 0 && dz == 0) {
            continue;
          }

          const auto nx = static_cast<std::ptrdiff_t>(x) + dx;
          const auto ny = static_cast<std::ptrdiff_t>(y) + dy;
          const auto nz = static_cast<std::ptrdiff_t>(z) + dz;

          const auto size_x = static_cast<std::ptrdiff_t>(grid.extent(0));
          const auto size_y = static_cast<std::ptrdiff_t>(grid.extent(1));
          const auto size_z = static_cast<std::ptrdiff_t>(grid.extent(2));

          if (nx < 0 || ny < 0 || nz < 0) {
            continue;
          }
          if (nx >= size_x || ny >= size_y || nz >= size_z) {
            continue;
          }

          if (grid[nx, ny, nz] == State::LIVE) {
            ++live_neighbours;
          }
        }
      }
    }

    if (grid[x, y, z] == State::LIVE) {
      return (live_neighbours >= EL && live_neighbours <= ER) ? State::LIVE : State::DEAD;
    } else {
      return (live_neighbours >= FL && live_neighbours <= FR) ? State::LIVE : State::DEAD;
    }
  }
};

template <std::uint32_t EL, std::uint32_t ER, std::uint32_t FL, std::uint32_t FR>
using Automaton = ct::CellularAutomaton<State, Rule<EL, ER, FL, FR>, 3>;

inline void print(Grid grid, std::ostream& out) {
  for (std::size_t x = 0; x < grid.extent(0); ++x) {
    for (std::size_t y = 0; y < grid.extent(1); ++y) {
      for (std::size_t z = 0; z < grid.extent(2); ++z) {
        switch (grid[x, y, z]) {
        case State::DEAD:
          out << '.';
          break;
        case State::LIVE:
          out << '#';
          break;
        }
      }
      out << '|';
    }
    out << '\n';
  }
}

inline std::string to_string(Grid grid) {
  std::ostringstream ss;
  print(grid, ss);
  return std::move(ss).str();
}

} // namespace gol3d

using GameOfLife3D = gol3d::Automaton<5, 6, 4, 4>;

} // namespace ct_test
