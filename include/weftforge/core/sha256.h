#pragma once

// WEFTFORGE core: SHA-256 (FIPS 180-4), implemented in-tree so the
// engine needs no crypto dependency. Content addressing (ADR-0009
// asset identity, ADR-0012 collision-shape identity) hashes through
// this single implementation; editor identity code delegates here.

#include <cstddef>
#include <cstdint>
#include <string>

namespace wf {

struct Sha256Digest {
  std::uint8_t bytes[32]{};
  std::string hex() const;  // 64 lowercase hex chars
};

Sha256Digest sha256(const void* data, std::size_t size);

// Incremental SHA-256 for streaming writers (WF-M5-008 P2: the
// physics save pipeline hashes file bytes as they are written
// through a fixed 64 KiB buffer). finish() is terminal; update()
// after finish() is a programming error and is ignored.
class Sha256Hasher {
 public:
  Sha256Hasher();
  void update(const void* data, std::size_t size);
  Sha256Digest finish();

 private:
  std::uint32_t state_[8];
  std::uint64_t total_len_ = 0;
  std::uint8_t block_[64] = {};
  std::size_t block_len_ = 0;
  bool finished_ = false;
};

}  // namespace wf
