#pragma once

// WEFTFORGE core: binary serialization with integrity checking.
//
// Explicit little-endian encoding (portable across platforms), length-
// prefixed strings, magic+version headers and a CRC-32 trailer so corrupted
// or truncated data is detected instead of misread. World persistence in
// later milestones builds on this foundation.

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf {

std::uint32_t crc32(const std::uint8_t* data, std::size_t size);

class BinaryWriter {
 public:
  void write_u8(std::uint8_t value);
  void write_u32(std::uint32_t value);
  void write_u64(std::uint64_t value);
  void write_i64(std::int64_t value);
  void write_f64(double value);
  void write_bool(bool value);
  void write_string(const std::string& value);
  void write_bytes(const std::vector<std::uint8_t>& value);

  // Writes a 4-byte magic and a format version for self-describing files.
  void write_header(std::uint32_t magic, std::uint32_t version);

  // Appends a CRC-32 of everything written so far.
  void finalize_with_crc();

  const std::vector<std::uint8_t>& bytes() const { return buffer_; }

 private:
  std::vector<std::uint8_t> buffer_;
};

struct BinaryHeader {
  std::uint32_t magic = 0;
  std::uint32_t version = 0;
};

class BinaryReader {
 public:
  explicit BinaryReader(std::vector<std::uint8_t> data) : data_(std::move(data)) {}

  // Reads and validates a magic+version header written by
  // BinaryWriter::write_header. Owner-approved 2026-12-17:
  // unknown, legacy, and future versions are explicit named
  // rejections, never silent downgrades or misdecodes. Call
  // verify_crc() first for finalized buffers.
  Result<BinaryHeader> read_header(std::uint32_t expected_magic,
                                   std::uint32_t min_supported_version,
                                   std::uint32_t max_supported_version);

  Result<std::uint8_t> read_u8();
  Result<std::uint32_t> read_u32();
  Result<std::uint64_t> read_u64();
  Result<std::int64_t> read_i64();
  Result<double> read_f64();
  Result<bool> read_bool();
  Result<std::string> read_string();

  // Verifies the trailing CRC-32 written by finalize_with_crc().
  // Must be called before reading payload fields from a finalized buffer;
  // on success the reader excludes the CRC from further reads.
  Status verify_crc();

  bool at_end() const { return position_ >= limit_; }
  std::size_t remaining() const { return limit_ - position_; }

 private:
  Status require(std::size_t count) const;

  std::vector<std::uint8_t> data_;
  std::size_t position_ = 0;
  std::size_t limit_ = data_.size();
};

}  // namespace wf
