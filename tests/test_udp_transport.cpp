// UDP transport tests (2026-12-25). Real POSIX sockets,
// 127.0.0.1 loopback only, ephemeral ports, deadline
// guards on every wait. Public-internet play NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <chrono>
#include <cstring>
#include <stdexcept>
#include <string>
#include <thread>

#include "weftforge/net/udp_transport.h"

using namespace wf;
using namespace wf::net;
using namespace wf::net::udp;

namespace {
std::uint64_t now_ms() {
  return static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::milliseconds>(
          std::chrono::steady_clock::now().time_since_epoch())
          .count());
}
struct Pair {
  UdpSession server;
  UdpSession client;
  std::vector<SessionEvent> server_events, client_events;
  // Never .value() an unchecked Result here: on Windows the
  // socket layer used to return Unavailable, and moving a
  // session out of the disengaged optional segfaulted the
  // whole suite (Windows-host reverify 2026-12-26, SIGSEGV in
  // "udp handshake reliable 200..."). Fail the test case
  // by name instead; the case is not skipped or weakened.
  static UdpSession make_server(SessionConfig cfg) {
    auto r = UdpSession::listen(UdpAddress::loopback(0), cfg);
    if (!r.ok()) {
      FAIL("udp listen failed: " << r.error().message);
      throw std::runtime_error("udp listen failed");
    }
    return std::move(r.value());
  }
  static UdpSession make_client(UdpAddress server_addr, SessionConfig cfg) {
    auto r = UdpSession::connect_to(server_addr, cfg);
    if (!r.ok()) {
      FAIL("udp connect_to failed: " << r.error().message);
      throw std::runtime_error("udp connect_to failed");
    }
    return std::move(r.value());
  }
  explicit Pair(SessionConfig cfg = {})
      : server(make_server(cfg)),
        client(make_client(server.local_address(), cfg)) {}
  // Pump both ends until pred() or deadline; returns pred().
  template <typename Pred>
  bool pump_until(Pred pred, std::uint64_t budget_ms = 5000) {
    std::uint64_t deadline = now_ms() + budget_ms;
    while (now_ms() < deadline) {
      auto se = server.poll(now_ms());
      server_events.insert(server_events.end(),
                           std::make_move_iterator(se.begin()),
                           std::make_move_iterator(se.end()));
      auto ce = client.poll(now_ms());
      client_events.insert(client_events.end(),
                           std::make_move_iterator(ce.begin()),
                           std::make_move_iterator(ce.end()));
      if (pred()) return true;
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return pred();
  }
  bool handshake() {
    REQUIRE(client.start_handshake(now_ms()).ok());
    return pump_until([&] { return server.connected() && client.connected(); });
  }
};
std::vector<std::uint8_t> bytes_of(const std::string& s) {
  return {s.begin(), s.end()};
}
std::uint32_t u32_of(const std::vector<std::uint8_t>& b) {
  std::uint32_t v = 0;
  for (int i = 0; i < 4 && i < static_cast<int>(b.size()); ++i)
    v |= static_cast<std::uint32_t>(b[i]) << (8 * i);
  return v;
}
struct RegFixture {
  ReplicationRegistry reg;
  std::uint16_t transform = 0, stats = 0;
  RegFixture() {
    transform = reg.register_component(
        {"Transform",
         {{"pos", FieldType::Vec3, 0.01f}, {"speed", FieldType::F32, 0.001f}}})
                    .value();
    stats = reg.register_component(
        {"Stats", {{"hp", FieldType::I32, 0}, {"alive", FieldType::Bool, 0}}})
                .value();
  }
  WorldState world(std::uint32_t entities, float x_base, std::int32_t hp) {
    WorldState w;
    for (std::uint32_t id = 1; id <= entities; ++id) {
      REQUIRE(spawn_entity(reg, &w, id, {transform, stats}).ok());
      REQUIRE(set_field(reg, &w, id, transform, "pos",
                        FieldValue::of_vec3({x_base + id, 0, 0}))
                  .ok());
      REQUIRE(set_field(reg, &w, id, stats, "hp", FieldValue::of_int(hp))
                  .ok());
      REQUIRE(set_field(reg, &w, id, stats, "alive",
                        FieldValue::of_bool(true))
                  .ok());
    }
    return w;
  }
};
}  // namespace

TEST_CASE("udp address parse and token bucket", "[udp]") {
  auto a = UdpAddress::parse("127.0.0.1", 27015);
  REQUIRE(a.ok());
  REQUIRE(a.value().to_string() == "127.0.0.1:27015");
  REQUIRE(!UdpAddress::parse("999.1.1.1", 1).ok());
  REQUIRE(!UdpAddress::parse("127.0.1", 1).ok());
  REQUIRE(!UdpAddress::parse("a.b.c.d", 1).ok());
  REQUIRE(!UdpAddress::parse("127.0.0.1.5", 1).ok());

  TokenBucket bucket(1000, 500);  // 1000 B/s, burst 500
  REQUIRE(bucket.try_consume(0, 500));
  REQUIRE(!bucket.try_consume(0, 1));
  REQUIRE(!bucket.try_consume(100, 101));   // +100 tokens
  REQUIRE(bucket.try_consume(100, 100));
  REQUIRE(bucket.try_consume(10000, 500));  // refills to burst cap
  REQUIRE(!bucket.try_consume(10000, 501));
  TokenBucket unlimited(0, 0);
  REQUIRE(unlimited.try_consume(0, 1u << 20));
}

TEST_CASE("udp fragmentation reassembly crc timeout", "[udp]") {
  Fragmenter frag(1200, kSessionHeaderBytes + 1);
  REQUIRE(frag.chunk_capacity() == 1200 - 25 - 16);
  std::vector<std::uint8_t> big(5000);
  for (std::size_t i = 0; i < big.size(); ++i)
    big[i] = static_cast<std::uint8_t>(i * 31 + 7);
  auto parts = frag.split(42, big);
  REQUIRE(parts.ok());
  REQUIRE(parts.value().size() == 5);  // ceil(5000/1159)
  for (auto& p : parts.value())
    REQUIRE(p.size() + kSessionHeaderBytes + 1 <= 1200);

  Reassembler re(2000);
  std::optional<std::vector<std::uint8_t>> done;
  // Reverse order + a duplicate.
  for (int i = static_cast<int>(parts.value().size()) - 1; i >= 0; --i) {
    auto& p = parts.value()[i];
    auto r = re.feed(p.data(), p.size(), 100);
    if (i == 0) done = r;
    if (i == 2) REQUIRE(!re.feed(p.data(), p.size(), 100).has_value());
  }
  REQUIRE(done.has_value());
  REQUIRE(*done == big);
  REQUIRE(re.stats().duplicate_fragments == 1);
  REQUIRE(re.stats().completed == 1);

  // Empty message = one fragment.
  auto empty = frag.split(43, {});
  REQUIRE(empty.ok());
  REQUIRE(empty.value().size() == 1);
  auto got_empty =
      re.feed(empty.value()[0].data(), empty.value()[0].size(), 100);
  REQUIRE(got_empty.has_value());
  REQUIRE(got_empty->empty());

  // Corrupt chunk -> CRC failure, no delivery.
  auto parts2 = frag.split(44, big).value();
  parts2[0].back() ^= 0xff;
  std::optional<std::vector<std::uint8_t>> bad;
  for (auto& p : parts2) bad = re.feed(p.data(), p.size(), 100);
  REQUIRE(!bad.has_value());
  REQUIRE(re.stats().crc_failures == 1);

  // Incomplete set expires.
  auto parts3 = frag.split(45, big).value();
  REQUIRE(!re.feed(parts3[0].data(), parts3[0].size(), 1000).has_value());
  REQUIRE(re.pending_sets() == 1);
  REQUIRE(re.sweep(3000) == 0);   // exactly at timeout: kept
  REQUIRE(re.sweep(3001) == 1);   // past: expired
  REQUIRE(re.stats().expired_sets == 1);

  // Malformed headers counted, not fatal.
  std::uint8_t tiny[4] = {1, 2, 3, 4};
  REQUIRE(!re.feed(tiny, sizeof(tiny), 0).has_value());
  REQUIRE(re.stats().malformed >= 1);
  // Oversize message refused by name.
  std::vector<std::uint8_t> huge(kMaxMessageBytes + 1, 1);
  auto refused = frag.split(46, huge);
  REQUIRE(!refused.ok());
  REQUIRE(refused.error().message.find("MessageTooLarge") !=
          std::string::npos);
}

TEST_CASE("udp raw socket loopback ephemeral", "[udp]") {
  auto a = UdpSocket::bind_to(UdpAddress::loopback(0));
  auto b = UdpSocket::bind_to(UdpAddress::loopback(0));
  REQUIRE(a.ok());
  REQUIRE(b.ok());
  REQUIRE(a.value().local_address().port != 0);
  REQUIRE(a.value().local_address().ipv4_host == 0x7f000001u);
  // Connected-UDP send path (unconnected sendto is
  // policy-blocked with EPERM in restricted environments).
  REQUIRE(a.value().connect_peer(b.value().local_address()).ok());
  REQUIRE(a.value().send_to(b.value().local_address(), bytes_of("ping"))
              .ok());
  // Connected socket refuses a different destination by name.
  auto mismatch = a.value().send_to(UdpAddress::loopback(9), bytes_of("x"));
  REQUIRE(!mismatch.ok());
  REQUIRE(mismatch.error().message.find("PeerMismatch") !=
          std::string::npos);
  std::optional<Datagram> got;
  std::uint64_t deadline = now_ms() + 2000;
  while (!got && now_ms() < deadline) {
    auto r = b.value().recv();
    REQUIRE(r.ok());
    got = r.value();
    if (!got) std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  REQUIRE(got.has_value());
  REQUIRE(got->bytes == bytes_of("ping"));
  REQUIRE(got->from.port == a.value().local_address().port);
  // Nonblocking empty recv.
  auto none = b.value().recv();
  REQUIRE(none.ok());
  REQUIRE(!none.value().has_value());
}

TEST_CASE("udp handshake reliable 200 ordered exactly once", "[udp]") {
  Pair pair;
  REQUIRE(pair.handshake());
  REQUIRE(pair.server.session_id() != 0);
  REQUIRE(pair.server.session_id() == pair.client.session_id());
  REQUIRE(pair.server.peer_address().port ==
          pair.client.local_address().port);
  // Anti-amplification: challenge never exceeds hello.
  REQUIRE(kChallengeDatagramBytes <= kHelloDatagramBytes);

  for (std::uint32_t i = 1; i <= 200; ++i) {
    std::vector<std::uint8_t> payload(4);
    std::memcpy(payload.data(), &i, 4);
    REQUIRE(pair.client.send_reliable(payload, now_ms()).ok());
  }
  std::vector<std::uint32_t> received;
  bool done = pair.pump_until([&] {
    received.clear();
    for (auto& e : pair.server_events)
      if (e.kind == SessionEvent::Kind::ReliableMessage)
        received.push_back(u32_of(e.payload));
    return received.size() == 200 &&
           pair.client.reliable_pending() == 0;
  });
  REQUIRE(done);
  for (std::uint32_t i = 0; i < 200; ++i) REQUIRE(received[i] == i + 1);
  // RTT sampled from piggybacked acks; loss estimate sane.
  REQUIRE(pair.client.stats().rtt_samples > 0);
  REQUIRE(pair.client.stats().rtt_ms_ewma >= 0);
  REQUIRE(pair.client.stats().rtt_ms_ewma < 1000);
  REQUIRE(pair.server.stats().loss_permille() < 500);
  INFO("client rtt_ms_ewma=" << pair.client.stats().rtt_ms_ewma
       << " server datagrams rx=" << pair.server.stats().datagrams_received
       << " seq_gaps=" << pair.server.stats().seq_gaps);
}

TEST_CASE("udp snapshot delta sync over wire and resync", "[udp]") {
  RegFixture fx;
  Pair pair;
  REQUIRE(pair.handshake());
  SnapshotSyncSender sender(fx.reg);
  SnapshotSyncReceiver receiver(fx.reg);

  auto round_trip = [&](const WorldState& world) {
    auto bytes = sender.encode_next(world);
    REQUIRE(bytes.ok());
    REQUIRE(pair.server.send_snapshot(bytes.value(), now_ms()).ok());
    std::size_t before = pair.client_events.size();
    bool got = pair.pump_until([&] {
      for (std::size_t i = before; i < pair.client_events.size(); ++i)
        if (pair.client_events[i].kind ==
            SessionEvent::Kind::SnapshotMessage)
          return true;
      return false;
    });
    REQUIRE(got);
    for (std::size_t i = before; i < pair.client_events.size(); ++i) {
      auto& e = pair.client_events[i];
      if (e.kind != SessionEvent::Kind::SnapshotMessage) continue;
      auto outcome = receiver.on_snapshot(e.payload);
      REQUIRE(outcome.applied.has_value());
      REQUIRE(outcome.control_reply.has_value());
      REQUIRE(pair.client.send_reliable(*outcome.control_reply, now_ms())
                  .ok());
    }
    // Control ack reaches sender.
    std::size_t sbefore = pair.server_events.size();
    bool acked = pair.pump_until([&] {
      for (std::size_t i = sbefore; i < pair.server_events.size(); ++i) {
        auto& e = pair.server_events[i];
        if (e.kind == SessionEvent::Kind::ReliableMessage &&
            sender.on_control(e.payload))
          return true;
      }
      return false;
    });
    REQUIRE(acked);
  };

  WorldState w1 = fx.world(10, 0.0f, 100);
  round_trip(w1);
  REQUIRE(world_hash(fx.reg, receiver.current().world) ==
          world_hash(fx.reg, w1));
  WorldState w2 = fx.world(10, 5.0f, 90);  // moved + damaged
  round_trip(w2);
  REQUIRE(world_hash(fx.reg, receiver.current().world) ==
          world_hash(fx.reg, w2));
  REQUIRE(sender.confirmed_seq() == 2);

  // Lost delta, unit level: encode two, deliver only the
  // second -> base mismatch -> resync -> full keyframe.
  SnapshotSyncSender s2(fx.reg);
  SnapshotSyncReceiver r2(fx.reg);
  auto first = s2.encode_next(w1).value();
  auto lost = s2.encode_next(w2).value();   // never delivered
  auto third_world = fx.world(12, 9.0f, 80);
  auto third = s2.encode_next(third_world).value();
  REQUIRE(r2.on_snapshot(first).applied.has_value());
  auto miss = r2.on_snapshot(third);
  REQUIRE(!miss.applied.has_value());
  REQUIRE(miss.resync_requested);
  REQUIRE(s2.on_control(*miss.control_reply));
  REQUIRE(s2.resyncs() == 1);
  auto full = s2.encode_next(third_world).value();
  auto recovered = r2.on_snapshot(full);
  REQUIRE(recovered.applied.has_value());
  REQUIRE(world_hash(fx.reg, r2.current().world) ==
          world_hash(fx.reg, third_world));
  // Stale snapshot dropped.
  auto stale = r2.on_snapshot(full);
  REQUIRE(stale.stale);
  (void)lost;
}

TEST_CASE("udp large message fragmentation over wire", "[udp]") {
  Pair pair;
  REQUIRE(pair.handshake());
  std::vector<std::uint8_t> big(64 * 1024);
  for (std::size_t i = 0; i < big.size(); ++i)
    big[i] = static_cast<std::uint8_t>((i >> 3) ^ i);
  REQUIRE(pair.server.send_snapshot(big, now_ms()).ok());
  bool got = pair.pump_until([&] {
    for (auto& e : pair.client_events)
      if (e.kind == SessionEvent::Kind::SnapshotMessage &&
          e.payload.size() == big.size())
        return true;
    return false;
  });
  REQUIRE(got);
  for (auto& e : pair.client_events)
    if (e.kind == SessionEvent::Kind::SnapshotMessage)
      REQUIRE(e.payload == big);
  REQUIRE(pair.server.stats().datagrams_sent > 50);  // fragmented
}

TEST_CASE("udp malformed and spoofed datagrams dropped", "[udp]") {
  SessionConfig cfg;
  cfg.handshake_timeout_ms = 400;  // pending window resets fast
  Pair pair(cfg);
  auto raw = UdpSocket::bind_to(UdpAddress::loopback(0));
  REQUIRE(raw.ok());
  auto server_addr = pair.server.local_address();
  REQUIRE(raw.value().connect_peer(server_addr).ok());
  // Garbage / bad magic (server not yet pending: dropped
  // by framing checks before any connect).
  REQUIRE(raw.value().send_to(server_addr, bytes_of("hello world!!")).ok());
  REQUIRE(raw.value()
              .send_to(server_addr, std::vector<std::uint8_t>(40, 0xaa))
              .ok());
  bool counted = pair.pump_until(
      [&] { return pair.server.stats().malformed_dropped >= 2; }, 2000);
  REQUIRE(counted);
  // Forged cookie echo (valid framing, wrong cookie).
  std::vector<std::uint8_t> forged;
  forged.insert(forged.end(), {'W', 'F', 'S', '1', 1, 3});
  forged.insert(forged.end(), {0, 0});                    // flags
  forged.insert(forged.end(), {0, 0, 0, 0});              // session
  forged.insert(forged.end(), {1, 0, 0, 0});              // seq
  forged.insert(forged.end(), {0, 0, 0, 0});              // ack_seq
  forged.insert(forged.end(), {24, 0, 0, 0});             // payload len
  forged.insert(forged.end(), 24, 0x11);                   // nonces+cookie
  REQUIRE(raw.value().send_to(server_addr, forged).ok());
  bool bad_cookie = pair.pump_until(
      [&] {
        auto& drops = pair.server.stats().drops_by_reason;
        return drops.count(DropReason::BadCookie) &&
               drops.at(DropReason::BadCookie) >= 1;
      },
      2000);
  REQUIRE(bad_cookie);
  REQUIRE(!pair.server.connected());  // forgery did not connect
  // Real client still handshakes (pending window was never
  // held by garbage: framing/cookie drops precede connect).
  REQUIRE(pair.handshake());
  REQUIRE(pair.client.send_reliable(bytes_of("still-alive"), now_ms()).ok());
  bool got = pair.pump_until([&] {
    for (auto& e : pair.server_events)
      if (e.kind == SessionEvent::Kind::ReliableMessage &&
          e.payload == bytes_of("still-alive"))
        return true;
    return false;
  });
  REQUIRE(got);
}

TEST_CASE("udp graceful disconnect and timeout detection", "[udp]") {
  {
    Pair pair;
    REQUIRE(pair.handshake());
    pair.client.disconnect(now_ms());
    bool got = pair.pump_until([&] {
      for (auto& e : pair.server_events)
        if (e.kind == SessionEvent::Kind::PeerDisconnected) return true;
      return false;
    }, 2000);
    REQUIRE(got);
    REQUIRE(pair.server.state() == SessionState::Closed);
  }
  {
    SessionConfig cfg;
    cfg.heartbeat_ms = 50;
    cfg.timeout_ms = 300;
    Pair pair(cfg);
    REQUIRE(pair.handshake());
    // Client goes silent: stop polling it entirely. Pump
    // only the server (its own heartbeats don't count as
    // received traffic).
    bool timed_out = false;
    std::uint64_t deadline = now_ms() + 3000;
    while (now_ms() < deadline && !timed_out) {
      for (auto& e : pair.server.poll(now_ms()))
        if (e.kind == SessionEvent::Kind::TimedOut) timed_out = true;
      std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    REQUIRE(timed_out);
    REQUIRE(pair.server.state() == SessionState::Closed);
  }
}

TEST_CASE("udp rate budget queues and drains", "[udp]") {
  SessionConfig cfg;
  cfg.send_rate_bytes_per_sec = 20000;  // 20 KB/s
  cfg.send_burst_bytes = 4000;
  Pair pair(cfg);
  REQUIRE(pair.handshake());
  std::vector<std::uint8_t> payload(1000, 0x5a);
  for (int i = 0; i < 10; ++i)
    REQUIRE(pair.server.send_unreliable(payload, now_ms()).ok());
  // Burst covers only part immediately; the rest drains
  // through poll() as tokens refill. All 10 arrive.
  int received = 0;
  bool done = pair.pump_until(
      [&] {
        received = 0;
        for (auto& e : pair.client_events)
          if (e.kind == SessionEvent::Kind::UnreliableMessage) ++received;
        return received == 10;
      },
      5000);
  REQUIRE(done);
  REQUIRE(received == 10);
}
