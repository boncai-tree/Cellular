#include "automata/elementary.h"
#include "automata/game-of-life-3d.h"
#include "automata/game-of-life.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <string_view>

namespace ct_test {

TEST(GridTest, 1D) {
  Rule110 rule110({5}, 1);

  EXPECT_EQ(rule110.grid().extent(0), 5);
  EXPECT_EQ(to_string(rule110.grid()), "00000");

  rule110.grid()[3] = elementary::State::ONE;

  const std::array<std::size_t, 1> coord{2};
  rule110.grid()[coord] = elementary::State::ONE;

  EXPECT_EQ(to_string(rule110.grid()), "00110");
}

TEST(GridTest, 2D) {
  GameOfLife gol({4, 6}, 1);

  EXPECT_EQ(gol.grid().extent(0), 4);
  EXPECT_EQ(gol.grid().extent(1), 6);

  EXPECT_EQ(
      to_string(gol.grid()),
      "......\n"
      "......\n"
      "......\n"
      "......\n"
  );

  gol.grid()[2, 3] = gol::State::LIVE;

  const std::array<std::size_t, 2> coord{2, 4};
  gol.grid()[coord] = gol::State::LIVE;

  EXPECT_EQ(
      to_string(gol.grid()),
      "......\n"
      "......\n"
      "...##.\n"
      "......\n"
  );
}

TEST(GridTest, 3D) {
  GameOfLife3D gol({4, 3, 5}, 1);

  EXPECT_EQ(gol.grid().extent(0), 4);
  EXPECT_EQ(gol.grid().extent(1), 3);
  EXPECT_EQ(gol.grid().extent(2), 5);

  EXPECT_EQ(
      to_string(gol.grid()),
      ".....|.....|.....|\n"
      ".....|.....|.....|\n"
      ".....|.....|.....|\n"
      ".....|.....|.....|\n"
  );

  gol.grid()[2, 1, 4] = gol3d::State::LIVE;

  const std::array<std::size_t, 3> coord{1, 2, 2};
  gol.grid()[coord] = gol3d::State::LIVE;

  EXPECT_EQ(
      to_string(gol.grid()),
      ".....|.....|.....|\n"
      ".....|.....|..#..|\n"
      ".....|....#|.....|\n"
      ".....|.....|.....|\n"
  );
}

class RunTest : public ::testing::TestWithParam<std::size_t> {};

INSTANTIATE_TEST_SUITE_P(RunTestSingleThreaded, RunTest, ::testing::Values(1));
INSTANTIATE_TEST_SUITE_P(RunTestMultiThreaded, RunTest, ::testing::Values(2, 4, 6, 8, 11));

TEST_P(RunTest, Rule110) {
  Rule110 rule110({10}, GetParam());

  rule110.grid()[8] = elementary::State::ONE;
  EXPECT_EQ(to_string(rule110.grid()), "0000000010");

  rule110.step();
  EXPECT_EQ(to_string(rule110.grid()), "0000000110");

  rule110.step();
  EXPECT_EQ(to_string(rule110.grid()), "0000001110");

  rule110.step();
  EXPECT_EQ(to_string(rule110.grid()), "0000011010");

  rule110.step();
  EXPECT_EQ(to_string(rule110.grid()), "0000111110");

  rule110.step();
  EXPECT_EQ(to_string(rule110.grid()), "0001100010");

  rule110.step();
  EXPECT_EQ(to_string(rule110.grid()), "0011100110");
}

TEST_P(RunTest, GameOfLifeBlock) {
  // https://conwaylife.com/wiki/Block

  std::string_view block_pattern = "....\n"
                                   ".##.\n"
                                   ".##.\n"
                                   "....\n";

  const std::size_t n_threads = GetParam();
  GameOfLife gol({4, 4}, n_threads);

  {
    const auto grid = gol.grid();
    grid[1, 1] = gol::State::LIVE;
    grid[1, 2] = gol::State::LIVE;
    grid[2, 1] = gol::State::LIVE;
    grid[2, 2] = gol::State::LIVE;
  }

  EXPECT_EQ(to_string(gol.grid()), block_pattern);

  gol.step();
  EXPECT_EQ(to_string(gol.grid()), block_pattern);

  gol.step();
  EXPECT_EQ(to_string(gol.grid()), block_pattern);
}

TEST_P(RunTest, GameOfLifeBeacon) {
  // https://conwaylife.com/wiki/Beacon

  std::string_view beacon_off = "......\n"
                                ".##...\n"
                                ".#....\n"
                                "....#.\n"
                                "...##.\n"
                                "......\n";

  std::string_view beacon_on = "......\n"
                               ".##...\n"
                               ".##...\n"
                               "...##.\n"
                               "...##.\n"
                               "......\n";

  const std::size_t n_threads = GetParam();
  GameOfLife gol({6, 6}, n_threads);

  {
    const auto grid = gol.grid();
    grid[1, 1] = gol::State::LIVE;
    grid[1, 2] = gol::State::LIVE;
    grid[2, 1] = gol::State::LIVE;
    grid[4, 4] = gol::State::LIVE;
    grid[3, 4] = gol::State::LIVE;
    grid[4, 3] = gol::State::LIVE;
  }

  EXPECT_EQ(to_string(gol.grid()), beacon_off);

  gol.step();
  EXPECT_EQ(to_string(gol.grid()), beacon_on);

  gol.step();
  EXPECT_EQ(to_string(gol.grid()), beacon_off);

  gol.step();
  EXPECT_EQ(to_string(gol.grid()), beacon_on);
}

TEST_P(RunTest, GameOfLife3D) {
  const std::size_t n_threads = GetParam();
  GameOfLife3D gol({4, 3, 5}, n_threads);

  {
    const auto grid = gol.grid();
    grid[2, 1, 2] = gol3d::State::LIVE;
    grid[1, 1, 2] = gol3d::State::LIVE;
    grid[3, 1, 2] = gol3d::State::LIVE;
    grid[2, 1, 1] = gol3d::State::LIVE;
    grid[2, 1, 3] = gol3d::State::LIVE;
  }

  EXPECT_EQ(
      to_string(gol.grid()),
      ".....|.....|.....|\n"
      ".....|..#..|.....|\n"
      ".....|.###.|.....|\n"
      ".....|..#..|.....|\n"
  );

  gol.step();
  EXPECT_EQ(
      to_string(gol.grid()),
      ".....|.....|.....|\n"
      "..#..|.....|..#..|\n"
      ".#.#.|.....|.#.#.|\n"
      "..#..|.....|..#..|\n"
  );

  gol.step();
  EXPECT_EQ(
      to_string(gol.grid()),
      ".....|.....|.....|\n"
      ".....|.#.#.|.....|\n"
      "..#..|.....|..#..|\n"
      ".....|.#.#.|.....|\n"
  );

  gol.step();
  EXPECT_EQ(
      to_string(gol.grid()),
      ".....|.....|.....|\n"
      ".....|..#..|.....|\n"
      ".....|.#.#.|.....|\n"
      ".....|..#..|.....|\n"
  );

  gol.step();
  EXPECT_EQ(
      to_string(gol.grid()),
      ".....|.....|.....|\n"
      ".....|.....|.....|\n"
      "..#..|..#..|..#..|\n"
      ".....|.....|.....|\n"
  );

  gol.step();
  EXPECT_EQ(
      to_string(gol.grid()),
      ".....|.....|.....|\n"
      ".....|.....|.....|\n"
      ".....|.....|.....|\n"
      ".....|.....|.....|\n"
  );
}

class StressTest : public ::testing::TestWithParam<std::size_t> {};

INSTANTIATE_TEST_SUITE_P(StressTestSingleThreaded, StressTest, ::testing::Values(1));
INSTANTIATE_TEST_SUITE_P(StressTestMultiThreaded, StressTest, ::testing::Values(2, 4, 6, 8, 11));

TEST_P(StressTest, Small) {
  // https://conwaylife.com/wiki/Blinker

  std::string_view blinker_h = ".....\n"
                               ".....\n"
                               ".###.\n"
                               ".....\n"
                               ".....\n";

  std::string_view blinker_v = ".....\n"
                               "..#..\n"
                               "..#..\n"
                               "..#..\n"
                               ".....\n";

  const std::size_t n_threads = GetParam();
  GameOfLife gol({5, 5}, n_threads);

  {
    const auto grid = gol.grid();
    grid[2, 1] = gol::State::LIVE;
    grid[2, 2] = gol::State::LIVE;
    grid[2, 3] = gol::State::LIVE;
  }

  EXPECT_EQ(to_string(gol.grid()), blinker_h);

  for (std::size_t i = 0; i < 20'000; ++i) {
    gol.step();
    EXPECT_EQ(to_string(gol.grid()), blinker_v);

    gol.step();
    EXPECT_EQ(to_string(gol.grid()), blinker_h);
  }
}

TEST_P(StressTest, Large) {
  // https://conwaylife.com/wiki/Die_hard

  const std::size_t n_threads = GetParam();
  GameOfLife gol({512, 512}, n_threads);

  {
    const std::size_t dx = 250;
    const std::size_t dy = 250;

    const auto grid = gol.grid();
    grid[dx + 0, dy + 6] = gol::State::LIVE;
    grid[dx + 1, dy + 0] = gol::State::LIVE;
    grid[dx + 1, dy + 1] = gol::State::LIVE;
    grid[dx + 2, dy + 1] = gol::State::LIVE;
    grid[dx + 2, dy + 5] = gol::State::LIVE;
    grid[dx + 2, dy + 6] = gol::State::LIVE;
    grid[dx + 2, dy + 7] = gol::State::LIVE;
  }

  EXPECT_EQ(population_count(gol.grid()), 7);

  for (std::size_t i = 0; i < 129; ++i) {
    gol.step();
  }
  EXPECT_EQ(population_count(gol.grid()), 2);

  gol.step();
  EXPECT_EQ(population_count(gol.grid()), 0);
}

TEST_P(StressTest, Narrow) {
  // https://conwaylife.com/wiki/Lightweight_spaceship

  const std::size_t n_threads = GetParam();
  GameOfLife gol({8, 4096}, n_threads);

  {
    const auto grid = gol.grid();

    grid[1, 1] = gol::State::LIVE;
    grid[1, 4] = gol::State::LIVE;
    grid[2, 5] = gol::State::LIVE;
    grid[3, 1] = gol::State::LIVE;
    grid[3, 5] = gol::State::LIVE;
    grid[4, 2] = gol::State::LIVE;
    grid[4, 3] = gol::State::LIVE;
    grid[4, 4] = gol::State::LIVE;
    grid[4, 5] = gol::State::LIVE;
  }

  EXPECT_EQ(population_count(gol.grid()), 9);

  for (std::size_t i = 0; i < 1001; ++i) {
    gol.step();
  }
  EXPECT_EQ(population_count(gol.grid()), 12);
}

} // namespace ct_test
