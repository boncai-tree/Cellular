#pragma once

#include <array>
#include <cstddef>

namespace ct {

template <typename State, std::size_t D = 2>
class GridView;

template <typename State, typename Rule, std::size_t D = 2>
class CellularAutomaton {
public:
  CellularAutomaton(const std::array<std::size_t, D>& extents, std::size_t n_threads, Rule rule = {});

  CellularAutomaton(const CellularAutomaton&) = delete;
  CellularAutomaton& operator=(const CellularAutomaton&) = delete;

  GridView<State, D> grid() noexcept;

  GridView<const State, D> grid() const noexcept;

  void step();

private:
};

} // namespace ct
