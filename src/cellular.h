#pragma once

#include <array>
#include <concepts>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace ct {

template <typename State, std::size_t D = 2>
class GridView {
  template <typename, std::size_t>
  friend class GridView;

public:
  GridView(State* data, const std::array<std::size_t, D>& extents)
      : data_(data)
      , extents_(extents) {}

  operator GridView<const State, D>() const noexcept {
    return GridView<const State, D>(data_, extents_);
  }

  std::size_t extent(std::size_t dim) const noexcept {
    return extents_[dim];
  }

  State& operator[](const std::array<std::size_t, D>& indices) const noexcept {
    return data_[compute_index(indices)];
  }

  template <typename... Indices>
    requires (sizeof...(Indices) == D)
  State& operator[](Indices... indices) const noexcept {
    return (*this)[std::array<std::size_t, D>{static_cast<std::size_t>(indices)...}];
  }

private:
  std::size_t compute_index(const std::array<std::size_t, D>& indices) const noexcept {
    std::size_t index = 0;
    std::size_t multiplier = 1;
    for (std::size_t i = D; i > 0; --i) {
      index += indices[i - 1] * multiplier;
      multiplier *= extents_[i - 1];
    }
    return index;
  }

  State* data_;
  std::array<std::size_t, D> extents_;
};

template <typename Rule, typename State, std::size_t D, std::size_t... Is>
constexpr bool is_valid_rule_helper(std::index_sequence<Is...>) {
  return requires (Rule rule, GridView<const State, D> grid) {
    { std::invoke(rule, grid, Is...) } -> std::same_as<State>;
  };
}

template <typename Rule, typename State, std::size_t D>
concept ValidRule = is_valid_rule_helper<Rule, State, D>(std::make_index_sequence<D>{});

template <typename State, typename Rule, std::size_t D = 2>
  requires ValidRule<Rule, State, D>
class CellularAutomaton {
  using GridType = std::vector<State>;

public:
  CellularAutomaton(const std::array<std::size_t, D>& extents, std::size_t n_threads, Rule rule = {})
      : extents_(extents)
      , n_threads_(n_threads)
      , rule_(std::move(rule))
      , generation_(0)
      , completed_threads_(0) {
    std::size_t total_size = 1;
    for (std::size_t extent : extents) {
      total_size *= extent;
    }
    current_grid_.resize(total_size);
    next_grid_.resize(total_size);

    std::size_t n_workers = std::min(n_threads_, total_size);
    threads_.reserve(n_workers);

    std::size_t base_chunk_size = total_size / n_workers;
    std::size_t threads_with_extra = total_size % n_workers;
    std::size_t start = 0;

    for (std::size_t t = 0; t < n_workers; ++t) {
      std::size_t chunk_size = base_chunk_size;
      if (t < threads_with_extra) {
        chunk_size += 1;
      }
      std::size_t end = start + chunk_size;

      threads_.emplace_back([this, start, end](std::stop_token stoken) {
        worker_thread(stoken, start, end);
      });

      start = end;
    }
  }

  ~CellularAutomaton() {
    for (auto& thread : threads_) {
      thread.request_stop();
    }
    {
      std::lock_guard<std::mutex> lock(mutex_);
      cv_workers_.notify_all();
    }
  }

  CellularAutomaton(const CellularAutomaton&) = delete;
  CellularAutomaton& operator=(const CellularAutomaton&) = delete;

  GridView<State, D> grid() noexcept {
    return GridView<State, D>(current_grid_.data(), extents_);
  }

  GridView<const State, D> grid() const noexcept {
    return GridView<const State, D>(current_grid_.data(), extents_);
  }

  void step() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      completed_threads_ = 0;
      ++generation_;
    }
    cv_workers_.notify_all();

    std::unique_lock<std::mutex> lock(mutex_);
    cv_main_.wait(lock, [this]() {
      return completed_threads_ == threads_.size();
    });
    lock.unlock();

    std::swap(current_grid_, next_grid_);
  }

private:
  void worker_thread(std::stop_token stoken, std::size_t start, std::size_t end) {
    std::size_t local_generation = 0;

    while (true) {
      std::unique_lock<std::mutex> lock(mutex_);
      cv_workers_.wait(lock, [this, local_generation, &stoken]() {
        return generation_ > local_generation || stoken.stop_requested();
      });

      if (stoken.stop_requested()) {
        return;
      }

      local_generation = generation_;
      lock.unlock();

      process_range(start, end);

      {
        std::lock_guard<std::mutex> guard(mutex_);
        ++completed_threads_;
      }
      cv_main_.notify_all();
    }
  }

  void process_range(std::size_t start, std::size_t end) {
    GridView<const State, D> old_grid(current_grid_.data(), extents_);

    for (std::size_t linear_idx = start; linear_idx < end; ++linear_idx) {
      auto indices = linear_to_indices(linear_idx);
      next_grid_[linear_idx] = apply_rule(old_grid, indices, std::make_index_sequence<D>{});
    }
  }

  std::array<std::size_t, D> linear_to_indices(std::size_t linear_idx) const {
    std::array<std::size_t, D> indices;
    for (std::size_t i = D; i > 0; --i) {
      indices[i - 1] = linear_idx % extents_[i - 1];
      linear_idx /= extents_[i - 1];
    }
    return indices;
  }

  template <std::size_t... Is>
  State
  apply_rule(GridView<const State, D> grid, const std::array<std::size_t, D>& indices, std::index_sequence<Is...>) {
    return rule_(grid, indices[Is]...);
  }

  std::array<std::size_t, D> extents_;
  std::size_t n_threads_;
  Rule rule_;
  GridType current_grid_;
  GridType next_grid_;

  std::mutex mutex_;
  std::condition_variable cv_workers_;
  std::condition_variable cv_main_;
  std::size_t generation_;
  std::size_t completed_threads_;
  std::vector<std::jthread> threads_;
};

} // namespace ct
