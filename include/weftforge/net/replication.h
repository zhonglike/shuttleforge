#pragma once

// Shuttleforge net: replication core (2026-12-25, UE5
// capability-gap follow-up, clean-room). Transport-
// agnostic CPU reference: component/field registry with
// dirty-by-compare delta snapshots (quantized position /
// smallest-three quaternion), reliable-ordered event
// channel with ack bitfield + retransmit, unreliable
// state channel with serial-number stale drop, client
// prediction with server correction replay, bandwidth
// meter, and a deterministic in-memory loopback link
// (loss/latency/jitter) for testing. No sockets are
// opened here and nothing claims real networking: a
// UDP transport, NAT traversal, encryption and host
// authority policy are NOT implemented (NOT_VERIFIED).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::net {

struct Vec3f {
  float x = 0, y = 0, z = 0;
};
struct Quatf {
  float x = 0, y = 0, z = 0, w = 1;
};

enum class FieldType : std::uint8_t { F32, I32, Bool, Vec3, Quat };

struct FieldDesc {
  std::string name;
  FieldType type = FieldType::F32;
  // Quantization step for F32/Vec3 (must be > 0 there).
  // Values round to the nearest multiple; unchanged
  // detection compares quantized integers, so sub-step
  // jitter does not dirty a field.
  float quant_step = 0.001f;
};
struct ComponentDesc {
  std::string name;
  std::vector<FieldDesc> fields;  // 1..64
};

struct FieldValue {
  FieldType type = FieldType::F32;
  float f[4] = {0, 0, 0, 0};  // F32: f[0]; Vec3: f[0..2]; Quat: f[0..3]=xyzw
  std::int32_t i = 0;
  bool b = false;
  static FieldValue of_float(float v) {
    FieldValue x; x.type = FieldType::F32; x.f[0] = v; return x;
  }
  static FieldValue of_int(std::int32_t v) {
    FieldValue x; x.type = FieldType::I32; x.i = v; return x;
  }
  static FieldValue of_bool(bool v) {
    FieldValue x; x.type = FieldType::Bool; x.b = v; return x;
  }
  static FieldValue of_vec3(Vec3f v) {
    FieldValue x; x.type = FieldType::Vec3;
    x.f[0] = v.x; x.f[1] = v.y; x.f[2] = v.z; return x;
  }
  static FieldValue of_quat(Quatf q) {
    FieldValue x; x.type = FieldType::Quat;
    x.f[0] = q.x; x.f[1] = q.y; x.f[2] = q.z; x.f[3] = q.w; return x;
  }
};

class ReplicationRegistry {
 public:
  Result<std::uint16_t> register_component(ComponentDesc desc) {
    if (desc.name.empty())
      return make_error(ErrorCode::InvalidArgument,
                        "replication: empty component name");
    if (desc.fields.empty() || desc.fields.size() > 64)
      return make_error(ErrorCode::InvalidArgument,
                        "replication: component field count must be 1..64");
    for (const auto& c : components_)
      if (c.name == desc.name)
        return make_error(ErrorCode::AlreadyExists,
                          "replication: duplicate component " + desc.name);
    for (std::size_t a = 0; a < desc.fields.size(); ++a) {
      const auto& f = desc.fields[a];
      if (f.name.empty())
        return make_error(ErrorCode::InvalidArgument,
                          "replication: empty field name in " + desc.name);
      if ((f.type == FieldType::F32 || f.type == FieldType::Vec3) &&
          !(f.quant_step > 0.0f && std::isfinite(f.quant_step)))
        return make_error(ErrorCode::InvalidArgument,
                          "replication: quant_step must be > 0 for " + f.name);
      for (std::size_t b = a + 1; b < desc.fields.size(); ++b)
        if (desc.fields[b].name == f.name)
          return make_error(ErrorCode::AlreadyExists,
                            "replication: duplicate field " + f.name);
    }
    auto id = static_cast<std::uint16_t>(components_.size());
    components_.push_back(std::move(desc));
    return id;
  }
  const ComponentDesc* component(std::uint16_t id) const {
    return id < components_.size() ? &components_[id] : nullptr;
  }
  std::optional<std::uint16_t> component_id(const std::string& name) const {
    for (std::size_t i = 0; i < components_.size(); ++i)
      if (components_[i].name == name) return static_cast<std::uint16_t>(i);
    return std::nullopt;
  }
  std::size_t size() const { return components_.size(); }

 private:
  std::vector<ComponentDesc> components_;
};

struct EntityState {
  // component id -> field values in desc order
  std::map<std::uint16_t, std::vector<FieldValue>> components;
};
struct WorldState {
  std::map<std::uint32_t, EntityState> entities;
};

inline Status spawn_entity(const ReplicationRegistry& reg, WorldState* world,
                           std::uint32_t entity,
                           const std::vector<std::uint16_t>& component_ids) {
  if (!world)
    return make_error(ErrorCode::InvalidArgument, "replication: null world");
  if (world->entities.count(entity))
    return make_error(ErrorCode::AlreadyExists,
                      "replication: entity already spawned");
  EntityState e;
  for (auto cid : component_ids) {
    const ComponentDesc* desc = reg.component(cid);
    if (!desc)
      return make_error(ErrorCode::NotFound,
                        "replication: unknown component id");
    if (e.components.count(cid))
      return make_error(ErrorCode::AlreadyExists,
                        "replication: duplicate component on entity");
    std::vector<FieldValue> vals;
    for (const auto& f : desc->fields) {
      FieldValue v;
      v.type = f.type;
      if (f.type == FieldType::Quat) v.f[3] = 1.0f;
      vals.push_back(v);
    }
    e.components.emplace(cid, std::move(vals));
  }
  world->entities.emplace(entity, std::move(e));
  return Status{};
}

inline Status set_field(const ReplicationRegistry& reg, WorldState* world,
                        std::uint32_t entity, std::uint16_t component,
                        const std::string& field, const FieldValue& value) {
  if (!world)
    return make_error(ErrorCode::InvalidArgument, "replication: null world");
  auto eit = world->entities.find(entity);
  if (eit == world->entities.end())
    return make_error(ErrorCode::NotFound, "replication: unknown entity");
  const ComponentDesc* desc = reg.component(component);
  if (!desc)
    return make_error(ErrorCode::NotFound, "replication: unknown component");
  auto cit = eit->second.components.find(component);
  if (cit == eit->second.components.end())
    return make_error(ErrorCode::NotFound,
                      "replication: entity lacks component " + desc->name);
  for (std::size_t i = 0; i < desc->fields.size(); ++i) {
    if (desc->fields[i].name != field) continue;
    if (value.type != desc->fields[i].type)
      return make_error(ErrorCode::InvalidArgument,
                        "replication: field type mismatch for " + field);
    for (float v : value.f)
      if (!std::isfinite(v))
        return make_error(ErrorCode::InvalidArgument,
                          "replication: non-finite field value for " + field);
    cit->second[i] = value;
    return Status{};
  }
  return make_error(ErrorCode::NotFound, "replication: unknown field " + field);
}

namespace detail {
struct Writer {
  std::vector<std::uint8_t> out;
  void u8(std::uint8_t v) { out.push_back(v); }
  void u32(std::uint32_t v) {
    for (int i = 0; i < 4; ++i) out.push_back(std::uint8_t(v >> (8 * i)));
  }
  void varuint(std::uint64_t v) {
    do {
      std::uint8_t byte = std::uint8_t(v & 0x7f);
      v >>= 7;
      if (v) byte |= 0x80;
      out.push_back(byte);
    } while (v);
  }
  void zigzag(std::int64_t v) {
    varuint(static_cast<std::uint64_t>((v << 1) ^ (v >> 63)));
  }
  void i16(std::int16_t v) {
    out.push_back(std::uint8_t(v & 0xff));
    out.push_back(std::uint8_t((v >> 8) & 0xff));
  }
};
struct Reader {
  const std::uint8_t* p = nullptr;
  std::size_t left = 0;
  bool ok = true;
  std::uint8_t u8() {
    if (left < 1) { ok = false; return 0; }
    --left; return *p++;
  }
  std::uint32_t u32() {
    std::uint32_t v = 0;
    for (int i = 0; i < 4; ++i) v |= std::uint32_t(u8()) << (8 * i);
    return v;
  }
  std::uint64_t varuint() {
    std::uint64_t v = 0;
    for (int shift = 0; shift < 64; shift += 7) {
      std::uint8_t byte = u8();
      if (!ok) return 0;
      v |= std::uint64_t(byte & 0x7f) << shift;
      if (!(byte & 0x80)) return v;
    }
    ok = false;
    return 0;
  }
  std::int64_t zigzag() {
    std::uint64_t u = varuint();
    return static_cast<std::int64_t>((u >> 1) ^ (~(u & 1) + 1));
  }
  std::int16_t i16() {
    std::uint16_t lo = u8(), hi = u8();
    return static_cast<std::int16_t>(lo | (hi << 8));
  }
};

inline std::int64_t quantize(float v, float step) {
  return static_cast<std::int64_t>(std::llround(double(v) / double(step)));
}
// Canonical quantized key of a field, for change detection.
inline std::vector<std::int64_t> field_key(const FieldDesc& d,
                                           const FieldValue& v) {
  switch (d.type) {
    case FieldType::Bool: return {v.b ? 1 : 0};
    case FieldType::I32: return {v.i};
    case FieldType::F32: return {quantize(v.f[0], d.quant_step)};
    case FieldType::Vec3:
      return {quantize(v.f[0], d.quant_step), quantize(v.f[1], d.quant_step),
              quantize(v.f[2], d.quant_step)};
    case FieldType::Quat: {
      float q[4] = {v.f[0], v.f[1], v.f[2], v.f[3]};
      float len = std::sqrt(q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3]);
      if (len <= 0) { q[0] = q[1] = q[2] = 0; q[3] = 1; len = 1; }
      int largest = 0;
      for (int i = 1; i < 4; ++i)
        if (std::fabs(q[i]) > std::fabs(q[largest])) largest = i;
      float sign = q[largest] < 0 ? -1.0f : 1.0f;
      std::vector<std::int64_t> key{largest};
      for (int i = 0; i < 4; ++i) {
        if (i == largest) continue;
        float c = sign * q[i] / len;  // in [-sqrt(1/2), sqrt(1/2)]
        key.push_back(static_cast<std::int64_t>(
            std::llround(double(c) * 32767.0 / 0.7071067811865476)));
      }
      return key;
    }
  }
  return {};
}
inline void write_field(Writer& w, const FieldDesc& d, const FieldValue& v) {
  auto key = field_key(d, v);
  if (d.type == FieldType::Quat) {
    w.u8(static_cast<std::uint8_t>(key[0]));
    for (std::size_t i = 1; i < key.size(); ++i)
      w.i16(static_cast<std::int16_t>(std::clamp<std::int64_t>(key[i], -32767, 32767)));
    return;
  }
  for (auto k : key) w.zigzag(k);
}
inline bool read_field(Reader& r, const FieldDesc& d, FieldValue* out) {
  FieldValue v;
  v.type = d.type;
  switch (d.type) {
    case FieldType::Bool: v.b = r.u8() != 0; break;
    case FieldType::I32: v.i = static_cast<std::int32_t>(r.zigzag()); break;
    case FieldType::F32:
      v.f[0] = float(double(r.zigzag()) * double(d.quant_step)); break;
    case FieldType::Vec3:
      for (int i = 0; i < 3; ++i)
        v.f[i] = float(double(r.zigzag()) * double(d.quant_step));
      break;
    case FieldType::Quat: {
      int largest = r.u8();
      if (largest > 3) { r.ok = false; return false; }
      float q[4] = {0, 0, 0, 0};
      double sum_sq = 0;
      for (int i = 0; i < 4; ++i) {
        if (i == largest) continue;
        double c = double(r.i16()) / 32767.0 * 0.7071067811865476;
        q[i] = float(c);
        sum_sq += c * c;
      }
      q[largest] = float(std::sqrt(std::max(0.0, 1.0 - sum_sq)));
      for (int i = 0; i < 4; ++i) v.f[i] = q[i];
      break;
    }
  }
  if (!r.ok) return false;
  *out = v;
  return true;
}
}  // namespace detail

struct Snapshot {
  std::uint32_t seq = 0;
  WorldState world;
};

// Delta of `current` against `base` (the last snapshot
// the receiver acknowledged). Entities/components absent
// from base are sent full; present ones send only fields
// whose quantized key changed. Removed entities listed.
inline Result<std::vector<std::uint8_t>> encode_delta(
    const ReplicationRegistry& reg, const Snapshot& base,
    const Snapshot& current) {
  detail::Writer w;
  w.u8('W'); w.u8('F'); w.u8('R'); w.u8('1');
  w.u32(current.seq);
  w.u32(base.seq);
  std::vector<std::uint32_t> removed;
  for (const auto& [id, e] : base.world.entities)
    if (!current.world.entities.count(id)) removed.push_back(id);
  w.varuint(removed.size());
  for (auto id : removed) w.varuint(id);
  // Count entities that actually carry changes (or are new).
  struct EntPlan {
    std::uint32_t id;
    bool is_new;
    std::vector<std::pair<std::uint16_t, std::uint64_t>> comps;  // mask, ~0=full
  };
  std::vector<EntPlan> plans;
  for (const auto& [id, ent] : current.world.entities) {
    auto bit = base.world.entities.find(id);
    EntPlan plan{id, bit == base.world.entities.end(), {}};
    for (const auto& [cid, vals] : ent.components) {
      const ComponentDesc* desc = reg.component(cid);
      if (!desc)
        return make_error(ErrorCode::NotFound,
                          "replication: encode unknown component id");
      if (vals.size() != desc->fields.size())
        return make_error(ErrorCode::InvalidArgument,
                          "replication: encode field count mismatch");
      if (plan.is_new || !bit->second.components.count(cid)) {
        plan.comps.emplace_back(cid, ~std::uint64_t{0});
        continue;
      }
      const auto& base_vals = bit->second.components.at(cid);
      std::uint64_t mask = 0;
      for (std::size_t i = 0; i < vals.size(); ++i)
        if (detail::field_key(desc->fields[i], vals[i]) !=
            detail::field_key(desc->fields[i], base_vals[i]))
          mask |= std::uint64_t{1} << i;
      if (mask) plan.comps.emplace_back(cid, mask);
    }
    if (plan.is_new || !plan.comps.empty()) plans.push_back(std::move(plan));
  }
  w.varuint(plans.size());
  for (const auto& plan : plans) {
    w.varuint(plan.id);
    w.u8(plan.is_new ? 1 : 0);
    w.varuint(plan.comps.size());
    const EntityState& ent = current.world.entities.at(plan.id);
    for (const auto& [cid, mask] : plan.comps) {
      const ComponentDesc* desc = reg.component(cid);
      w.varuint(cid);
      bool full = mask == ~std::uint64_t{0};
      w.u8(full ? 1 : 0);
      if (!full) w.varuint(mask);
      const auto& vals = ent.components.at(cid);
      for (std::size_t i = 0; i < vals.size(); ++i)
        if (full || (mask & (std::uint64_t{1} << i)))
          detail::write_field(w, desc->fields[i], vals[i]);
    }
  }
  return w.out;
}

inline Result<Snapshot> decode_delta(const ReplicationRegistry& reg,
                                     const Snapshot& base,
                                     const std::vector<std::uint8_t>& bytes) {
  auto fail = [](const char* msg) {
    return make_error(ErrorCode::ParseError, std::string("replication: ") + msg);
  };
  detail::Reader r{bytes.data(), bytes.size(), true};
  if (r.u8() != 'W' || r.u8() != 'F' || r.u8() != 'R' || r.u8() != '1')
    return fail("bad snapshot magic");
  Snapshot out;
  out.seq = r.u32();
  std::uint32_t base_seq = r.u32();
  if (!r.ok) return fail("truncated snapshot header");
  if (base_seq != base.seq)
    return make_error(ErrorCode::InvalidArgument,
                      "replication: delta base_seq mismatch (need full resync)");
  out.world = base.world;
  std::uint64_t removed = r.varuint();
  for (std::uint64_t i = 0; i < removed; ++i)
    out.world.entities.erase(static_cast<std::uint32_t>(r.varuint()));
  std::uint64_t ent_count = r.varuint();
  if (!r.ok || ent_count > 1000000) return fail("bad entity count");
  for (std::uint64_t e = 0; e < ent_count; ++e) {
    auto id = static_cast<std::uint32_t>(r.varuint());
    bool is_new = r.u8() != 0;
    std::uint64_t comp_count = r.varuint();
    if (!r.ok || comp_count > 4096) return fail("bad component count");
    EntityState& ent = out.world.entities[id];
    if (is_new) ent.components.clear();
    for (std::uint64_t c = 0; c < comp_count; ++c) {
      auto cid = static_cast<std::uint16_t>(r.varuint());
      const ComponentDesc* desc = reg.component(cid);
      if (!desc) return fail("unknown component id in delta");
      bool full = r.u8() != 0;
      std::uint64_t mask = full ? ~std::uint64_t{0} : r.varuint();
      auto& vals = ent.components[cid];
      if (vals.size() != desc->fields.size()) {
        vals.assign(desc->fields.size(), FieldValue{});
        for (std::size_t i = 0; i < vals.size(); ++i) {
          vals[i].type = desc->fields[i].type;
          if (desc->fields[i].type == FieldType::Quat) vals[i].f[3] = 1.0f;
        }
        if (!full) return fail("partial delta for absent component");
      }
      for (std::size_t i = 0; i < vals.size(); ++i) {
        if (!full && !(mask & (std::uint64_t{1} << i))) continue;
        if (!detail::read_field(r, desc->fields[i], &vals[i]))
          return fail("truncated field data");
      }
    }
  }
  if (!r.ok) return fail("truncated snapshot");
  return out;
}

// Deterministic hash over the canonical full encoding.
inline std::uint64_t world_hash(const ReplicationRegistry& reg,
                                const WorldState& world) {
  Snapshot empty{0, {}}, cur{0, world};
  auto bytes = encode_delta(reg, empty, cur);
  std::uint64_t h = 1469598103934665603ull;
  if (bytes.ok())
    for (auto byte : bytes.value()) {
      h ^= byte;
      h *= 1099511628211ull;
    }
  return h;
}

// --- Reliable ordered event channel -------------------
struct ReliablePacket {
  std::uint32_t id = 0;
  std::vector<std::uint8_t> payload;
};
struct ReliableAck {
  std::uint32_t base = 0;      // all ids <= base received
  std::uint32_t bitfield = 0;  // bit i: id base+1+i received
};

class ReliableSender {
 public:
  std::uint32_t enqueue(std::vector<std::uint8_t> payload) {
    std::uint32_t id = next_id_++;
    pending_.emplace(id, Pending{std::move(payload), 0, false});
    return id;
  }
  // New packets plus unacked ones whose RTO elapsed.
  std::vector<ReliablePacket> poll_outgoing(std::uint64_t now_tick,
                                            std::uint64_t rto_ticks) {
    std::vector<ReliablePacket> out;
    for (auto& [id, p] : pending_) {
      if (!p.sent || now_tick >= p.last_sent + rto_ticks) {
        if (p.sent) ++retransmits_;
        p.sent = true;
        p.last_sent = now_tick;
        out.push_back(ReliablePacket{id, p.payload});
      }
    }
    return out;
  }
  void on_ack(const ReliableAck& ack) {
    for (auto it = pending_.begin(); it != pending_.end();) {
      bool done = it->first <= ack.base ||
                  (it->first > ack.base && it->first <= ack.base + 32 &&
                   (ack.bitfield & (1u << (it->first - ack.base - 1))));
      it = done ? pending_.erase(it) : std::next(it);
    }
  }
  std::size_t pending_count() const { return pending_.size(); }
  std::uint64_t retransmits() const { return retransmits_; }

 private:
  struct Pending {
    std::vector<std::uint8_t> payload;
    std::uint64_t last_sent = 0;
    bool sent = false;
  };
  std::uint32_t next_id_ = 1;
  std::map<std::uint32_t, Pending> pending_;
  std::uint64_t retransmits_ = 0;
};

class ReliableReceiver {
 public:
  // Returns payloads newly deliverable in order.
  std::vector<std::vector<std::uint8_t>> on_packet(const ReliablePacket& pkt) {
    std::vector<std::vector<std::uint8_t>> delivered;
    if (pkt.id < next_expected_ || buffered_.count(pkt.id)) {
      ++duplicates_;
      return delivered;
    }
    buffered_.emplace(pkt.id, pkt.payload);
    while (true) {
      auto it = buffered_.find(next_expected_);
      if (it == buffered_.end()) break;
      delivered.push_back(it->second);
      buffered_.erase(it);
      ++next_expected_;
    }
    return delivered;
  }
  ReliableAck make_ack() const {
    ReliableAck ack;
    ack.base = next_expected_ - 1;
    for (std::uint32_t i = 0; i < 32; ++i)
      if (buffered_.count(ack.base + 1 + i)) ack.bitfield |= 1u << i;
    return ack;
  }
  std::uint64_t duplicates() const { return duplicates_; }

 private:
  std::uint32_t next_expected_ = 1;
  std::map<std::uint32_t, std::vector<std::uint8_t>> buffered_;
  std::uint64_t duplicates_ = 0;
};

// --- Unreliable state channel: stale drop -------------
class UnreliableReceiver {
 public:
  bool accept(std::uint16_t seq) {
    if (!last_) {
      last_ = seq;
      return true;
    }
    // Serial-number arithmetic: newer iff forward distance
    // in (0, 32768).
    auto diff = static_cast<std::int16_t>(seq - *last_);
    if (diff <= 0) {
      ++dropped_stale_;
      return false;
    }
    last_ = seq;
    return true;
  }
  std::uint64_t dropped_stale() const { return dropped_stale_; }

 private:
  std::optional<std::uint16_t> last_;
  std::uint64_t dropped_stale_ = 0;
};

// --- Deterministic loopback link (test transport) -----
class LoopbackLink {
 public:
  struct Config {
    std::uint64_t latency_ticks = 2;
    std::uint64_t jitter_ticks = 0;   // extra delay 0..jitter
    std::uint32_t loss_permille = 0;  // 0..1000
    std::uint64_t seed = 1;
  };
  explicit LoopbackLink(Config cfg) : cfg_(cfg), rng_(cfg.seed) {}
  // Returns false when the packet is (simulated) lost.
  bool send(std::vector<std::uint8_t> bytes, std::uint64_t now_tick) {
    if (cfg_.loss_permille && next_rand() % 1000 < cfg_.loss_permille) {
      ++lost_;
      return false;
    }
    std::uint64_t delay = cfg_.latency_ticks +
        (cfg_.jitter_ticks ? next_rand() % (cfg_.jitter_ticks + 1) : 0);
    in_flight_.push_back(InFlight{now_tick + delay, order_++, std::move(bytes)});
    return true;
  }
  std::vector<std::vector<std::uint8_t>> poll(std::uint64_t now_tick) {
    std::vector<InFlight> due, keep;
    for (auto& f : in_flight_)
      (f.deliver <= now_tick ? due : keep).push_back(std::move(f));
    in_flight_ = std::move(keep);
    std::sort(due.begin(), due.end(), [](const InFlight& a, const InFlight& b) {
      return a.deliver != b.deliver ? a.deliver < b.deliver
                                    : a.order < b.order;
    });
    std::vector<std::vector<std::uint8_t>> out;
    for (auto& f : due) out.push_back(std::move(f.bytes));
    return out;
  }
  std::uint64_t lost() const { return lost_; }

 private:
  struct InFlight {
    std::uint64_t deliver, order;
    std::vector<std::uint8_t> bytes;
  };
  std::uint64_t next_rand() {  // splitmix64
    std::uint64_t z = (rng_ += 0x9e3779b97f4a7c15ull);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
  }
  Config cfg_;
  std::uint64_t rng_;
  std::uint64_t order_ = 0;
  std::uint64_t lost_ = 0;
  std::vector<InFlight> in_flight_;
};

// --- Client prediction + server correction ------------
struct KinematicState {
  Vec3f pos, vel;
};
inline KinematicState kinematic_step(KinematicState s, Vec3f accel, float dt) {
  s.vel.x += accel.x * dt;
  s.vel.y += accel.y * dt;
  s.vel.z += accel.z * dt;
  s.pos.x += s.vel.x * dt;
  s.pos.y += s.vel.y * dt;
  s.pos.z += s.vel.z * dt;
  return s;
}
inline float distance(Vec3f a, Vec3f b) {
  float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}

class Predictor {
 public:
  explicit Predictor(float dt) : dt_(dt) {}
  void reset(KinematicState state) {
    state_ = state;
    tick_ = 0;
    history_.clear();
    history_[0] = Record{Vec3f{}, state};
  }
  // Apply one local input tick, predicting immediately.
  KinematicState apply_input(Vec3f accel) {
    state_ = kinematic_step(state_, accel, dt_);
    ++tick_;
    history_[tick_] = Record{accel, state_};
    return state_;
  }
  struct Correction {
    float error_before_m = 0;  // predicted vs authoritative at snapshot tick
    float shift_m = 0;         // how far current prediction moved
  };
  // Rewind to the authoritative state at `snapshot_tick`
  // and replay buffered inputs after it.
  Result<Correction> on_server_snapshot(std::uint32_t snapshot_tick,
                                        KinematicState authoritative) {
    auto it = history_.find(snapshot_tick);
    if (it == history_.end())
      return make_error(ErrorCode::NotFound,
                        "replication: snapshot tick outside input buffer");
    Correction c;
    c.error_before_m = distance(it->second.state.pos, authoritative.pos);
    Vec3f before = state_.pos;
    KinematicState s = authoritative;
    history_[snapshot_tick].state = authoritative;
    for (std::uint32_t t = snapshot_tick + 1; t <= tick_; ++t) {
      s = kinematic_step(s, history_[t].accel, dt_);
      history_[t].state = s;
    }
    state_ = s;
    c.shift_m = distance(before, state_.pos);
    // Prune inputs the server has confirmed past.
    while (!history_.empty() && history_.begin()->first < snapshot_tick)
      history_.erase(history_.begin());
    return c;
  }
  KinematicState state() const { return state_; }
  std::uint32_t tick() const { return tick_; }

 private:
  struct Record {
    Vec3f accel;
    KinematicState state;
  };
  float dt_;
  KinematicState state_{};
  std::uint32_t tick_ = 0;
  std::map<std::uint32_t, Record> history_;
};

// --- Bandwidth meter ----------------------------------
class BandwidthMeter {
 public:
  void add(std::size_t bytes, std::uint64_t tick) {
    total_bytes_ += bytes;
    ++packets_;
    window_.emplace_back(tick, bytes);
  }
  std::uint64_t total_bytes() const { return total_bytes_; }
  std::uint64_t packets() const { return packets_; }
  // Bytes/sec over the trailing window (ticks at tick_rate).
  double rate_bytes_per_sec(std::uint64_t now_tick, std::uint64_t window_ticks,
                            double tick_rate) {
    while (!window_.empty() && window_.front().first + window_ticks <= now_tick)
      window_.pop_front();
    std::uint64_t sum = 0;
    for (const auto& [t, b] : window_) sum += b;
    double seconds = double(window_ticks) / tick_rate;
    return seconds > 0 ? double(sum) / seconds : 0.0;
  }
  bool over_budget(std::uint64_t now_tick, std::uint64_t window_ticks,
                   double tick_rate, double cap_bytes_per_sec) {
    return rate_bytes_per_sec(now_tick, window_ticks, tick_rate) >
           cap_bytes_per_sec;
  }

 private:
  std::uint64_t total_bytes_ = 0;
  std::uint64_t packets_ = 0;
  std::deque<std::pair<std::uint64_t, std::size_t>> window_;
};

}  // namespace wf::net
