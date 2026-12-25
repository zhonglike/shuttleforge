#pragma once

// WEFTFORGE core: deterministic RNG (WF-M1-006).
//
// Algorithm: PCG32, versioned as "wf-rng-v1". Pure 64-bit integer math, so
// sequences reproduce identically on every platform. Independent streams are
// derived from (seed, stream) pairs. State can be saved and restored for
// replays and save games. This is a simulation RNG, NOT a cryptographic
// generator; never use it for keys, tokens or security decisions.

#include <cstdint>

namespace wf {

class RngStream {
 public:
  static constexpr const char* kAlgorithm = "PCG32 (wf-rng-v1)";

  struct State {
    std::uint64_t state = 0;
    std::uint64_t inc = 0;
    std::uint64_t draws = 0;
  };

  RngStream(std::uint64_t seed = 0, std::uint64_t stream = 0) { reseed(seed, stream); }

  void reseed(std::uint64_t seed, std::uint64_t stream);

  std::uint32_t next_u32();
  std::uint64_t next_u64();

  // Uniform double in [0, 1) with 53 bits of precision.
  double next_double();

  // Uniform integer in [0, bound). Unbiased via rejection sampling.
  // bound <= 1 returns 0.
  std::uint32_t next_int(std::uint32_t bound);

  State save_state() const { return State{state_, inc_, draws_}; }
  void restore_state(const State& state) {
    state_ = state.state;
    inc_ = state.inc;
    draws_ = state.draws;
  }
  std::uint64_t draws() const { return draws_; }

 private:
  std::uint32_t step();

  std::uint64_t state_ = 0;
  std::uint64_t inc_ = 0;
  std::uint64_t draws_ = 0;
};

}  // namespace wf
