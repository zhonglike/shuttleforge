#include "weftforge/core/rng.h"

namespace wf {

void RngStream::reseed(std::uint64_t seed, std::uint64_t stream) {
  state_ = 0;
  inc_ = (stream << 1) | 1u;
  draws_ = 0;
  step();
  state_ += seed;
  step();
  draws_ = 0;
}

std::uint32_t RngStream::step() {
  const std::uint64_t old_state = state_;
  state_ = old_state * 6364136223846793005ull + inc_;
  const std::uint32_t xorshifted =
      static_cast<std::uint32_t>(((old_state >> 18) ^ old_state) >> 27);
  const std::uint32_t rot = static_cast<std::uint32_t>(old_state >> 59);
  draws_ += 1;
  return (xorshifted >> rot) | (xorshifted << ((-static_cast<std::int32_t>(rot)) & 31));
}

std::uint32_t RngStream::next_u32() { return step(); }

std::uint64_t RngStream::next_u64() {
  const std::uint64_t high = step();
  const std::uint64_t low = step();
  return (high << 32) | low;
}

double RngStream::next_double() {
  const std::uint64_t value = next_u64() >> 11;  // 53 bits
  return static_cast<double>(value) * (1.0 / 9007199254740992.0);
}

std::uint32_t RngStream::next_int(std::uint32_t bound) {
  if (bound <= 1) {
    return 0;
  }
  const std::uint32_t threshold = (0u - bound) % bound;
  while (true) {
    const std::uint32_t value = step();
    if (value >= threshold) {
      return value % bound;
    }
  }
}

}  // namespace wf
