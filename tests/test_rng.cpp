#include <cmath>
#include <set>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/core/rng.h"

TEST_CASE("rng matches PCG32 known answer vectors", "[unit]") {
  wf::RngStream rng(42, 54);
  const std::uint32_t expected[] = {0xa15c02b7u, 0x7b47f409u, 0xba1d3330u,
                                    0x83d2f293u, 0xbfa4784bu, 0xcbed606eu};
  for (std::uint32_t value : expected) {
    REQUIRE(rng.next_u32() == value);
  }
}

TEST_CASE("rng same seed and order reproduces exactly", "[unit]") {
  wf::RngStream a(1234, 5678);
  wf::RngStream b(1234, 5678);
  for (int i = 0; i < 1000; ++i) {
    REQUIRE(a.next_u32() == b.next_u32());
  }
  REQUIRE(a.draws() == 1000);
  REQUIRE(b.draws() == 1000);
}

TEST_CASE("rng streams are isolated", "[unit]") {
  wf::RngStream solo(7, 1);
  std::vector<std::uint32_t> solo_values;
  for (int i = 0; i < 50; ++i) {
    solo_values.push_back(solo.next_u32());
  }
  wf::RngStream interleaved_a(7, 1);
  wf::RngStream interleaved_b(7, 2);
  for (int i = 0; i < 50; ++i) {
    REQUIRE(interleaved_a.next_u32() == solo_values[static_cast<std::size_t>(i)]);
    (void)interleaved_b.next_u32();
    (void)interleaved_b.next_u32();
  }
  wf::RngStream other_stream(7, 2);
  REQUIRE(other_stream.next_u32() != solo_values[0]);
}

TEST_CASE("rng state save and restore continues identically", "[unit]") {
  wf::RngStream rng(99, 3);
  for (int i = 0; i < 50; ++i) {
    (void)rng.next_u32();
  }
  const auto saved = rng.save_state();
  std::vector<std::uint32_t> first;
  for (int i = 0; i < 50; ++i) {
    first.push_back(rng.next_u32());
  }
  rng.restore_state(saved);
  for (int i = 0; i < 50; ++i) {
    REQUIRE(rng.next_u32() == first[static_cast<std::size_t>(i)]);
  }
}

TEST_CASE("rng next_int respects bounds and covers values", "[unit]") {
  wf::RngStream rng(2026, 1);
  std::set<std::uint32_t> seen;
  for (int i = 0; i < 10000; ++i) {
    const std::uint32_t value = rng.next_int(6);
    REQUIRE(value < 6);
    seen.insert(value);
  }
  REQUIRE(seen.size() == 6);
  REQUIRE(rng.next_int(1) == 0);
  REQUIRE(rng.next_int(0) == 0);
}

TEST_CASE("rng next_double range and mean sanity", "[unit]") {
  wf::RngStream rng(555, 777);
  double sum = 0.0;
  constexpr int kDraws = 100000;
  for (int i = 0; i < kDraws; ++i) {
    const double value = rng.next_double();
    REQUIRE(value >= 0.0);
    REQUIRE(value < 1.0);
    sum += value;
  }
  const double mean = sum / kDraws;
  REQUIRE(mean > 0.49);
  REQUIRE(mean < 0.51);
}

TEST_CASE("rng reseed resets sequence", "[unit]") {
  wf::RngStream rng(1, 1);
  const std::uint32_t first = rng.next_u32();
  (void)rng.next_u32();
  rng.reseed(1, 1);
  REQUIRE(rng.draws() == 0);
  REQUIRE(rng.next_u32() == first);
  REQUIRE(std::string(wf::RngStream::kAlgorithm).find("PCG32") != std::string::npos);
}
