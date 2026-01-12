#pragma once

#include "cellular.h"

#include <cstddef>
#include <cstdint>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>

namespace ct_test {

namespace elementary {

enum class State : std::uint8_t {
  ZERO = 0,
  ONE = 1,
};

using Grid = ct::GridView<const State, 1>;

template <std::uint8_t N>
struct Rule {
  static State operator()(Grid grid, std::size_t x) noexcept {
    std::uint8_t value = 0;

    if (x > 0) {
      value += std::to_underlying(grid[x - 1]);
    }
    value *= 2;

    value += std::to_underlying(grid[x]);
    value *= 2;

    if (x + 1 < grid.extent(0)) {
      value += std::to_underlying(grid[x + 1]);
    }

    return static_cast<State>((N >> value) & 1U);
  }
};

template <std::uint8_t N>
using Automaton = ct::CellularAutomaton<State, Rule<N>, 1>;

inline void print(Grid grid, std::ostream& out) {
  for (std::size_t x = 0; x < grid.extent(0); ++x) {
    out << static_cast<int>(grid[x]);
  }
}

inline std::string to_string(Grid grid) {
  std::ostringstream ss;
  print(grid, ss);
  return std::move(ss).str();
}

} // namespace elementary

template <std::uint8_t N>
using Elementary = elementary::Automaton<N>;

using Rule110 = Elementary<110>;

} // namespace ct_test
