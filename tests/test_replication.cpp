// Replication core CPU reference tests (2026-12-25).
// In-memory loopback only; no sockets, real networking
// NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>

#include "weftforge/net/replication.h"

using namespace wf;
using namespace wf::net;

namespace {
struct Fixture {
  ReplicationRegistry reg;
  std::uint16_t transform = 0, stats = 0;
  Fixture() {
    transform = reg.register_component(
        {"Transform",
         {{"pos", FieldType::Vec3, 0.01f},
          {"rot", FieldType::Quat, 0},
          {"speed", FieldType::F32, 0.001f}}}).value();
    stats = reg.register_component(
        {"Stats",
         {{"hp", FieldType::I32, 0}, {"alive", FieldType::Bool, 0}}}).value();
  }
  WorldState world_with(std::uint32_t id, Vec3f pos, std::int32_t hp) {
    WorldState w;
    REQUIRE(spawn_entity(reg, &w, id, {transform, stats}).ok());
    REQUIRE(set_field(reg, &w, id, transform, "pos",
                      FieldValue::of_vec3(pos)).ok());
    REQUIRE(set_field(reg, &w, id, stats, "hp",
                      FieldValue::of_int(hp)).ok());
    return w;
  }
};
std::vector<std::uint8_t> payload_of(const std::string& s) {
  return {s.begin(), s.end()};
}
std::string string_of(const std::vector<std::uint8_t>& b) {
  return {b.begin(), b.end()};
}
}  // namespace

TEST_CASE("registry and field named rejects", "[net][replication]") {
  Fixture fx;
  REQUIRE(!fx.reg.register_component({"Transform", {{"a", FieldType::I32, 0}}}).ok());
  REQUIRE(!fx.reg.register_component({"Bad", {{"a", FieldType::F32, 0}}}).ok());
  REQUIRE(!fx.reg.register_component({"Bad2", {}}).ok());
  WorldState w = fx.world_with(1, {0, 0, 0}, 10);
  REQUIRE(!spawn_entity(fx.reg, &w, 1, {fx.transform}).ok());
  REQUIRE(!set_field(fx.reg, &w, 1, fx.stats, "hp",
                     FieldValue::of_float(1)).ok());  // type mismatch
  REQUIRE(!set_field(fx.reg, &w, 99, fx.stats, "hp",
                     FieldValue::of_int(1)).ok());
  REQUIRE(!set_field(fx.reg, &w, 1, fx.stats, "nope",
                     FieldValue::of_int(1)).ok());
}

TEST_CASE("delta roundtrip quantization and dirty-by-compare",
          "[net][replication]") {
  Fixture fx;
  Snapshot base{1, fx.world_with(7, {1.234f, 2.0f, -3.0f}, 80)};
  // Full encode from empty, decode, compare within quant step.
  Snapshot empty{0, {}};
  auto full = encode_delta(fx.reg, empty, base);
  REQUIRE(full.ok());
  auto decoded = decode_delta(fx.reg, empty, full.value());
  REQUIRE(decoded.ok());
  const auto& pos = decoded.value().world.entities.at(7)
                        .components.at(fx.transform)[0];
  REQUIRE(std::fabs(pos.f[0] - 1.23f) < 1e-6f);  // 1.234 -> 1.23 @0.01
  REQUIRE(decoded.value().world.entities.at(7)
              .components.at(fx.stats)[0].i == 80);

  // Sub-step jitter + unchanged fields: delta is header-only small.
  Snapshot cur = base;
  cur.seq = 2;
  REQUIRE(set_field(fx.reg, &cur.world, 7, fx.transform, "pos",
                    FieldValue::of_vec3({1.2349f, 2.0f, -3.0f})).ok());
  auto tiny = encode_delta(fx.reg, base, cur);
  REQUIRE(tiny.ok());
  REQUIRE(tiny.value().size() < full.value().size());
  auto dec2 = decode_delta(fx.reg, base, tiny.value());
  REQUIRE(dec2.ok());
  REQUIRE(world_hash(fx.reg, dec2.value().world) ==
          world_hash(fx.reg, base.world));

  // Real change + removal + spawn in one delta.
  Snapshot cur2 = base;
  cur2.seq = 3;
  REQUIRE(set_field(fx.reg, &cur2.world, 7, fx.stats, "hp",
                    FieldValue::of_int(55)).ok());
  float s = std::sin(0.5f), c = std::cos(0.5f);  // yaw 1 rad
  REQUIRE(set_field(fx.reg, &cur2.world, 7, fx.transform, "rot",
                    FieldValue::of_quat({0, s, 0, c})).ok());
  REQUIRE(spawn_entity(fx.reg, &cur2.world, 8, {fx.transform}).ok());
  auto delta = encode_delta(fx.reg, base, cur2);
  REQUIRE(delta.ok());
  auto dec3 = decode_delta(fx.reg, base, delta.value());
  REQUIRE(dec3.ok());
  REQUIRE(dec3.value().world.entities.at(7).components.at(fx.stats)[0].i == 55);
  REQUIRE(dec3.value().world.entities.count(8) == 1);
  const auto& rot = dec3.value().world.entities.at(7)
                        .components.at(fx.transform)[1];
  float dot = std::fabs(rot.f[1] * s + rot.f[3] * c);
  REQUIRE(dot > 0.9999f);  // smallest-three roundtrip
  float len = std::sqrt(rot.f[0]*rot.f[0] + rot.f[1]*rot.f[1] +
                        rot.f[2]*rot.f[2] + rot.f[3]*rot.f[3]);
  REQUIRE(std::fabs(len - 1.0f) < 1e-3f);

  Snapshot cur3 = cur2;
  cur3.seq = 4;
  cur3.world.entities.erase(7);
  auto delta2 = encode_delta(fx.reg, cur2, cur3);
  auto dec4 = decode_delta(fx.reg, cur2, delta2.value());
  REQUIRE(dec4.ok());
  REQUIRE(dec4.value().world.entities.count(7) == 0);

  // Wrong base and truncation are named rejects, not crashes.
  REQUIRE(!decode_delta(fx.reg, empty, delta.value()).ok());
  auto truncated = delta.value();
  truncated.resize(truncated.size() / 2);
  REQUIRE(!decode_delta(fx.reg, base, truncated).ok());
  auto bad_magic = delta.value();
  bad_magic[0] = 'X';
  REQUIRE(!decode_delta(fx.reg, base, bad_magic).ok());
}

TEST_CASE("reliable channel loss reorder eventual in-order delivery",
          "[net][replication]") {
  auto run_once = [] {
    ReliableSender sender;
    ReliableReceiver receiver;
    LoopbackLink fwd({2, 3, 250, 42});   // 25% loss + jitter reorder
    LoopbackLink back({2, 0, 100, 7});   // acks also lossy
    for (int i = 0; i < 40; ++i)
      sender.enqueue(payload_of("event-" + std::to_string(i)));
    std::vector<std::string> delivered;
    for (std::uint64_t tick = 0; tick < 400 && delivered.size() < 40;
         ++tick) {
      for (auto& pkt : sender.poll_outgoing(tick, 6)) {
        std::vector<std::uint8_t> bytes;
        for (int i = 0; i < 4; ++i) bytes.push_back(std::uint8_t(pkt.id >> (8 * i)));
        bytes.insert(bytes.end(), pkt.payload.begin(), pkt.payload.end());
        fwd.send(bytes, tick);
      }
      for (auto& bytes : fwd.poll(tick)) {
        ReliablePacket pkt;
        pkt.id = std::uint32_t(bytes[0]) | std::uint32_t(bytes[1]) << 8 |
                 std::uint32_t(bytes[2]) << 16 | std::uint32_t(bytes[3]) << 24;
        pkt.payload.assign(bytes.begin() + 4, bytes.end());
        for (auto& d : receiver.on_packet(pkt))
          delivered.push_back(string_of(d));
        auto ack = receiver.make_ack();
        std::vector<std::uint8_t> ab;
        for (int i = 0; i < 4; ++i) ab.push_back(std::uint8_t(ack.base >> (8 * i)));
        for (int i = 0; i < 4; ++i) ab.push_back(std::uint8_t(ack.bitfield >> (8 * i)));
        back.send(ab, tick);
      }
      for (auto& ab : back.poll(tick)) {
        ReliableAck ack;
        ack.base = std::uint32_t(ab[0]) | std::uint32_t(ab[1]) << 8 |
                   std::uint32_t(ab[2]) << 16 | std::uint32_t(ab[3]) << 24;
        ack.bitfield = std::uint32_t(ab[4]) | std::uint32_t(ab[5]) << 8 |
                       std::uint32_t(ab[6]) << 16 | std::uint32_t(ab[7]) << 24;
        sender.on_ack(ack);
      }
    }
    return std::pair{delivered, sender.retransmits()};
  };
  auto [delivered, retransmits] = run_once();
  REQUIRE(delivered.size() == 40);
  for (int i = 0; i < 40; ++i)
    REQUIRE(delivered[i] == "event-" + std::to_string(i));
  REQUIRE(retransmits > 0);  // loss really happened and was repaired
  auto [again, retransmits2] = run_once();
  REQUIRE(again == delivered);          // deterministic double-run
  REQUIRE(retransmits2 == retransmits);
}

TEST_CASE("unreliable channel drops stale and duplicates",
          "[net][replication]") {
  UnreliableReceiver rx;
  REQUIRE(rx.accept(10));
  REQUIRE(rx.accept(12));
  REQUIRE(!rx.accept(11));  // reordered old packet
  REQUIRE(!rx.accept(12));  // duplicate
  REQUIRE(rx.accept(13));
  REQUIRE(rx.dropped_stale() == 2);
  // Wrap-around: 65535 -> 0 is newer.
  UnreliableReceiver wrap;
  REQUIRE(wrap.accept(65534));
  REQUIRE(wrap.accept(65535));
  REQUIRE(wrap.accept(0));
  REQUIRE(!wrap.accept(65535));
}

TEST_CASE("prediction correction converges after authoritative snapshot",
          "[net][replication]") {
  const float dt = 1.0f / 60.0f;
  Predictor client(dt);
  client.reset(KinematicState{{0, 0, 0}, {0, 0, 0}});
  KinematicState server{{0, 0, 0}, {0, 0, 0}};
  // Client predicts with input accel only; server also has
  // wind the client does not know, until tick 90.
  std::vector<Vec3f> inputs;
  float max_error_before = 0;
  for (std::uint32_t tick = 1; tick <= 180; ++tick) {
    Vec3f accel = tick <= 60 ? Vec3f{3, 0, 0} : Vec3f{0, 0, 0};
    inputs.push_back(accel);
    client.apply_input(accel);
    Vec3f wind = tick <= 90 ? Vec3f{0, 0, 1.5f} : Vec3f{0, 0, 0};
    server = kinematic_step(server, {accel.x + wind.x, 0, wind.z}, dt);
    if (tick % 15 == 0) {
      // Snapshot of server state at this tick (zero extra
      // latency here; replay path exercised because client
      // has already predicted this tick with wrong physics).
      auto corr = client.on_server_snapshot(tick, server);
      REQUIRE(corr.ok());
      max_error_before = std::max(max_error_before, corr.value().error_before_m);
      // After correction + replay, client equals server at
      // the same tick exactly (same step function).
      REQUIRE(distance(client.state().pos, server.pos) < 1e-5f);
    }
  }
  REQUIRE(max_error_before > 0.01f);  // wind really diverged prediction
  REQUIRE(distance(client.state().pos, server.pos) < 1e-5f);
  REQUIRE(!client.on_server_snapshot(1, server).ok());  // pruned buffer
}

TEST_CASE("bandwidth meter window rate and budget", "[net][replication]") {
  BandwidthMeter meter;
  // Window is (now-window, now]: ticks 1..60 at now=60.
  for (std::uint64_t tick = 1; tick <= 60; ++tick) meter.add(100, tick);
  REQUIRE(meter.total_bytes() == 6000);
  REQUIRE(meter.packets() == 60);
  double rate = meter.rate_bytes_per_sec(60, 60, 60.0);
  REQUIRE(std::fabs(rate - 6000.0) < 1e-9);
  REQUIRE(meter.over_budget(60, 60, 60.0, 5000.0));
  REQUIRE(!meter.over_budget(60, 60, 60.0, 7000.0));
  // Old traffic leaves the window.
  REQUIRE(meter.rate_bytes_per_sec(600, 60, 60.0) == 0.0);
}
