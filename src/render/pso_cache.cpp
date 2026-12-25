#include "weftforge/render/pso_cache.h"
#include <cstring>
namespace wf::render {
namespace {
std::uint32_t crc32(const std::uint8_t* d, std::size_t n) {
  std::uint32_t c = 0xFFFFFFFFu;
  for (std::size_t i = 0; i < n; ++i) {
    c ^= d[i];
    for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
  }
  return c ^ 0xFFFFFFFFu;
}
void put32(std::vector<std::uint8_t>& v, std::uint32_t x) {
  for (int i = 0; i < 4; ++i) v.push_back(static_cast<std::uint8_t>(x >> (i * 8)));
}
std::uint32_t get32(const std::uint8_t* p) {
  std::uint32_t x = 0;
  for (int i = 0; i < 4; ++i) x |= static_cast<std::uint32_t>(p[i]) << (i * 8);
  return x;
}
}  // namespace
std::vector<std::uint8_t> pso_cache_pack(const std::uint8_t uuid[16],
                                         const std::vector<std::uint8_t>& payload) {
  std::vector<std::uint8_t> v{'W', 'F', 'P', 'C', 1, 0, 0, 0};
  v.insert(v.end(), uuid, uuid + 16);
  put32(v, static_cast<std::uint32_t>(payload.size()));
  v.insert(v.end(), payload.begin(), payload.end());
  put32(v, crc32(payload.data(), payload.size()));
  return v;
}
Result<std::vector<std::uint8_t>> pso_cache_unpack(
    const std::vector<std::uint8_t>& b, const std::uint8_t uuid[16]) {
  auto bad = [](const char* m) {
    return Result<std::vector<std::uint8_t>>(make_error(ErrorCode::InvalidArgument, m));
  };
  if (b.size() < 32) return bad("pso_cache: truncated header");
  if (std::memcmp(b.data(), "WFPC", 4) != 0) return bad("pso_cache: bad magic");
  if (get32(b.data() + 4) != 1) return bad("pso_cache: unsupported version");
  if (std::memcmp(b.data() + 8, uuid, 16) != 0)
    return bad("pso_cache: driver uuid mismatch, recompile");
  std::uint32_t len = get32(b.data() + 24);
  if (b.size() != 28ull + len + 4) return bad("pso_cache: length mismatch");
  if (crc32(b.data() + 28, len) != get32(b.data() + 28 + len))
    return bad("pso_cache: crc mismatch");
  return std::vector<std::uint8_t>(b.begin() + 28, b.begin() + 28 + len);
}
PsoCompileQueue::Entry* PsoCompileQueue::find(std::uint64_t key) {
  for (auto& e : entries_) if (e.key == key) return &e;
  return nullptr;
}
const PsoCompileQueue::Entry* PsoCompileQueue::find(std::uint64_t key) const {
  for (auto& e : entries_) if (e.key == key) return &e;
  return nullptr;
}
Result<bool> PsoCompileQueue::submit(std::uint64_t key) {
  if (find(key)) return false;
  if (entries_.size() >= cap_)
    return make_error(ErrorCode::CapacityExceeded, "pso_queue: full");
  entries_.push_back({key, PsoState::Queued});
  return true;
}
Status PsoCompileQueue::begin(std::uint64_t key) {
  Entry* e = find(key);
  if (!e) return make_error(ErrorCode::InvalidArgument, "pso_queue: begin untracked");
  if (e->st != PsoState::Queued)
    return make_error(ErrorCode::InvalidArgument, "pso_queue: begin not queued");
  e->st = PsoState::Compiling; return Status{};
}
Status PsoCompileQueue::finish(std::uint64_t key, bool ok) {
  Entry* e = find(key);
  if (!e) return make_error(ErrorCode::InvalidArgument, "pso_queue: finish untracked");
  if (e->st != PsoState::Compiling)
    return make_error(ErrorCode::InvalidArgument, "pso_queue: finish not compiling");
  e->st = ok ? PsoState::Ready : PsoState::Failed; return Status{};
}
bool PsoCompileQueue::tracked(std::uint64_t key) const { return find(key) != nullptr; }
PsoState PsoCompileQueue::state(std::uint64_t key) const {
  const Entry* e = find(key);
  return e ? e->st : PsoState::Failed;  // untracked: check tracked() first
}
}  // namespace wf::render
