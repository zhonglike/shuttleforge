#include "weftforge/editor/id.h"


namespace wf::editor {
namespace {

std::string hex64(std::uint64_t value) {
  static const char* kDigits = "0123456789abcdef";
  std::string out(16, '0');
  for (int i = 15; i >= 0; --i) {
    out[static_cast<std::size_t>(i)] = kDigits[value & 0xFu];
    value >>= 4;
  }
  return out;
}

bool parse_hex64(const std::string& text, std::size_t offset, std::uint64_t& out) {
  std::uint64_t value = 0;
  for (int i = 0; i < 16; ++i) {
    const char c = text[offset + static_cast<std::size_t>(i)];
    value <<= 4;
    if (c >= '0' && c <= '9') {
      value |= static_cast<std::uint64_t>(c - '0');
    } else if (c >= 'a' && c <= 'f') {
      value |= static_cast<std::uint64_t>(c - 'a' + 10);
    } else if (c >= 'A' && c <= 'F') {
      value |= static_cast<std::uint64_t>(c - 'A' + 10);
    } else {
      return false;
    }
  }
  out = value;
  return true;
}

bool parse_id128(const std::string& text, std::uint64_t& high, std::uint64_t& low) {
  if (text.size() != 32) {
    return false;
  }
  return parse_hex64(text, 0, high) && parse_hex64(text, 16, low);
}

}  // namespace

std::string ObjectId::to_string() const { return hex64(high) + hex64(low); }

bool ObjectId::from_string(const std::string& text, ObjectId& out) {
  return parse_id128(text, out.high, out.low);
}

std::string AssetId::to_string() const { return hex64(high) + hex64(low); }

bool AssetId::from_string(const std::string& text, AssetId& out) {
  return parse_id128(text, out.high, out.low);
}

AssetId asset_id_from_digest(const Sha256Digest& digest) {
  AssetId id;
  for (int i = 0; i < 8; ++i) {
    id.high = (id.high << 8) | digest.bytes[i];
    id.low = (id.low << 8) | digest.bytes[8 + i];
  }
  return id;
}

}  // namespace wf::editor
