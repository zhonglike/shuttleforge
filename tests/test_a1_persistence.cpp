// A1 persistence follow-up (2026-12-18): fps_tps/rts_td
// binary persistence isomorphic with the other six
// sessions (magic + version 1 exactly + CRC32, named
// rejections retain live state, core atomic save/load),
// unique temp sibling naming, and concurrent same-path
// atomic writes. Boundary: CPU logic scope only;
// carrier DELIVERED 0/4, template overall 0/7, READY
// NONE, real GPU NOT_VERIFIED unchanged.
#include "catch_amalgamated.hpp"

#include <cstdint>
#include <string>
#include <thread>
#include <vector>

#include "weftforge/core/filesystem.h"
#include "weftforge/core/serialization.h"
#include "weftforge/framework/fpstps.h"
#include "weftforge/framework/rtstd.h"

using namespace wf::framework;

namespace {
void fix_crc(std::vector<std::uint8_t>* bytes) {
  const std::uint32_t crc =
      wf::crc32(bytes->data(), bytes->size() - 4);
  for (int i = 0; i < 4; ++i)
    (*bytes)[bytes->size() - 4 + i] =
        static_cast<std::uint8_t>((crc >> (8 * i)) & 0xFFu);
}

// 13 cases: accept; v0/v2/v3/v4/v999/max version gate
// (CRC recomputed); wrong magic; corrupt CRC gate;
// truncated; empty; trailing garbage (valid CRC);
// field tamper (valid CRC). Every rejection retains the
// live session byte-for-byte.
template <typename Session>
void matrix_13(Session& live,
               const std::vector<std::uint8_t>& bytes,
               std::size_t tamper_offset, std::uint8_t tamper_value) {
  const auto before = live.serialize_state();
  REQUIRE(live.restore_state(bytes).ok());
  REQUIRE(live.serialize_state() == before);
  for (std::uint32_t v : {0u, 2u, 3u, 4u, 999u, 0xFFFFFFFFu}) {
    auto bad = bytes;
    for (int i = 0; i < 4; ++i)
      bad[4 + i] = static_cast<std::uint8_t>((v >> (8 * i)) & 0xFFu);
    fix_crc(&bad);
    auto rejected = live.restore_state(bad);
    REQUIRE_FALSE(rejected.ok());
    REQUIRE(rejected.error().code == wf::ErrorCode::ParseError);
    REQUIRE(live.serialize_state() == before);
  }
  auto bad_magic = bytes;
  bad_magic[0] = 'X';
  fix_crc(&bad_magic);
  REQUIRE_FALSE(live.restore_state(bad_magic).ok());
  REQUIRE(live.serialize_state() == before);
  auto bad_crc = bytes;
  bad_crc[bytes.size() - 1] ^= 0xFFu;
  REQUIRE_FALSE(live.restore_state(bad_crc).ok());
  REQUIRE(live.serialize_state() == before);
  auto truncated = bytes;
  truncated.resize(bytes.size() / 2);
  REQUIRE_FALSE(live.restore_state(truncated).ok());
  REQUIRE(live.serialize_state() == before);
  REQUIRE_FALSE(live.restore_state({}).ok());
  REQUIRE(live.serialize_state() == before);
  auto trailing = bytes;
  trailing.insert(trailing.end() - 4, 0xAB);
  fix_crc(&trailing);
  REQUIRE_FALSE(live.restore_state(trailing).ok());
  REQUIRE(live.serialize_state() == before);
  auto tampered = bytes;
  tampered[tamper_offset] = tamper_value;
  fix_crc(&tampered);
  REQUIRE_FALSE(live.restore_state(tampered).ok());
  REQUIRE(live.serialize_state() == before);
}
}  // namespace

TEST_CASE("fpstps binary persistence matrix and roundtrip",
          "[a1][persistence]") {
  auto created = FpsTpsSession::create(fpstps_default_level());
  REQUIRE(created.ok());
  FpsTpsSession session = created.value();
  FpsTpsInput input;
  input.move_z = 1.0;
  for (int i = 0; i < 30; ++i) REQUIRE(session.frame(input).ok());
  const auto bytes = session.serialize_state();
  // Tamper: config.move_speed sign/exponent byte -> the
  // value becomes non-finite or fails validate().
  matrix_13(session, bytes, 8 + 7, 0xFF);
  // Fresh session restores byte-identically (two-process
  // equivalent at object level).
  auto fresh = FpsTpsSession::create(fpstps_default_level());
  REQUIRE(fresh.ok());
  FpsTpsSession restored = fresh.value();
  REQUIRE(restored.restore_state(bytes).ok());
  REQUIRE(restored.serialize_state() == bytes);
  REQUIRE(restored.state_hash() == session.state_hash());
}

TEST_CASE("rtstd binary persistence matrix and roundtrip",
          "[a1][persistence]") {
  auto created = RtsTdSession::create(rtstd_default_rts_level());
  REQUIRE(created.ok());
  RtsTdSession session = created.value();
  for (int i = 0; i < 30; ++i) REQUIRE(session.frame().ok());
  const auto bytes = session.serialize_state();
  matrix_13(session, bytes, 8 + 7, 0xFF);
  auto fresh = RtsTdSession::create(rtstd_default_rts_level());
  REQUIRE(fresh.ok());
  RtsTdSession restored = fresh.value();
  REQUIRE(restored.restore_state(bytes).ok());
  REQUIRE(restored.serialize_state() == bytes);
  REQUIRE(restored.state_hash() == session.state_hash());
}

TEST_CASE("unique temp sibling path naming", "[a1][persistence]") {
  const std::string a =
      wf::fs::unique_temp_sibling_path("/tmp/x/save.bin");
  const std::string b =
      wf::fs::unique_temp_sibling_path("/tmp/x/save.bin");
  REQUIRE(a != b);
  REQUIRE(a.rfind("/tmp/x/save.bin.", 0) == 0);
  REQUIRE(a.size() > 4);
  REQUIRE(a.compare(a.size() - 4, 4, ".tmp") == 0);
  REQUIRE(b.compare(b.size() - 4, 4, ".tmp") == 0);
}

TEST_CASE("concurrent same-path atomic writes stay intact",
          "[a1][persistence]") {
  auto dir = wf::fs::make_temp_directory("wf-a1-atomic");
  REQUIRE(dir.ok());
  const std::string path = dir.value() + "/state.bin";
  constexpr int kWriters = 8;
  constexpr int kRounds = 25;
  std::vector<std::vector<std::uint8_t>> payloads(kWriters);
  for (int w = 0; w < kWriters; ++w)
    payloads[w].assign(4096, static_cast<std::uint8_t>(w + 1));
  std::vector<std::thread> threads;
  std::vector<int> failures(kWriters, 0);
  for (int w = 0; w < kWriters; ++w) {
    threads.emplace_back([&, w] {
      for (int i = 0; i < kRounds; ++i) {
        if (!wf::fs::write_binary_file_atomic(path, payloads[w])
                 .ok())
          ++failures[w];
      }
    });
  }
  for (auto& t : threads) t.join();
  for (int f : failures) REQUIRE(f == 0);
  auto final_bytes = wf::fs::read_binary_file(path);
  REQUIRE(final_bytes.ok());
  bool intact = false;
  for (const auto& p : payloads)
    if (final_bytes.value() == p) intact = true;
  REQUIRE(intact);
  // No temp residue: only the published file remains.
  auto entries = wf::fs::list_directory(dir.value());
  REQUIRE(entries.ok());
  REQUIRE(entries.value().size() == 1);
  REQUIRE(entries.value()[0] == "state.bin");
}
