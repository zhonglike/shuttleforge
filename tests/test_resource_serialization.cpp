#include <cstring>

#include "catch_amalgamated.hpp"
#include "weftforge/core/memory.h"
#include "weftforge/core/resource_handle.h"
#include "weftforge/core/serialization.h"

TEST_CASE("resource handle lifecycle and stale rejection", "[unit]") {
  wf::HandleAllocator<int> allocator;
  auto first = allocator.create(10);
  auto second = allocator.create(20);
  REQUIRE(first.valid());
  REQUIRE(second.valid());
  REQUIRE(first != second);
  REQUIRE(allocator.alive_count() == 2);
  REQUIRE(*allocator.get(first) == 10);
  REQUIRE(*allocator.get(second) == 20);

  REQUIRE(allocator.release(first));
  REQUIRE(allocator.get(first) == nullptr);
  REQUIRE_FALSE(allocator.release(first));
  REQUIRE(allocator.alive_count() == 1);

  auto third = allocator.create(30);
  REQUIRE(third.index == first.index);
  REQUIRE(third.generation != first.generation);
  REQUIRE(*allocator.get(third) == 30);
  REQUIRE(allocator.get(first) == nullptr);
}

TEST_CASE("serialization roundtrip all types", "[unit]") {
  wf::BinaryWriter writer;
  writer.write_header(0x57464F52u, 3u);
  writer.write_u8(200);
  writer.write_u32(4000000000u);
  writer.write_u64(18000000000000000000ull);
  writer.write_i64(-123456789);
  writer.write_f64(-0.5);
  writer.write_bool(true);
  writer.write_string("hello weftforge");
  writer.finalize_with_crc();

  wf::BinaryReader reader(writer.bytes());
  REQUIRE(reader.verify_crc().ok());
  auto magic = reader.read_u32();
  REQUIRE(magic.ok());
  REQUIRE(magic.value() == 0x57464F52u);
  auto version = reader.read_u32();
  REQUIRE(version.ok());
  REQUIRE(version.value() == 3u);
  auto u8 = reader.read_u8();
  REQUIRE(u8.ok());
  REQUIRE(u8.value() == 200);
  auto u32 = reader.read_u32();
  REQUIRE(u32.ok());
  REQUIRE(u32.value() == 4000000000u);
  auto u64 = reader.read_u64();
  REQUIRE(u64.ok());
  REQUIRE(u64.value() == 18000000000000000000ull);
  auto i64 = reader.read_i64();
  REQUIRE(i64.ok());
  REQUIRE(i64.value() == -123456789);
  auto f64 = reader.read_f64();
  REQUIRE(f64.ok());
  REQUIRE(f64.value() == Catch::Approx(-0.5));
  auto boolean = reader.read_bool();
  REQUIRE(boolean.ok());
  REQUIRE(boolean.value());
  auto text = reader.read_string();
  REQUIRE(text.ok());
  REQUIRE(text.value() == "hello weftforge");
  REQUIRE(reader.at_end());
}

TEST_CASE("serialization crc detects corruption", "[unit][fault]") {
  wf::BinaryWriter writer;
  writer.write_string("integrity matters");
  writer.finalize_with_crc();
  std::vector<std::uint8_t> corrupted = writer.bytes();
  corrupted[6] ^= 0xFF;
  wf::BinaryReader reader(corrupted);
  auto status = reader.verify_crc();
  REQUIRE_FALSE(status.ok());
  REQUIRE(status.error().code == wf::ErrorCode::ChecksumMismatch);
}

TEST_CASE("serialization truncated read fails cleanly", "[unit][fault]") {
  wf::BinaryReader reader(std::vector<std::uint8_t>{1, 2});
  auto value = reader.read_u32();
  REQUIRE_FALSE(value.ok());
  REQUIRE(value.error().code == wf::ErrorCode::OutOfRange);
}

TEST_CASE("memory tracker accounts allocations", "[unit]") {
  auto& tracker = wf::MemoryTracker::instance();
  tracker.reset_for_test();
  void* a = wf::tracked_malloc(128);
  void* b = wf::tracked_malloc(256);
  REQUIRE(a != nullptr);
  REQUIRE(b != nullptr);
  std::memset(a, 0xAB, 128);
  auto stats = tracker.stats();
  REQUIRE(stats.live_allocations == 2);
  REQUIRE(stats.live_bytes == 384);
  REQUIRE(stats.peak_bytes == 384);
  wf::tracked_free(a, 128);
  stats = tracker.stats();
  REQUIRE(stats.live_allocations == 1);
  REQUIRE(stats.live_bytes == 256);
  wf::tracked_free(b, 256);
  REQUIRE(tracker.stats().live_bytes == 0);
  tracker.reset_for_test();
}

TEST_CASE("binary header version validation explicit rejection", "[unit]") {
  auto make = [](std::uint32_t version) {
    wf::BinaryWriter w;
    w.write_header(0x57464F52u, version);
    w.write_u32(42);
    w.finalize_with_crc();
    return w.bytes();
  };
  wf::BinaryReader ok(make(1));
  REQUIRE(ok.verify_crc().ok());
  auto header = ok.read_header(0x57464F52u, 1, 1);
  REQUIRE(header.ok());
  REQUIRE(header.value().version == 1);
  for (std::uint32_t version : {0u, 2u, 999u, 0xFFFFFFFFu}) {
    wf::BinaryReader reader(make(version));
    REQUIRE(reader.verify_crc().ok());
    auto rejected = reader.read_header(0x57464F52u, 1, 1);
    REQUIRE_FALSE(rejected.ok());
    REQUIRE(rejected.error().code == wf::ErrorCode::ParseError);
  }
  wf::BinaryReader wrong_magic(make(1));
  REQUIRE(wrong_magic.verify_crc().ok());
  REQUIRE_FALSE(wrong_magic.read_header(0x12345678u, 1, 1).ok());
}
