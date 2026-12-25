#include "weftforge/core/serialization.h"

#include <cstring>

namespace wf {

std::uint32_t crc32(const std::uint8_t* data, std::size_t size) {
  std::uint32_t crc = 0xFFFFFFFFu;
  for (std::size_t i = 0; i < size; ++i) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; ++bit) {
      crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
  }
  return crc ^ 0xFFFFFFFFu;
}

void BinaryWriter::write_u8(std::uint8_t value) { buffer_.push_back(value); }

void BinaryWriter::write_u32(std::uint32_t value) {
  buffer_.push_back(static_cast<std::uint8_t>(value & 0xFFu));
  buffer_.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFFu));
  buffer_.push_back(static_cast<std::uint8_t>((value >> 16) & 0xFFu));
  buffer_.push_back(static_cast<std::uint8_t>((value >> 24) & 0xFFu));
}

void BinaryWriter::write_u64(std::uint64_t value) {
  for (int shift = 0; shift < 64; shift += 8) {
    buffer_.push_back(static_cast<std::uint8_t>((value >> shift) & 0xFFu));
  }
}

void BinaryWriter::write_i64(std::int64_t value) {
  write_u64(static_cast<std::uint64_t>(value));
}

void BinaryWriter::write_f64(double value) {
  std::uint64_t bits = 0;
  std::memcpy(&bits, &value, sizeof(bits));
  write_u64(bits);
}

void BinaryWriter::write_bool(bool value) { write_u8(value ? 1 : 0); }

void BinaryWriter::write_string(const std::string& value) {
  write_u32(static_cast<std::uint32_t>(value.size()));
  buffer_.insert(buffer_.end(), value.begin(), value.end());
}

void BinaryWriter::write_bytes(const std::vector<std::uint8_t>& value) {
  write_u32(static_cast<std::uint32_t>(value.size()));
  buffer_.insert(buffer_.end(), value.begin(), value.end());
}

void BinaryWriter::write_header(std::uint32_t magic, std::uint32_t version) {
  write_u32(magic);
  write_u32(version);
}

void BinaryWriter::finalize_with_crc() {
  const std::uint32_t crc = crc32(buffer_.data(), buffer_.size());
  write_u32(crc);
}

Result<BinaryHeader> BinaryReader::read_header(
    std::uint32_t expected_magic, std::uint32_t min_supported_version,
    std::uint32_t max_supported_version) {
  if (min_supported_version > max_supported_version) {
    return make_error(ErrorCode::InvalidArgument,
                      "binary header supported version range is empty");
  }
  auto magic = read_u32();
  if (!magic) {
    return make_error(ErrorCode::ParseError,
                      "binary header missing magic");
  }
  if (magic.value() != expected_magic) {
    return make_error(ErrorCode::ParseError, "binary header magic mismatch");
  }
  auto version = read_u32();
  if (!version) {
    return make_error(ErrorCode::ParseError,
                      "binary header missing version");
  }
  if (version.value() < min_supported_version) {
    return make_error(ErrorCode::ParseError,
                      "binary header legacy version unsupported: " +
                          std::to_string(version.value()));
  }
  if (version.value() > max_supported_version) {
    return make_error(ErrorCode::ParseError,
                      "binary header future/unknown version unsupported: " +
                          std::to_string(version.value()));
  }
  return BinaryHeader{magic.value(), version.value()};
}

Status BinaryReader::require(std::size_t count) const {
  if (position_ + count > limit_) {
    return make_error(ErrorCode::OutOfRange, "unexpected end of serialized data");
  }
  return ok_status();
}

Result<std::uint8_t> BinaryReader::read_u8() {
  if (auto status = require(1); !status) {
    return status.error();
  }
  return data_[position_++];
}

Result<std::uint32_t> BinaryReader::read_u32() {
  if (auto status = require(4); !status) {
    return status.error();
  }
  std::uint32_t value = 0;
  for (int shift = 0; shift < 32; shift += 8) {
    value |= static_cast<std::uint32_t>(data_[position_++]) << shift;
  }
  return value;
}

Result<std::uint64_t> BinaryReader::read_u64() {
  if (auto status = require(8); !status) {
    return status.error();
  }
  std::uint64_t value = 0;
  for (int shift = 0; shift < 64; shift += 8) {
    value |= static_cast<std::uint64_t>(data_[position_++]) << shift;
  }
  return value;
}

Result<std::int64_t> BinaryReader::read_i64() {
  auto value = read_u64();
  if (!value) {
    return value.error();
  }
  return static_cast<std::int64_t>(value.value());
}

Result<double> BinaryReader::read_f64() {
  auto bits = read_u64();
  if (!bits) {
    return bits.error();
  }
  double value = 0.0;
  const std::uint64_t raw = bits.value();
  std::memcpy(&value, &raw, sizeof(value));
  return value;
}

Result<bool> BinaryReader::read_bool() {
  auto value = read_u8();
  if (!value) {
    return value.error();
  }
  return value.value() != 0;
}

Result<std::string> BinaryReader::read_string() {
  auto length = read_u32();
  if (!length) {
    return length.error();
  }
  if (auto status = require(length.value()); !status) {
    return status.error();
  }
  std::string out(reinterpret_cast<const char*>(data_.data() + position_), length.value());
  position_ += length.value();
  return out;
}

Status BinaryReader::verify_crc() {
  if (data_.size() < 4) {
    return make_error(ErrorCode::OutOfRange, "buffer too small to contain CRC");
  }
  const std::size_t payload_size = data_.size() - 4;
  std::uint32_t stored = 0;
  for (int shift = 0; shift < 32; shift += 8) {
    stored |= static_cast<std::uint32_t>(data_[payload_size + static_cast<std::size_t>(shift / 8)])
              << shift;
  }
  const std::uint32_t computed = crc32(data_.data(), payload_size);
  if (stored != computed) {
    return make_error(ErrorCode::ChecksumMismatch, "serialized data CRC mismatch");
  }
  limit_ = payload_size;
  return ok_status();
}

}  // namespace wf
