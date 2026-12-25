// WEFTFORGE physics: WFPH persistence file format (WF-M5-008 P1).
// See physics_save_format.h for the format contract.

#include "weftforge/physics/physics_save_format.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <set>

#include "weftforge/core/serialization.h"
#include "weftforge/core/sha256.h"

namespace wf::physics {
namespace {

Error parse_error(std::string message) {
  return make_error(ErrorCode::ParseError, std::move(message));
}
Error invalid_arg(std::string message) {
  return make_error(ErrorCode::InvalidArgument, std::move(message));
}

// --- Overflow-checked arithmetic -----------------------------------

bool checked_add(std::uint64_t a, std::uint64_t b, std::uint64_t& out) {
  out = a + b;
  return out >= a;
}
bool checked_mul(std::uint64_t a, std::uint64_t b, std::uint64_t& out) {
  if (a != 0 && b > UINT64_MAX / a) return false;
  out = a * b;
  return true;
}

// --- Byte writer / reader -------------------------------------------

struct Writer {
  std::vector<std::uint8_t> out;
  void bytes(const void* data, std::size_t size) {
    const auto* p = static_cast<const std::uint8_t*>(data);
    out.insert(out.end(), p, p + size);
  }
  void u8(std::uint8_t v) { out.push_back(v); }
  void u32(std::uint32_t v) {
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
  }
  void i32(std::int32_t v) { u32(static_cast<std::uint32_t>(v)); }
  void u64(std::uint64_t v) {
    for (int i = 0; i < 8; ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
  }
  void f32_bits(float v) {  // bit-exact: no -0.0 normalization
    std::uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    u32(bits);
  }
  void f64_bits(double v) {
    std::uint64_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    u64(bits);
  }
  void vec3(const Vec3& v) {
    f32_bits(v.x);
    f32_bits(v.y);
    f32_bits(v.z);
  }
  void quat(const Quat& q) {
    f32_bits(q.x);
    f32_bits(q.y);
    f32_bits(q.z);
    f32_bits(q.w);
  }
  void body_id(const BodyId& id) {
    u64(id.high);
    u64(id.low);
  }
  void world_pos(const world::WorldPosition& p) {
    f64_bits(p.x);
    f64_bits(p.y);
    f64_bits(p.z);
  }
  void pad(std::size_t n) { out.insert(out.end(), n, 0); }
};

struct Reader {
  const std::uint8_t* data = nullptr;
  std::size_t size = 0;
  std::size_t pos = 0;
  std::string context;

  std::size_t remaining() const { return size - pos; }

  Result<std::uint8_t> u8() {
    if (remaining() < 1) return parse_error(context + ": truncated u8");
    return data[pos++];
  }
  Result<std::uint32_t> u32() {
    if (remaining() < 4) return parse_error(context + ": truncated u32");
    std::uint32_t v = 0;
    for (int i = 0; i < 4; ++i) v |= static_cast<std::uint32_t>(data[pos + i]) << (8 * i);
    pos += 4;
    return v;
  }
  Result<std::int32_t> i32() {
    auto v = u32();
    if (!v) return v.error();
    return static_cast<std::int32_t>(v.value());
  }
  Result<std::uint64_t> u64() {
    if (remaining() < 8) return parse_error(context + ": truncated u64");
    std::uint64_t v = 0;
    for (int i = 0; i < 8; ++i) v |= static_cast<std::uint64_t>(data[pos + i]) << (8 * i);
    pos += 8;
    return v;
  }
  Result<float> f32_bits() {
    auto v = u32();
    if (!v) return v.error();
    float f = 0.0f;
    const std::uint32_t bits = v.value();
    std::memcpy(&f, &bits, sizeof(f));
    return f;
  }
  Result<double> f64_bits() {
    auto v = u64();
    if (!v) return v.error();
    double d = 0.0;
    const std::uint64_t bits = v.value();
    std::memcpy(&d, &bits, sizeof(d));
    return d;
  }
  Status skip(std::size_t n, const char* what) {
    if (remaining() < n)
      return parse_error(context + ": truncated " + what);
    pos += n;
    return ok_status();
  }
  // Reserved/pad bytes must be zero (format hardening).
  Status zero_pad(std::size_t n, const char* what) {
    if (remaining() < n)
      return parse_error(context + ": truncated " + what);
    for (std::size_t i = 0; i < n; ++i) {
      if (data[pos + i] != 0)
        return parse_error(context + ": nonzero reserved byte in " + what);
    }
    pos += n;
    return ok_status();
  }
  Result<Vec3> vec3() {
    auto x = f32_bits();
    if (!x) return x.error();
    auto y = f32_bits();
    if (!y) return y.error();
    auto z = f32_bits();
    if (!z) return z.error();
    return Vec3{x.value(), y.value(), z.value()};
  }
  Result<Quat> quat() {
    auto x = f32_bits();
    if (!x) return x.error();
    auto y = f32_bits();
    if (!y) return y.error();
    auto z = f32_bits();
    if (!z) return z.error();
    auto w = f32_bits();
    if (!w) return w.error();
    return Quat{x.value(), y.value(), z.value(), w.value()};
  }
  Result<BodyId> body_id() {
    auto hi = u64();
    if (!hi) return hi.error();
    auto lo = u64();
    if (!lo) return lo.error();
    return BodyId{hi.value(), lo.value()};
  }
  Result<world::WorldPosition> world_pos() {
    auto x = f64_bits();
    if (!x) return x.error();
    auto y = f64_bits();
    if (!y) return y.error();
    auto z = f64_bits();
    if (!z) return z.error();
    return world::WorldPosition{x.value(), y.value(), z.value()};
  }
};

template <typename T>
Result<T> read_or(Reader& r, Result<T> (Reader::*fn)()) {
  return (r.*fn)();
}

#define WF_READ(expr)                                     \
  do {                                                    \
    auto _r = (expr);                                     \
    if (!_r) return _r.error();                           \
  } while (0)

// --- File assembly ----------------------------------------------------

struct SectionPayload {
  WfphSectionType type;
  bool required;
  std::vector<std::uint8_t> payload;
};

std::vector<std::uint8_t> assemble_file(const WfphFileHeader& header,
                                        const std::vector<SectionPayload>& sections) {
  Writer w;
  // Reserve the exact final size up front: vector growth would
  // transiently double the buffer and break the S21 save peak
  // bound (design s.15.4).
  std::size_t total = kWfphHeaderBytes + sections.size() * kWfphSectionEntryBytes + 32;
  for (const SectionPayload& s : sections) total += s.payload.size();
  w.out.reserve(total);
  w.bytes("WFPH", 4);
  w.u32(header.format_version);
  w.u32(static_cast<std::uint32_t>(kWfphHeaderBytes));
  w.u32(header.state_version);
  w.u32(static_cast<std::uint32_t>(header.kind));
  w.i32(header.coord.cx);
  w.i32(header.coord.cz);
  w.u32(header.body_count);
  w.u64(header.salt_check);
  w.u64(header.step_index);
  w.u32(static_cast<std::uint32_t>(sections.size()));
  w.u32(0);  // reserved
  w.u64(0);  // reserved
  // Section table.
  std::uint64_t offset = kWfphHeaderBytes +
                         sections.size() * kWfphSectionEntryBytes;
  for (const SectionPayload& s : sections) {
    w.u32(static_cast<std::uint32_t>(s.type));
    w.u32(s.required ? 1u : 0u);
    w.u64(offset);
    w.u64(s.payload.size());
    w.u32(crc32(s.payload.data(), s.payload.size()));
    w.u32(0);  // reserved
    offset += s.payload.size();
  }
  for (const SectionPayload& s : sections) w.bytes(s.payload.data(), s.payload.size());
  const Sha256Digest digest = sha256(w.out.data(), w.out.size());
  w.bytes(digest.bytes, sizeof(digest.bytes));
  return std::move(w.out);
}

struct ParsedFile {
  WfphFileHeader header;
  std::vector<WfphSectionInfo> sections;
  std::map<std::uint32_t, std::pair<const std::uint8_t*, std::size_t>> payloads;
  std::string sha256_hex;
};

Result<ParsedFile> parse_file_structure(const std::uint8_t* data, std::size_t size,
                                        WfphFileKind expected_kind) {
  if (data == nullptr || size < kWfphHeaderBytes + kWfphTrailerBytes)
    return parse_error("wfph: file too small for header + trailer");
  Reader r{data, size, 0, "wfph header"};
  if (std::memcmp(data, "WFPH", 4) != 0) return parse_error("wfph: bad magic");
  r.pos = 4;
  ParsedFile parsed;
  auto format_version = r.u32();
  if (!format_version) return format_version.error();
  if (format_version.value() != kWfphFormatVersion)
    return parse_error("wfph: unsupported format_version " +
                       std::to_string(format_version.value()) + " (supported " +
                       std::to_string(kWfphFormatVersion) + ")");
  parsed.header.format_version = format_version.value();
  auto header_length = r.u32();
  if (!header_length) return header_length.error();
  if (header_length.value() != kWfphHeaderBytes)
    return parse_error("wfph: header_length " + std::to_string(header_length.value()) +
                       " != " + std::to_string(kWfphHeaderBytes));
  auto state_version = r.u32();
  if (!state_version) return state_version.error();
  if (state_version.value() < kPhysicsStateMinSupportedVersion ||
      state_version.value() > kPhysicsStateVersion)
    return parse_error("wfph: unsupported state_version " +
                       std::to_string(state_version.value()) + " (supported " +
                       std::to_string(kPhysicsStateMinSupportedVersion) + ".." +
                       std::to_string(kPhysicsStateVersion) + ")");
  parsed.header.state_version = state_version.value();
  auto kind = r.u32();
  if (!kind) return kind.error();
  if (kind.value() != static_cast<std::uint32_t>(WfphFileKind::Chunk) &&
      kind.value() != static_cast<std::uint32_t>(WfphFileKind::Header))
    return parse_error("wfph: unknown file kind " + std::to_string(kind.value()));
  parsed.header.kind = static_cast<WfphFileKind>(kind.value());
  if (parsed.header.kind != expected_kind)
    return parse_error(std::string("wfph: file kind is ") +
                       to_string(parsed.header.kind) + ", expected " +
                       to_string(expected_kind));
  auto cx = r.i32();
  if (!cx) return cx.error();
  auto cz = r.i32();
  if (!cz) return cz.error();
  parsed.header.coord = world::ChunkCoord{cx.value(), cz.value()};
  auto body_count = r.u32();
  if (!body_count) return body_count.error();
  parsed.header.body_count = body_count.value();
  auto salt = r.u64();
  if (!salt) return salt.error();
  parsed.header.salt_check = salt.value();
  auto step = r.u64();
  if (!step) return step.error();
  parsed.header.step_index = step.value();
  auto section_count = r.u32();
  if (!section_count) return section_count.error();
  if (section_count.value() > kWfphMaxSections)
    return parse_error("wfph: section_count " + std::to_string(section_count.value()) +
                       " exceeds cap " + std::to_string(kWfphMaxSections));
  if (Status s = r.zero_pad(4, "header reserved"); !s) return s.error();
  if (Status s = r.zero_pad(8, "header reserved"); !s) return s.error();

  const std::uint64_t table_bytes =
      static_cast<std::uint64_t>(section_count.value()) * kWfphSectionEntryBytes;
  std::uint64_t payload_begin = 0;
  if (!checked_add(kWfphHeaderBytes, table_bytes, payload_begin))
    return parse_error("wfph: section table size overflow");
  const std::uint64_t payload_end_limit = size - kWfphTrailerBytes;
  if (payload_begin > payload_end_limit)
    return parse_error("wfph: section table extends past file payload");

  std::set<std::uint32_t> seen_types;
  std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges;
  for (std::uint32_t i = 0; i < section_count.value(); ++i) {
    Reader sr{data + kWfphHeaderBytes + i * kWfphSectionEntryBytes,
              kWfphSectionEntryBytes, 0, "wfph section table"};
    auto type = sr.u32();
    if (!type) return type.error();
    auto flags = sr.u32();
    if (!flags) return flags.error();
    if ((flags.value() & ~1u) != 0)
      return parse_error("wfph: unknown section flags " + std::to_string(flags.value()));
    auto offset = sr.u64();
    if (!offset) return offset.error();
    auto length = sr.u64();
    if (!length) return length.error();
    auto crc = sr.u32();
    if (!crc) return crc.error();
    if (Status s = sr.zero_pad(4, "section reserved"); !s) return s.error();
    if (!seen_types.insert(type.value()).second)
      return parse_error("wfph: duplicate section type " + std::to_string(type.value()));
    std::uint64_t end = 0;
    if (!checked_add(offset.value(), length.value(), end))
      return parse_error("wfph: section offset+length overflow (type " +
                         std::to_string(type.value()) + ")");
    if (offset.value() < payload_begin || end > payload_end_limit)
      return parse_error("wfph: section out of bounds (type " +
                         std::to_string(type.value()) + ")");
    for (const auto& range : ranges) {
      if (offset.value() < range.second && range.first < end)
        return parse_error("wfph: overlapping sections (type " +
                           std::to_string(type.value()) + ")");
    }
    ranges.emplace_back(offset.value(), end);
    WfphSectionInfo info;
    info.type = type.value();
    info.required = (flags.value() & 1u) != 0;
    info.offset = offset.value();
    info.length = length.value();
    info.crc32 = crc.value();
    parsed.sections.push_back(info);
  }

  // Integrity before interpretation: trailer SHA-256, then CRCs.
  const Sha256Digest digest = sha256(data, size - kWfphTrailerBytes);
  if (std::memcmp(digest.bytes, data + size - kWfphTrailerBytes, kWfphTrailerBytes) != 0)
    return parse_error("wfph: manifest SHA-256 mismatch");
  parsed.sha256_hex = digest.hex();
  for (WfphSectionInfo& info : parsed.sections) {
    const std::uint8_t* payload = data + info.offset;
    if (crc32(payload, static_cast<std::size_t>(info.length)) != info.crc32)
      return parse_error("wfph: section CRC mismatch (type " +
                         std::to_string(info.type) + ")");
    const bool known =
        info.type == static_cast<std::uint32_t>(WfphSectionType::Bodies) ||
        info.type == static_cast<std::uint32_t>(WfphSectionType::Characters) ||
        info.type == static_cast<std::uint32_t>(WfphSectionType::HeaderInfo) ||
        info.type == static_cast<std::uint32_t>(WfphSectionType::Descriptors) ||
        info.type == static_cast<std::uint32_t>(WfphSectionType::WarmStart) ||
        info.type == static_cast<std::uint32_t>(WfphSectionType::PersistentPoints);
    if (!known) {
      if (info.required)
        return parse_error("wfph: unknown required section type " +
                           std::to_string(info.type));
      info.skipped = true;
      continue;
    }
    parsed.payloads[info.type] = {payload, static_cast<std::size_t>(info.length)};
  }
  return parsed;
}

const std::pair<const std::uint8_t*, std::size_t>* find_section(
    const ParsedFile& parsed, WfphSectionType type) {
  auto it = parsed.payloads.find(static_cast<std::uint32_t>(type));
  return it == parsed.payloads.end() ? nullptr : &it->second;
}

// --- Body / character record codecs -----------------------------------

void write_body_record(const PhysicsBodyRecord& rec, std::uint32_t state_version,
                       Writer& w) {
  w.body_id(rec.id);
  w.u32(static_cast<std::uint32_t>(rec.type));
  w.world_pos(rec.position);
  w.quat(rec.orientation);
  w.bytes(rec.shape.content_hash.data(), rec.shape.content_hash.size());
  w.f32_bits(rec.material.static_friction);
  w.f32_bits(rec.material.dynamic_friction);
  w.f32_bits(rec.material.restitution);
  w.f32_bits(rec.material.density);
  w.u32(rec.filter.layer);
  w.u32(rec.filter.mask);
  if (state_version < 2) return;
  w.vec3(rec.linear_velocity);
  w.vec3(rec.angular_velocity);
  w.u8(rec.sleeping ? 1 : 0);
  w.pad(7);
  w.f64_bits(rec.sleep_timer_seconds);
  w.vec3(rec.collider_half_extents);
  w.u8(rec.character ? 1 : 0);
  w.u8(rec.character_interaction.has_value() ? 1 : 0);
  const CharacterInteractionPolicy policy =
      rec.character_interaction.value_or(CharacterInteractionPolicy{});
  w.u32(static_cast<std::uint32_t>(policy.mode));
  w.f32_bits(policy.max_push_impulse_ns);
  w.u8(policy.emit_contact_event ? 1 : 0);
  w.pad(5);
}

Result<PhysicsBodyRecord> read_body_record(Reader& r, std::uint32_t state_version) {
  PhysicsBodyRecord rec;
  auto id = r.body_id();
  if (!id) return id.error();
  rec.id = id.value();
  auto type = r.u32();
  if (!type) return type.error();
  if (type.value() > static_cast<std::uint32_t>(BodyType::Kinematic))
    return parse_error("wfph body record: unknown body type " +
                       std::to_string(type.value()));
  rec.type = static_cast<BodyType>(type.value());
  auto pos = r.world_pos();
  if (!pos) return pos.error();
  rec.position = pos.value();
  auto ori = r.quat();
  if (!ori) return ori.error();
  rec.orientation = ori.value();
  if (r.remaining() < 32) return parse_error("wfph body record: truncated shape hash");
  std::memcpy(rec.shape.content_hash.data(), r.data + r.pos, 32);
  r.pos += 32;
  rec.shape.version = kCollisionCookVersion;
  bool hash_nonzero = false;
  for (std::uint8_t b : rec.shape.content_hash) hash_nonzero = hash_nonzero || b != 0;
  if (!hash_nonzero) rec.shape = kInvalidShapeHandle;
  auto sf = r.f32_bits();
  if (!sf) return sf.error();
  auto df = r.f32_bits();
  if (!df) return df.error();
  auto rest = r.f32_bits();
  if (!rest) return rest.error();
  auto dens = r.f32_bits();
  if (!dens) return dens.error();
  rec.material = PhysicsMaterial{sf.value(), df.value(), rest.value(), dens.value()};
  auto layer = r.u32();
  if (!layer) return layer.error();
  auto mask = r.u32();
  if (!mask) return mask.error();
  rec.filter = CollisionFilter{layer.value(), mask.value()};
  if (state_version < 2) {
    // v1 migration (design s.4.3): velocities zero, awake, no
    // declared bounds, not a character.
    rec.linear_velocity = Vec3{};
    rec.angular_velocity = Vec3{};
    rec.sleeping = false;
    rec.sleep_timer_seconds = 0.0;
    rec.collider_half_extents = Vec3{};
    rec.character = false;
    rec.character_interaction.reset();
    return rec;
  }
  auto lv = r.vec3();
  if (!lv) return lv.error();
  rec.linear_velocity = lv.value();
  auto av = r.vec3();
  if (!av) return av.error();
  rec.angular_velocity = av.value();
  auto sleeping = r.u8();
  if (!sleeping) return sleeping.error();
  if (sleeping.value() > 1) return parse_error("wfph body record: sleeping flag > 1");
  rec.sleeping = sleeping.value() != 0;
  if (Status s = r.zero_pad(7, "body record pad"); !s) return s.error();
  auto timer = r.f64_bits();
  if (!timer) return timer.error();
  rec.sleep_timer_seconds = timer.value();
  auto bounds = r.vec3();
  if (!bounds) return bounds.error();
  rec.collider_half_extents = bounds.value();
  auto character = r.u8();
  if (!character) return character.error();
  if (character.value() > 1) return parse_error("wfph body record: character flag > 1");
  rec.character = character.value() != 0;
  auto policy_present = r.u8();
  if (!policy_present) return policy_present.error();
  if (policy_present.value() > 1)
    return parse_error("wfph body record: policy-present flag > 1");
  auto mode = r.u32();
  if (!mode) return mode.error();
  if (mode.value() > static_cast<std::uint32_t>(CharacterInteractionMode::Ignore))
    return parse_error("wfph body record: unknown interaction mode " +
                       std::to_string(mode.value()));
  auto impulse = r.f32_bits();
  if (!impulse) return impulse.error();
  auto emit = r.u8();
  if (!emit) return emit.error();
  if (emit.value() > 1) return parse_error("wfph body record: emit flag > 1");
  if (Status s = r.zero_pad(5, "body record policy pad"); !s) return s.error();
  if (policy_present.value() != 0) {
    rec.character_interaction = CharacterInteractionPolicy{
        static_cast<CharacterInteractionMode>(mode.value()), impulse.value(),
        emit.value() != 0};
  }
  return rec;
}

void write_character_record(const PhysicsCharacterRecord& rec, Writer& w) {
  w.body_id(rec.body);
  w.f64_bits(rec.max_speed_mps);
  w.f64_bits(rec.max_acceleration_mps2);
  w.f64_bits(rec.air_acceleration_mps2);
  w.f64_bits(rec.jump_speed_mps);
  w.f64_bits(rec.gravity_scale);
  w.f64_bits(rec.max_fall_speed_mps);
  w.f64_bits(rec.max_slope_degrees);
  w.f64_bits(rec.step_height_m);
  w.f64_bits(rec.snap_distance_m);
  w.f64_bits(rec.skin_width_m);
  w.f64_bits(rec.mass_kg);
  w.f64_bits(rec.stick_speed_mps);
  w.u32(rec.max_slide_iterations);
  w.vec3(rec.wish_velocity);
  w.u8(rec.jump_requested ? 1 : 0);
  w.pad(3);
  for (double v : rec.own_velocity) w.f64_bits(v);
  for (double v : rec.actual_velocity) w.f64_bits(v);
  for (double v : rec.carry_velocity) w.f64_bits(v);
  w.u8(rec.grounded ? 1 : 0);
  w.u8(rec.slope_contact ? 1 : 0);
  w.u8(rec.ceiling_contact ? 1 : 0);
  w.u8(rec.stuck ? 1 : 0);
  w.body_id(rec.ground_body);
  w.vec3(rec.ground_normal);
  w.f64_bits(rec.ground_slope_degrees);
  w.i32(rec.ground_surface_type);
  w.u8(rec.edge_support_active ? 1 : 0);
  w.pad(7);
  w.u64(rec.config_applied_step);
  w.u64(rec.steps_moved);
  w.u64(rec.contacts_total);
  w.u64(rec.pushes_total);
  w.f64_bits(rec.last_push_impulse_ns);
  w.u64(rec.depenetration_failures);
  w.u64(rec.query_failures);
  w.u64(rec.jump_requests_ignored);
  w.u64(rec.landings);
  w.f64_bits(rec.last_landing_impact_mps);
  w.u64(rec.teleports_total);
  w.u64(rec.last_teleport_step);
  w.i32(rec.last_teleport_policy);
  w.pad(4);
  for (double v : rec.last_teleport_applied_velocity) w.f64_bits(v);
  w.world_pos(rec.last_teleport_position);
}

Result<PhysicsCharacterRecord> read_character_record(Reader& r) {
  PhysicsCharacterRecord rec;
  auto body = r.body_id();
  if (!body) return body.error();
  rec.body = body.value();
  auto read_d = [&r](double& out) -> Status {
    auto v = r.f64_bits();
    if (!v) return v.error();
    out = v.value();
    return ok_status();
  };
  WF_READ(read_d(rec.max_speed_mps));
  WF_READ(read_d(rec.max_acceleration_mps2));
  WF_READ(read_d(rec.air_acceleration_mps2));
  WF_READ(read_d(rec.jump_speed_mps));
  WF_READ(read_d(rec.gravity_scale));
  WF_READ(read_d(rec.max_fall_speed_mps));
  WF_READ(read_d(rec.max_slope_degrees));
  WF_READ(read_d(rec.step_height_m));
  WF_READ(read_d(rec.snap_distance_m));
  WF_READ(read_d(rec.skin_width_m));
  WF_READ(read_d(rec.mass_kg));
  WF_READ(read_d(rec.stick_speed_mps));
  auto slide = r.u32();
  if (!slide) return slide.error();
  rec.max_slide_iterations = slide.value();
  auto wish = r.vec3();
  if (!wish) return wish.error();
  rec.wish_velocity = wish.value();
  auto jump = r.u8();
  if (!jump) return jump.error();
  if (jump.value() > 1) return parse_error("wfph character record: jump flag > 1");
  rec.jump_requested = jump.value() != 0;
  if (Status s = r.zero_pad(3, "character record pad"); !s) return s.error();
  for (double& v : rec.own_velocity) WF_READ(read_d(v));
  for (double& v : rec.actual_velocity) WF_READ(read_d(v));
  for (double& v : rec.carry_velocity) WF_READ(read_d(v));
  auto read_flag = [&r](bool& out, const char* name) -> Status {
    auto v = r.u8();
    if (!v) return v.error();
    if (v.value() > 1)
      return parse_error(std::string("wfph character record: ") + name + " flag > 1");
    out = v.value() != 0;
    return ok_status();
  };
  WF_READ(read_flag(rec.grounded, "grounded"));
  WF_READ(read_flag(rec.slope_contact, "slope_contact"));
  WF_READ(read_flag(rec.ceiling_contact, "ceiling_contact"));
  WF_READ(read_flag(rec.stuck, "stuck"));
  auto ground_body = r.body_id();
  if (!ground_body) return ground_body.error();
  rec.ground_body = ground_body.value();
  auto normal = r.vec3();
  if (!normal) return normal.error();
  rec.ground_normal = normal.value();
  WF_READ(read_d(rec.ground_slope_degrees));
  auto surface = r.i32();
  if (!surface) return surface.error();
  rec.ground_surface_type = surface.value();
  WF_READ(read_flag(rec.edge_support_active, "edge_support_active"));
  if (Status s = r.zero_pad(7, "character record pad"); !s) return s.error();
  auto read_u = [&r](std::uint64_t& out) -> Status {
    auto v = r.u64();
    if (!v) return v.error();
    out = v.value();
    return ok_status();
  };
  WF_READ(read_u(rec.config_applied_step));
  WF_READ(read_u(rec.steps_moved));
  WF_READ(read_u(rec.contacts_total));
  WF_READ(read_u(rec.pushes_total));
  WF_READ(read_d(rec.last_push_impulse_ns));
  WF_READ(read_u(rec.depenetration_failures));
  WF_READ(read_u(rec.query_failures));
  WF_READ(read_u(rec.jump_requests_ignored));
  WF_READ(read_u(rec.landings));
  WF_READ(read_d(rec.last_landing_impact_mps));
  WF_READ(read_u(rec.teleports_total));
  WF_READ(read_u(rec.last_teleport_step));
  auto policy = r.i32();
  if (!policy) return policy.error();
  rec.last_teleport_policy = policy.value();
  if (Status s = r.zero_pad(4, "character record pad"); !s) return s.error();
  for (double& v : rec.last_teleport_applied_velocity) WF_READ(read_d(v));
  auto tp = r.world_pos();
  if (!tp) return tp.error();
  rec.last_teleport_position = tp.value();
  return rec;
}

std::size_t body_record_bytes(std::uint32_t state_version) {
  return state_version < 2 ? kWfphBodyRecordV1Bytes : kWfphBodyRecordBytes;
}

}  // namespace

const char* to_string(WfphFileKind kind) {
  switch (kind) {
    case WfphFileKind::Chunk: return "chunk";
    case WfphFileKind::Header: return "header";
  }
  return "unknown";
}

const char* to_string(WfphSectionType type) {
  switch (type) {
    case WfphSectionType::Bodies: return "Bodies";
    case WfphSectionType::Characters: return "Characters";
    case WfphSectionType::HeaderInfo: return "HeaderInfo";
    case WfphSectionType::Descriptors: return "Descriptors";
    case WfphSectionType::WarmStart: return "WarmStart";
    case WfphSectionType::PersistentPoints: return "PersistentPoints";
  }
  return "unknown";
}

// --- Chunk files -------------------------------------------------------

Result<std::vector<std::uint8_t>> serialize_chunk_state(
    const PhysicsChunkState& state, std::uint64_t salt_check,
    std::uint64_t step_index) {
  if (state.version < kPhysicsStateMinSupportedVersion ||
      state.version > kPhysicsStateVersion)
    return invalid_arg("serialize_chunk_state: unsupported state_version " +
                       std::to_string(state.version));
  // Sort record indices, never the records themselves: a record
  // copy costs 616 B/body and would break the S21 save peak
  // bound (design s.15.4). The whole file is built in one
  // reserved buffer; section CRCs are patched in after the
  // payloads land.
  const std::vector<PhysicsBodyRecord>& bodies = state.bodies;
  std::vector<std::uint32_t> order(bodies.size());
  for (std::size_t i = 0; i < order.size(); ++i) {
    order[i] = static_cast<std::uint32_t>(i);
  }
  std::sort(order.begin(), order.end(), [&bodies](std::uint32_t a, std::uint32_t b) {
    return bodies[a].id < bodies[b].id;
  });
  for (std::size_t i = 1; i < order.size(); ++i) {
    if (bodies[order[i - 1]].id == bodies[order[i]].id)
      return invalid_arg("serialize_chunk_state: duplicate BodyId " +
                         bodies[order[i]].id.to_string());
  }
  std::vector<const PhysicsCharacterRecord*> chars;
  if (state.version >= 3) {
    // WF-M6-002 P-3: exact reserve (character count is
    // bounded by body count; count first, then fill).
    std::size_t char_count = 0;
    for (const PhysicsBodyRecord& rec : bodies) {
      if (rec.character_state.has_value()) ++char_count;
    }
    chars.reserve(char_count);
    for (std::uint32_t index : order) {
      const PhysicsBodyRecord& rec = bodies[index];
      if (rec.character_state.has_value()) {
        if (rec.character_state->body != rec.id)
          return invalid_arg(
              "serialize_chunk_state: character record body mismatch for " +
              rec.id.to_string());
        chars.push_back(&rec.character_state.value());
      }
    }
  } else {
    for (const PhysicsBodyRecord& rec : bodies) {
      if (rec.character_state.has_value())
        return invalid_arg(
            "serialize_chunk_state: character_state requires state v3");
    }
  }

  const std::size_t bodies_payload =
      4 + bodies.size() * body_record_bytes(state.version);
  const std::size_t chars_payload =
      chars.empty() ? 0 : 4 + chars.size() * kWfphCharacterRecordBytes;
  // Warm-start section (state v3 only; older state versions
  // predate warm persistence and omit it).
  const bool write_warm = state.version >= 3 && !state.warm_entries.empty();
  if (state.version < 3 && !state.warm_entries.empty())
    return invalid_arg("serialize_chunk_state: warm entries require state v3");
  const bool write_points =
      state.version >= 3 && !state.persistent_points.empty();
  if (state.version < 3 && !state.persistent_points.empty())
    return invalid_arg(
        "serialize_chunk_state: persistent points require state v3");
  constexpr std::size_t kWarmEntryBytes = 48;
  constexpr std::size_t kPointEntryBytes = 200;
  const std::size_t warm_payload =
      write_warm ? 4 + state.warm_entries.size() * kWarmEntryBytes : 0;
  const std::size_t points_payload =
      write_points ? 4 + state.persistent_points.size() * kPointEntryBytes : 0;
  const std::size_t section_count =
      1 + (chars.empty() ? 0 : 1) + (write_warm ? 1 : 0) +
      (write_points ? 1 : 0);
  const std::size_t total = kWfphHeaderBytes +
                            section_count * kWfphSectionEntryBytes + bodies_payload +
                            chars_payload + warm_payload + points_payload + 32;

  Writer w;
  w.out.reserve(total);
  w.bytes("WFPH", 4);
  w.u32(kWfphFormatVersion);
  w.u32(static_cast<std::uint32_t>(kWfphHeaderBytes));
  w.u32(state.version);
  w.u32(static_cast<std::uint32_t>(WfphFileKind::Chunk));
  w.i32(state.coord.cx);
  w.i32(state.coord.cz);
  w.u32(static_cast<std::uint32_t>(bodies.size()));
  w.u64(salt_check);
  w.u64(step_index);
  w.u32(static_cast<std::uint32_t>(section_count));
  w.u32(0);  // reserved
  w.u64(0);  // reserved

  struct TableSlot {
    std::size_t crc_offset;
    std::size_t payload_offset;
    std::size_t payload_size;
  };
  std::vector<TableSlot> slots;
  std::uint64_t offset =
      kWfphHeaderBytes + section_count * kWfphSectionEntryBytes;
  auto write_table_entry = [&w, &slots, &offset](WfphSectionType type, bool required,
                                                 std::size_t payload_size) {
    w.u32(static_cast<std::uint32_t>(type));
    w.u32(required ? 1u : 0u);
    w.u64(offset);
    w.u64(payload_size);
    slots.push_back(TableSlot{w.out.size(), static_cast<std::size_t>(offset),
                              payload_size});
    w.u32(0);  // CRC placeholder, patched below
    w.u32(0);  // reserved
    offset += payload_size;
  };
  write_table_entry(WfphSectionType::Bodies, true, bodies_payload);
  if (!chars.empty()) {
    write_table_entry(WfphSectionType::Characters, false, chars_payload);
  }
  if (write_warm) {
    write_table_entry(WfphSectionType::WarmStart, false, warm_payload);
  }
  if (write_points) {
    write_table_entry(WfphSectionType::PersistentPoints, false, points_payload);
  }

  w.u32(static_cast<std::uint32_t>(bodies.size()));
  for (std::uint32_t index : order) {
    write_body_record(bodies[index], state.version, w);
  }
  if (!chars.empty()) {
    w.u32(static_cast<std::uint32_t>(chars.size()));
    for (const PhysicsCharacterRecord* c : chars) write_character_record(*c, w);
  }
  if (write_warm) {
    w.u32(static_cast<std::uint32_t>(state.warm_entries.size()));
    for (const WarmStartEntry& entry : state.warm_entries) {
      w.u64(entry.key);
      w.f64_bits(entry.normal_impulse);
      w.f64_bits(entry.tangent1_impulse);
      w.f64_bits(entry.tangent2_impulse);
      w.u64(entry.surface_revision_a);
      w.u64(entry.surface_revision_b);
    }
  }
  if (write_points) {
    w.u32(static_cast<std::uint32_t>(state.persistent_points.size()));
    for (const PersistentPointRecord& rec : state.persistent_points) {
      w.u64(rec.key);
      // Format stores BodyId.high as u32 + u32 pad (reader-symmetric);
      // the cast makes the existing truncation explicit, bytes unchanged.
      w.u32(static_cast<std::uint32_t>(rec.pair_a.high));
      w.u32(0);
      w.u64(rec.pair_a.low);
      w.u32(static_cast<std::uint32_t>(rec.pair_b.high));
      w.u32(0);
      w.u64(rec.pair_b.low);
      w.u32(rec.sub_a);
      w.u32(rec.sub_b);
      w.u64(rec.feature_id);
      for (double v : rec.normal) w.f64_bits(v);
      for (double v : rec.anchor_a) w.f64_bits(v);
      for (double v : rec.anchor_b) w.f64_bits(v);
      w.f64_bits(rec.separation);
      for (double v : rec.world_anchor_a) w.f64_bits(v);
      for (double v : rec.world_anchor_b) w.f64_bits(v);
      w.u64(rec.surface_revision_a);
      w.u64(rec.surface_revision_b);
    }
  }
  for (const TableSlot& slot : slots) {
    const std::uint32_t crc =
        crc32(w.out.data() + slot.payload_offset, slot.payload_size);
    for (int i = 0; i < 4; ++i) {
      w.out[slot.crc_offset + static_cast<std::size_t>(i)] =
          static_cast<std::uint8_t>(crc >> (8 * i));
    }
  }
  const Sha256Digest digest = sha256(w.out.data(), w.out.size());
  w.bytes(digest.bytes, sizeof(digest.bytes));
  return std::move(w.out);
}

Result<ParsedChunkFile> parse_chunk_state(const std::uint8_t* data,
                                          std::size_t size) {
  auto parsed = parse_file_structure(data, size, WfphFileKind::Chunk);
  if (!parsed) return parsed.error();
  const auto* bodies_payload = find_section(parsed.value(), WfphSectionType::Bodies);
  if (bodies_payload == nullptr)
    return parse_error("wfph chunk file: missing required Bodies section");
  Reader r{bodies_payload->first, bodies_payload->second, 0, "wfph Bodies section"};
  auto count = r.u32();
  if (!count) return count.error();
  const std::size_t rec_bytes = body_record_bytes(parsed.value().header.state_version);
  std::uint64_t expected = 0;
  if (!checked_mul(count.value(), rec_bytes, expected) ||
      !checked_add(expected, 4, expected))
    return parse_error("wfph Bodies section: count overflow");
  if (expected != bodies_payload->second)
    return parse_error("wfph Bodies section: length does not match body count");
  if (count.value() != parsed.value().header.body_count)
    return parse_error("wfph chunk file: header body_count disagrees with Bodies section");

  ParsedChunkFile out;
  out.header = parsed.value().header;
  out.sections = parsed.value().sections;
  out.state.version = parsed.value().header.state_version;
  out.state.coord = parsed.value().header.coord;
  out.state.bodies.reserve(count.value());
  for (std::uint32_t i = 0; i < count.value(); ++i) {
    auto rec = read_body_record(r, out.state.version);
    if (!rec) return rec.error();
    out.state.bodies.push_back(std::move(rec.value()));
  }
  for (std::size_t i = 1; i < out.state.bodies.size(); ++i) {
    if (!(out.state.bodies[i - 1].id < out.state.bodies[i].id))
      return parse_error(
          "wfph Bodies section: records not strictly sorted by BodyId (duplicate or "
          "out of order)");
  }

  const auto* chars_payload =
      find_section(parsed.value(), WfphSectionType::Characters);
  if (chars_payload != nullptr) {
    if (out.state.version < 3)
      return parse_error("wfph chunk file: Characters section in state v" +
                         std::to_string(out.state.version) + " file");
    Reader cr{chars_payload->first, chars_payload->second, 0,
              "wfph Characters section"};
    auto ccount = cr.u32();
    if (!ccount) return ccount.error();
    std::uint64_t cexpected = 0;
    if (!checked_mul(ccount.value(), kWfphCharacterRecordBytes, cexpected) ||
        !checked_add(cexpected, 4, cexpected))
      return parse_error("wfph Characters section: count overflow");
    if (cexpected != chars_payload->second)
      return parse_error(
          "wfph Characters section: length does not match character count");
    std::map<BodyId, PhysicsCharacterRecord> by_body;
    for (std::uint32_t i = 0; i < ccount.value(); ++i) {
      auto rec = read_character_record(cr);
      if (!rec) return rec.error();
      if (!by_body.emplace(rec.value().body, rec.value()).second)
        return parse_error("wfph Characters section: duplicate character record for " +
                           rec.value().body.to_string());
    }
    for (PhysicsBodyRecord& body : out.state.bodies) {
      auto it = by_body.find(body.id);
      if (it != by_body.end()) {
        body.character_state = it->second;
        by_body.erase(it);
      }
    }
    if (!by_body.empty())
      return parse_error("wfph Characters section: record for unknown body " +
                         by_body.begin()->first.to_string());
  }

  const auto* warm_payload =
      find_section(parsed.value(), WfphSectionType::WarmStart);
  if (warm_payload != nullptr) {
    if (out.state.version < 3)
      return parse_error("wfph chunk file: WarmStart section in state v" +
                         std::to_string(out.state.version) + " file");
    Reader wr{warm_payload->first, warm_payload->second, 0,
              "wfph WarmStart section"};
    auto wcount = wr.u32();
    if (!wcount) return wcount.error();
    constexpr std::size_t kWarmEntryBytes = 48;
    std::uint64_t wexpected = 0;
    if (!checked_mul(wcount.value(), kWarmEntryBytes, wexpected) ||
        !checked_add(wexpected, 4, wexpected))
      return parse_error("wfph WarmStart section: count overflow");
    if (wexpected != warm_payload->second)
      return parse_error("wfph WarmStart section: length does not match entry count");
    // Bound before allocation: entries derive from contact
    // constraints; dense piles reach tens of points per body,
    // so the bound is generous but finite (the checked section
    // length also caps allocation).
    const std::uint64_t warm_bound =
        64ull * std::max<std::uint64_t>(1, count.value()) + 4096ull;
    if (wcount.value() > warm_bound)
      return parse_error("wfph WarmStart section: entry count " +
                         std::to_string(wcount.value()) + " exceeds bound " +
                         std::to_string(warm_bound));
    out.state.warm_entries.reserve(wcount.value());
    for (std::uint32_t i = 0; i < wcount.value(); ++i) {
      WarmStartEntry entry;
      auto key = wr.u64();
      auto n = wr.f64_bits();
      auto t1 = wr.f64_bits();
      auto t2 = wr.f64_bits();
      auto ra = wr.u64();
      auto rb = wr.u64();
      if (!key || !n || !t1 || !t2 || !ra || !rb)
        return parse_error("wfph WarmStart section: truncated entry");
      entry.key = key.value();
      entry.normal_impulse = n.value();
      entry.tangent1_impulse = t1.value();
      entry.tangent2_impulse = t2.value();
      entry.surface_revision_a = ra.value();
      entry.surface_revision_b = rb.value();
      if (!std::isfinite(entry.normal_impulse) ||
          !std::isfinite(entry.tangent1_impulse) ||
          !std::isfinite(entry.tangent2_impulse))
        return parse_error("wfph WarmStart section: non-finite impulse");
      out.state.warm_entries.push_back(entry);
    }
  }

  const auto* points_payload =
      find_section(parsed.value(), WfphSectionType::PersistentPoints);
  if (points_payload != nullptr) {
    if (out.state.version < 3)
      return parse_error("wfph chunk file: PersistentPoints section in state v" +
                         std::to_string(out.state.version) + " file");
    Reader pr{points_payload->first, points_payload->second, 0,
              "wfph PersistentPoints section"};
    auto pcount = pr.u32();
    if (!pcount) return pcount.error();
    constexpr std::size_t kPointEntryBytes = 200;
    std::uint64_t pexpected = 0;
    if (!checked_mul(pcount.value(), kPointEntryBytes, pexpected) ||
        !checked_add(pexpected, 4, pexpected))
      return parse_error("wfph PersistentPoints section: count overflow");
    if (pexpected != points_payload->second)
      return parse_error(
          "wfph PersistentPoints section: length does not match entry count");
    const std::uint64_t points_bound =
        64ull * std::max<std::uint64_t>(1, count.value()) + 4096ull;
    if (pcount.value() > points_bound)
      return parse_error("wfph PersistentPoints section: entry count " +
                         std::to_string(pcount.value()) + " exceeds bound " +
                         std::to_string(points_bound));
    out.state.persistent_points.reserve(pcount.value());
    for (std::uint32_t i = 0; i < pcount.value(); ++i) {
      PersistentPointRecord rec;
      auto key = pr.u64();
      auto ah = pr.u32();
      auto pad1 = pr.u32();
      auto al = pr.u64();
      auto bh = pr.u32();
      auto pad2 = pr.u32();
      auto bl = pr.u64();
      auto sa = pr.u32();
      auto sb = pr.u32();
      auto fid = pr.u64();
      if (!key || !ah || !pad1 || !al || !bh || !pad2 || !bl || !sa || !sb ||
          !fid)
        return parse_error("wfph PersistentPoints section: truncated entry");
      rec.key = key.value();
      rec.pair_a = BodyId{ah.value(), al.value()};
      rec.pair_b = BodyId{bh.value(), bl.value()};
      rec.sub_a = sa.value();
      rec.sub_b = sb.value();
      rec.feature_id = fid.value();
      auto read_vec = [&pr](std::array<double, 3>& v) {
        for (double& c : v) {
          auto x = pr.f64_bits();
          if (!x) return false;
          c = x.value();
        }
        return true;
      };
      if (!read_vec(rec.normal) || !read_vec(rec.anchor_a) ||
          !read_vec(rec.anchor_b))
        return parse_error("wfph PersistentPoints section: truncated entry");
      auto sep = pr.f64_bits();
      if (!sep) return parse_error("wfph PersistentPoints section: truncated entry");
      rec.separation = sep.value();
      if (!read_vec(rec.world_anchor_a) || !read_vec(rec.world_anchor_b))
        return parse_error("wfph PersistentPoints section: truncated entry");
      auto ra = pr.u64();
      auto rb = pr.u64();
      if (!ra || !rb)
        return parse_error("wfph PersistentPoints section: truncated entry");
      rec.surface_revision_a = ra.value();
      rec.surface_revision_b = rb.value();
      auto finite3 = [](const std::array<double, 3>& v) {
        return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
      };
      if (!finite3(rec.normal) || !finite3(rec.anchor_a) ||
          !finite3(rec.anchor_b) || !finite3(rec.world_anchor_a) ||
          !finite3(rec.world_anchor_b) || !std::isfinite(rec.separation))
        return parse_error("wfph PersistentPoints section: non-finite value");
      if (!rec.pair_a.valid() || !rec.pair_b.valid() ||
          !(rec.pair_a < rec.pair_b))
        return parse_error(
            "wfph PersistentPoints section: pair ids not canonical");
      out.state.persistent_points.push_back(rec);
    }
  }
  return out;
}

namespace {

bool finite_vec3(const Vec3& v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
bool finite_quat(const Quat& q) {
  return std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z) &&
         std::isfinite(q.w);
}

}  // namespace

Status validate_physics_chunk_state(const PhysicsChunkState& state) {
  if (state.version < kPhysicsStateMinSupportedVersion ||
      state.version > kPhysicsStateVersion)
    return parse_error("validate_physics_chunk_state: unsupported state_version " +
                       std::to_string(state.version));
  std::set<BodyId> seen;
  for (const PhysicsBodyRecord& rec : state.bodies) {
    const std::string who = "body " + rec.id.to_string() + ": ";
    if (!rec.id.valid()) return parse_error(who + "invalid BodyId");
    if (!seen.insert(rec.id).second)
      return parse_error(who + "duplicate BodyId in chunk state");
    if (!std::isfinite(rec.position.x) || !std::isfinite(rec.position.y) ||
        !std::isfinite(rec.position.z))
      return parse_error(who + "non-finite position");
    if (!finite_quat(rec.orientation))
      return parse_error(who + "non-finite orientation");
    if (!finite_vec3(rec.linear_velocity) || !finite_vec3(rec.angular_velocity))
      return parse_error(who + "non-finite velocity");
    if (!std::isfinite(rec.sleep_timer_seconds) || rec.sleep_timer_seconds < 0.0)
      return parse_error(who + "invalid sleep timer");
    if (!finite_vec3(rec.collider_half_extents) || rec.collider_half_extents.x < 0.0f ||
        rec.collider_half_extents.y < 0.0f || rec.collider_half_extents.z < 0.0f)
      return parse_error(who + "invalid collider bounds");
    const PhysicsMaterial& m = rec.material;
    if (!std::isfinite(m.static_friction) || !std::isfinite(m.dynamic_friction) ||
        !std::isfinite(m.restitution) || !std::isfinite(m.density))
      return parse_error(who + "non-finite material");
    if (rec.character_interaction.has_value() &&
        !std::isfinite(rec.character_interaction->max_push_impulse_ns))
      return parse_error(who + "non-finite character interaction policy");
    if (world::chunk_of(rec.position) != state.coord)
      return parse_error(who + "body homed outside chunk " +
                         std::to_string(state.coord.cx) + "," +
                         std::to_string(state.coord.cz));
    if (rec.character_state.has_value()) {
      if (!rec.character)
        return parse_error(who + "character record on non-character body");
      const PhysicsCharacterRecord& c = rec.character_state.value();
      if (c.body != rec.id)
        return parse_error(who + "character record body mismatch");
      const double config_values[] = {c.max_speed_mps, c.max_acceleration_mps2,
                                      c.air_acceleration_mps2, c.jump_speed_mps,
                                      c.gravity_scale, c.max_fall_speed_mps,
                                      c.max_slope_degrees, c.step_height_m,
                                      c.snap_distance_m, c.skin_width_m, c.mass_kg,
                                      c.stick_speed_mps, c.ground_slope_degrees,
                                      c.last_push_impulse_ns,
                                      c.last_landing_impact_mps};
      for (double v : config_values) {
        if (!std::isfinite(v)) return parse_error(who + "non-finite character state");
      }
      for (double v : c.own_velocity)
        if (!std::isfinite(v)) return parse_error(who + "non-finite own velocity");
      for (double v : c.actual_velocity)
        if (!std::isfinite(v)) return parse_error(who + "non-finite actual velocity");
      for (double v : c.carry_velocity)
        if (!std::isfinite(v)) return parse_error(who + "non-finite carry velocity");
      for (double v : c.last_teleport_applied_velocity)
        if (!std::isfinite(v))
          return parse_error(who + "non-finite teleport applied velocity");
      if (!finite_vec3(c.wish_velocity) || !finite_vec3(c.ground_normal))
        return parse_error(who + "non-finite character vector");
      if (!std::isfinite(c.last_teleport_position.x) ||
          !std::isfinite(c.last_teleport_position.y) ||
          !std::isfinite(c.last_teleport_position.z))
        return parse_error(who + "non-finite teleport position");
    }
  }
  // Warm-start / persistent-point validation (same bounds as
  // the file parser, so in-memory states are held to the same
  // standard before restore installs them into the solver).
  const std::uint64_t warm_bound =
      64ull * std::max<std::uint64_t>(1, state.bodies.size()) + 4096ull;
  if (state.warm_entries.size() > warm_bound)
    return parse_error("validate_physics_chunk_state: warm entry count exceeds bound");
  if (state.persistent_points.size() > warm_bound)
    return parse_error(
        "validate_physics_chunk_state: persistent point count exceeds bound");
  for (const WarmStartEntry& entry : state.warm_entries) {
    if (!std::isfinite(entry.normal_impulse) ||
        !std::isfinite(entry.tangent1_impulse) ||
        !std::isfinite(entry.tangent2_impulse))
      return parse_error("validate_physics_chunk_state: non-finite warm impulse");
  }
  for (const PersistentPointRecord& rec : state.persistent_points) {
    auto finite3 = [](const std::array<double, 3>& v) {
      return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
    };
    if (!finite3(rec.normal) || !finite3(rec.anchor_a) || !finite3(rec.anchor_b) ||
        !finite3(rec.world_anchor_a) || !finite3(rec.world_anchor_b) ||
        !std::isfinite(rec.separation))
      return parse_error("validate_physics_chunk_state: non-finite persistent point");
    if (!rec.pair_a.valid() || !rec.pair_b.valid() || !(rec.pair_a < rec.pair_b))
      return parse_error(
          "validate_physics_chunk_state: persistent point pair not canonical");
  }
  return ok_status();
}

// --- Canonical shape bytes parser ---------------------------------------

namespace {

Result<ShapeDesc> parse_canonical_inner(Reader& r, bool top_level);

Result<std::vector<Vec3>> read_points(Reader& r, std::uint32_t count,
                                      std::size_t cap, const char* what) {
  if (count > cap)
    return parse_error(std::string("wfsh: ") + what + " count " +
                       std::to_string(count) + " exceeds cap " + std::to_string(cap));
  std::uint64_t need = 0;
  if (!checked_mul(count, 12, need) || need > r.remaining())
    return parse_error(std::string("wfsh: ") + what + " data truncated");
  std::vector<Vec3> points;
  points.reserve(count);
  for (std::uint32_t i = 0; i < count; ++i) {
    auto p = r.vec3();
    if (!p) return p.error();
    points.push_back(p.value());
  }
  return points;
}

Result<ShapeDesc> parse_canonical_inner(Reader& r, bool top_level) {
  ShapeDesc desc;
  auto kind = r.u32();
  if (!kind) return kind.error();
  if (kind.value() > static_cast<std::uint32_t>(ShapeKind::Compound))
    return parse_error("wfsh: unknown shape kind " + std::to_string(kind.value()));
  desc.kind = static_cast<ShapeKind>(kind.value());
  if (!top_level && desc.kind == ShapeKind::Compound)
    return parse_error("wfsh: compound child is itself a compound");
  auto scale = r.vec3();
  if (!scale) return scale.error();
  desc.scale = scale.value();
  switch (desc.kind) {
    case ShapeKind::Sphere: {
      auto radius = r.f32_bits();
      if (!radius) return radius.error();
      desc.radius = radius.value();
      break;
    }
    case ShapeKind::Box: {
      auto extents = r.vec3();
      if (!extents) return extents.error();
      desc.half_extents = extents.value();
      break;
    }
    case ShapeKind::Capsule: {
      auto radius = r.f32_bits();
      if (!radius) return radius.error();
      auto half_height = r.f32_bits();
      if (!half_height) return half_height.error();
      desc.radius = radius.value();
      desc.half_height = half_height.value();
      break;
    }
    case ShapeKind::Plane: {
      auto normal = r.vec3();
      if (!normal) return normal.error();
      auto offset = r.f32_bits();
      if (!offset) return offset.error();
      desc.plane_normal = normal.value();
      desc.plane_offset = offset.value();
      break;
    }
    case ShapeKind::ConvexHull: {
      auto count = r.u32();
      if (!count) return count.error();
      auto points = read_points(r, count.value(), kMaxHullInputPoints, "hull points");
      if (!points) return points.error();
      desc.points = std::move(points.value());
      break;
    }
    case ShapeKind::TriangleMesh: {
      auto vcount = r.u32();
      if (!vcount) return vcount.error();
      auto vertices = read_points(r, vcount.value(), kMaxMeshVertices, "mesh vertices");
      if (!vertices) return vertices.error();
      desc.vertices = std::move(vertices.value());
      auto tcount = r.u32();
      if (!tcount) return tcount.error();
      if (tcount.value() > kMaxMeshTriangles)
        return parse_error("wfsh: triangle count exceeds cap");
      std::uint64_t need = 0;
      if (!checked_mul(tcount.value(), 12, need) || need > r.remaining())
        return parse_error("wfsh: triangle data truncated");
      desc.triangles.reserve(tcount.value());
      for (std::uint32_t i = 0; i < tcount.value(); ++i) {
        auto a = r.u32();
        if (!a) return a.error();
        auto b = r.u32();
        if (!b) return b.error();
        auto c = r.u32();
        if (!c) return c.error();
        desc.triangles.push_back({a.value(), b.value(), c.value()});
      }
      auto dynamic = r.u8();
      if (!dynamic) return dynamic.error();
      if (dynamic.value() > 1) return parse_error("wfsh: dynamic_mesh flag > 1");
      if (dynamic.value() != 0)
        return parse_error(
            "wfsh: dynamic_mesh=1 descriptor is never registrable (ParseError)");
      desc.dynamic_mesh = false;
      break;
    }
    case ShapeKind::HeightField: {
      auto nx = r.u32();
      if (!nx) return nx.error();
      auto nz = r.u32();
      if (!nz) return nz.error();
      auto cell = r.f32_bits();
      if (!cell) return cell.error();
      std::uint64_t cells = 0;
      if (!checked_mul(nx.value(), nz.value(), cells) || cells > kMaxHeightFieldCells)
        return parse_error("wfsh: heightfield cell count exceeds cap");
      std::uint64_t need = 0;
      if (!checked_mul(cells, 4, need) || need > r.remaining())
        return parse_error("wfsh: heightfield heights truncated");
      desc.grid_nx = nx.value();
      desc.grid_nz = nz.value();
      desc.cell_size = cell.value();
      desc.heights.reserve(static_cast<std::size_t>(cells));
      for (std::uint64_t i = 0; i < cells; ++i) {
        auto h = r.f32_bits();
        if (!h) return h.error();
        desc.heights.push_back(h.value());
      }
      break;
    }
    case ShapeKind::Compound: {
      auto count = r.u32();
      if (!count) return count.error();
      if (count.value() > kMaxCompoundChildren)
        return parse_error("wfsh: compound child count exceeds cap");
      desc.children.reserve(count.value());
      for (std::uint32_t i = 0; i < count.value(); ++i) {
        auto child_len = r.u32();
        if (!child_len) return child_len.error();
        if (child_len.value() > r.remaining())
          return parse_error("wfsh: compound child length out of bounds");
        Reader child_reader{r.data + r.pos, child_len.value(), 0,
                            "wfsh compound child"};
        auto child = parse_canonical_inner(child_reader, false);
        if (!child) return child.error();
        if (child_reader.remaining() != 0)
          return parse_error("wfsh: compound child has trailing bytes");
        r.pos += child_len.value();
        auto position = r.vec3();
        if (!position) return position.error();
        auto orientation = r.quat();
        if (!orientation) return orientation.error();
        CompoundChildDesc child_desc;
        child_desc.shape = std::make_shared<ShapeDesc>(std::move(child.value()));
        child_desc.position = position.value();
        child_desc.orientation = orientation.value();
        desc.children.push_back(std::move(child_desc));
      }
      break;
    }
  }
  return desc;
}

}  // namespace

Result<ShapeDesc> parse_canonical_shape_bytes(const std::uint8_t* data,
                                              std::size_t size) {
  if (data == nullptr || size < 4) return parse_error("wfsh: truncated magic");
  if (std::memcmp(data, "WFSH", 4) != 0) return parse_error("wfsh: bad magic");
  Reader r{data + 4, size - 4, 0, "wfsh"};
  auto desc = parse_canonical_inner(r, true);
  if (!desc) return desc.error();
  if (r.remaining() != 0) return parse_error("wfsh: trailing bytes after shape");
  if (Status s = validate_shape_desc(desc.value()); !s)
    return parse_error("wfsh: descriptor validation failed: " + s.error().message);
  // Canonical-form check: re-encoding must reproduce the input
  // byte-for-byte (sorted/deduped hull points, -0.0 normalized).
  const std::vector<std::uint8_t> reencoded = canonical_shape_bytes(desc.value());
  if (reencoded.size() != size || std::memcmp(reencoded.data(), data, size) != 0)
    return parse_error("wfsh: bytes are not in canonical form");
  return desc;
}

// --- Descriptor table -----------------------------------------------------

Result<std::vector<ShapeDescriptorEntry>> build_descriptor_table(
    const std::vector<ShapeDesc>& descs, const DescriptorBudgets& budgets) {
  std::map<std::array<std::uint8_t, 32>, ShapeDescriptorEntry> by_hash;
  for (const ShapeDesc& desc : descs) {
    if (Status s = validate_shape_desc(desc); !s) return s.error();
    std::vector<std::uint8_t> bytes = canonical_shape_bytes(desc);
    if (bytes.size() > budgets.max_descriptor_bytes)
      return make_error(ErrorCode::CapacityExceeded,
                        "descriptor budget exceeded: single descriptor " +
                            std::to_string(bytes.size()) + " bytes > limit " +
                            std::to_string(budgets.max_descriptor_bytes));
    const auto hash = shape_content_hash(desc);
    auto it = by_hash.find(hash);
    if (it != by_hash.end()) {
      if (it->second.canonical_bytes != bytes)
        return parse_error(
            "descriptor hash collision: distinct canonical bytes under one hash");
      continue;  // dedup
    }
    ShapeDescriptorEntry entry;
    entry.content_hash = hash;
    entry.cook_version = kCollisionCookVersion;
    entry.canonical_bytes = std::move(bytes);
    by_hash.emplace(hash, std::move(entry));
  }
  std::uint64_t total = 0;
  std::vector<ShapeDescriptorEntry> table;
  table.reserve(by_hash.size());
  for (auto& [hash, entry] : by_hash) {
    std::uint64_t entry_bytes = 0;
    if (!checked_add(entry.canonical_bytes.size(),
                     kWfphDescriptorEntryOverheadBytes, entry_bytes) ||
        !checked_add(total, entry_bytes, total))
      return make_error(ErrorCode::CapacityExceeded,
                        "descriptor budget overflow in table accounting");
    if (total > budgets.max_table_bytes)
      return make_error(ErrorCode::CapacityExceeded,
                        "descriptor budget exceeded: whole-save table > limit " +
                            std::to_string(budgets.max_table_bytes));
    table.push_back(std::move(entry));
  }
  return table;
}

Result<std::uint64_t> chunk_descriptor_bytes(
    const std::vector<ShapeDescriptorEntry>& table,
    const PhysicsChunkState& state, const DescriptorBudgets& budgets,
    bool load_side) {
  std::map<std::array<std::uint8_t, 32>, std::size_t> sizes;
  for (const ShapeDescriptorEntry& entry : table)
    sizes[entry.content_hash] = entry.canonical_bytes.size();
  std::set<std::array<std::uint8_t, 32>> referenced;
  for (const PhysicsBodyRecord& rec : state.bodies) {
    if (rec.shape.valid()) referenced.insert(rec.shape.content_hash);
  }
  std::uint64_t total = 0;
  for (const auto& hash : referenced) {
    auto it = sizes.find(hash);
    if (it == sizes.end())
      return make_error(ErrorCode::NotFound,
                        "chunk references shape hash absent from descriptor table");
    if (!checked_add(total, it->second, total))
      return parse_error("chunk descriptor byte accounting overflow");
  }
  if (total > budgets.max_chunk_bytes) {
    const std::string msg = "descriptor budget exceeded: per-chunk referenced " +
                            std::to_string(total) + " bytes > limit " +
                            std::to_string(budgets.max_chunk_bytes);
    return load_side ? parse_error(msg)
                     : make_error(ErrorCode::CapacityExceeded, msg);
  }
  return total;
}

Result<std::vector<ShapeHandle>> register_shape_descriptors(
    ShapeRegistry& registry,
    const std::vector<ShapeDescriptorEntry>& table,
    double timeout_seconds) {
  std::vector<ShapeHandle> handles;
  handles.reserve(table.size());
  for (const ShapeDescriptorEntry& entry : table) {
    if (entry.cook_version > registry.cook_version())
      return parse_error("descriptor cook_version " +
                         std::to_string(entry.cook_version) +
                         " newer than supported " +
                         std::to_string(registry.cook_version()));
    const Sha256Digest digest =
        sha256(entry.canonical_bytes.data(), entry.canonical_bytes.size());
    if (std::memcmp(digest.bytes, entry.content_hash.data(), 32) != 0)
      return parse_error("descriptor hash mismatch: canonical bytes do not "
                         "recompute to the table key");
    auto desc = parse_canonical_shape_bytes(entry.canonical_bytes);
    if (!desc) return desc.error();
    // Full-byte collision defense against resident geometry.
    const ShapeHandle resident{entry.content_hash, registry.cook_version()};
    if (registry.shape_registered(resident)) {
      auto resident_bytes = registry.canonical_bytes(resident);
      if (!resident_bytes) return resident_bytes.error();
      if (resident_bytes.value() != entry.canonical_bytes)
        return parse_error(
            "descriptor hash collision: resident geometry differs from table bytes");
    }
    auto handle = registry.request_shape(desc.value());
    if (!handle) return handle.error();
    auto state = registry.wait_ready(handle.value(), timeout_seconds);
    if (!state) return state.error();
    if (state.value() == ShapeState::Failed) {
      auto error = registry.shape_error(handle.value());
      const std::string detail =
          error && error.value().has_value() ? error.value()->message : "cook failed";
      return make_error(ErrorCode::Unavailable,
                        "shape cook failed on descriptor registration: " + detail);
    }
    if (state.value() != ShapeState::Ready)
      return make_error(ErrorCode::Unavailable,
                        "shape cook did not reach Ready (state " +
                            std::string(to_string(state.value())) + ")");
    handles.push_back(handle.value());
  }
  return handles;
}

// --- Physics header files --------------------------------------------------

namespace {

void write_solver_settings(const SolverSettings& s, Writer& w) {
  w.f32_bits(s.contact_slop_m);
  w.f32_bits(s.position_correction_beta);
  w.u32(s.velocity_iterations);
  w.u32(s.position_iterations);
  w.f32_bits(s.sleep_linear_speed_mps);
  w.f32_bits(s.sleep_angular_speed_radps);
  w.f64_bits(s.sleep_delay_seconds);
  w.f32_bits(s.restitution_threshold_mps);
  w.f32_bits(s.max_linear_speed_mps);
  w.f32_bits(s.max_angular_speed_radps);
  w.u32(s.max_ccd_substeps);
  w.f32_bits(s.linear_damping);
  w.f32_bits(s.angular_damping);
  w.f32_bits(s.max_position_correction_m);
  w.f32_bits(s.wake_impulse_threshold_ns);
  w.u32((s.enable_warm_starting ? 1u : 0u) | (s.enable_sleeping ? 2u : 0u));
}

Result<SolverSettings> read_solver_settings(Reader& r) {
  SolverSettings s;
  auto f = [&r](float& out) -> Status {
    auto v = r.f32_bits();
    if (!v) return v.error();
    out = v.value();
    return ok_status();
  };
  auto u = [&r](std::uint32_t& out) -> Status {
    auto v = r.u32();
    if (!v) return v.error();
    out = v.value();
    return ok_status();
  };
  WF_READ(f(s.contact_slop_m));
  WF_READ(f(s.position_correction_beta));
  WF_READ(u(s.velocity_iterations));
  WF_READ(u(s.position_iterations));
  WF_READ(f(s.sleep_linear_speed_mps));
  WF_READ(f(s.sleep_angular_speed_radps));
  auto delay = r.f64_bits();
  if (!delay) return delay.error();
  s.sleep_delay_seconds = delay.value();
  WF_READ(f(s.restitution_threshold_mps));
  WF_READ(f(s.max_linear_speed_mps));
  WF_READ(f(s.max_angular_speed_radps));
  WF_READ(u(s.max_ccd_substeps));
  WF_READ(f(s.linear_damping));
  WF_READ(f(s.angular_damping));
  WF_READ(f(s.max_position_correction_m));
  WF_READ(f(s.wake_impulse_threshold_ns));
  auto flags = r.u32();
  if (!flags) return flags.error();
  if ((flags.value() & ~3u) != 0)
    return parse_error("wfph HeaderInfo: unknown solver flags");
  s.enable_warm_starting = (flags.value() & 1u) != 0;
  s.enable_sleeping = (flags.value() & 2u) != 0;
  return s;
}

}  // namespace

Result<std::vector<std::uint8_t>> serialize_physics_header(
    const PhysicsHeaderInfo& info,
    const std::vector<ShapeDescriptorEntry>& descriptors,
    const DescriptorBudgets& budgets) {
  // Writer-side table discipline: sorted unique keys, budgets,
  // hash recomputation. A conforming writer never emits a table
  // the parser would reject.
  std::uint64_t total = 0;
  for (std::size_t i = 0; i < descriptors.size(); ++i) {
    const ShapeDescriptorEntry& entry = descriptors[i];
    if (entry.canonical_bytes.size() > budgets.max_descriptor_bytes)
      return make_error(ErrorCode::CapacityExceeded,
                        "descriptor budget exceeded: single descriptor > limit " +
                            std::to_string(budgets.max_descriptor_bytes));
    std::uint64_t entry_bytes = 0;
    if (!checked_add(entry.canonical_bytes.size(),
                     kWfphDescriptorEntryOverheadBytes, entry_bytes) ||
        !checked_add(total, entry_bytes, total) || total > budgets.max_table_bytes)
      return make_error(ErrorCode::CapacityExceeded,
                        "descriptor budget exceeded: whole-save table > limit " +
                            std::to_string(budgets.max_table_bytes));
    const Sha256Digest digest =
        sha256(entry.canonical_bytes.data(), entry.canonical_bytes.size());
    if (std::memcmp(digest.bytes, entry.content_hash.data(), 32) != 0)
      return invalid_arg("serialize_physics_header: descriptor hash mismatch");
    if (i > 0 && !(descriptors[i - 1].content_hash < entry.content_hash))
      return invalid_arg(
          "serialize_physics_header: descriptor table not sorted/unique by hash");
  }

  Writer info_writer;
  info_writer.u64(info.salt_check);
  info_writer.u64(info.step_index);
  info_writer.f64_bits(info.dt_seconds);
  info_writer.f64_bits(info.gravity_y);
  info_writer.body_id(info.body_id_high_water);
  write_solver_settings(info.solver, info_writer);

  Writer desc_writer;
  desc_writer.out.reserve(static_cast<std::size_t>(total) + 4);
  desc_writer.u32(static_cast<std::uint32_t>(descriptors.size()));
  for (const ShapeDescriptorEntry& entry : descriptors) {
    desc_writer.bytes(entry.content_hash.data(), entry.content_hash.size());
    desc_writer.u32(entry.cook_version);
    desc_writer.u32(1u);  // flags bit 0: geometry embedded
    desc_writer.u32(static_cast<std::uint32_t>(entry.canonical_bytes.size()));
    desc_writer.bytes(entry.canonical_bytes.data(), entry.canonical_bytes.size());
  }

  WfphFileHeader header;
  header.state_version = kPhysicsStateVersion;
  header.kind = WfphFileKind::Header;
  header.salt_check = info.salt_check;
  header.step_index = info.step_index;
  return assemble_file(header,
                       {{WfphSectionType::HeaderInfo, true, std::move(info_writer.out)},
                        {WfphSectionType::Descriptors, true,
                         std::move(desc_writer.out)}});
}

Result<ParsedHeaderFile> parse_physics_header(const std::uint8_t* data,
                                              std::size_t size,
                                              const DescriptorBudgets& budgets) {
  auto parsed = parse_file_structure(data, size, WfphFileKind::Header);
  if (!parsed) return parsed.error();
  const auto* info_payload = find_section(parsed.value(), WfphSectionType::HeaderInfo);
  const auto* desc_payload = find_section(parsed.value(), WfphSectionType::Descriptors);
  if (info_payload == nullptr)
    return parse_error("wfph header file: missing required HeaderInfo section");
  if (desc_payload == nullptr)
    return parse_error("wfph header file: missing required Descriptors section");

  ParsedHeaderFile out;
  out.header = parsed.value().header;
  out.sections = parsed.value().sections;
  {
    Reader r{info_payload->first, info_payload->second, 0, "wfph HeaderInfo section"};
    auto salt = r.u64();
    if (!salt) return salt.error();
    out.info.salt_check = salt.value();
    auto step = r.u64();
    if (!step) return step.error();
    out.info.step_index = step.value();
    auto dt = r.f64_bits();
    if (!dt) return dt.error();
    out.info.dt_seconds = dt.value();
    auto gravity = r.f64_bits();
    if (!gravity) return gravity.error();
    out.info.gravity_y = gravity.value();
    auto hw = r.body_id();
    if (!hw) return hw.error();
    out.info.body_id_high_water = hw.value();
    auto solver = read_solver_settings(r);
    if (!solver) return solver.error();
    out.info.solver = solver.value();
    if (r.remaining() != 0)
      return parse_error("wfph HeaderInfo section: trailing bytes");
    if (out.info.salt_check != out.header.salt_check ||
        out.info.step_index != out.header.step_index)
      return parse_error("wfph header file: HeaderInfo disagrees with file header");
  }
  {
    Reader r{desc_payload->first, desc_payload->second, 0,
             "wfph Descriptors section"};
    auto count = r.u32();
    if (!count) return count.error();
    std::uint64_t min_bytes = 0;
    if (!checked_mul(count.value(), kWfphDescriptorEntryOverheadBytes, min_bytes) ||
        !checked_add(min_bytes, 4, min_bytes) || min_bytes > desc_payload->second)
      return parse_error("wfph Descriptors section: count exceeds section size");
    std::uint64_t total = 0;
    std::array<std::uint8_t, 32> previous{};
    for (std::uint32_t i = 0; i < count.value(); ++i) {
      ShapeDescriptorEntry entry;
      if (r.remaining() < kWfphDescriptorEntryOverheadBytes)
        return parse_error("wfph Descriptors section: truncated entry header");
      std::memcpy(entry.content_hash.data(), r.data + r.pos, 32);
      r.pos += 32;
      auto cook_version = r.u32();
      if (!cook_version) return cook_version.error();
      entry.cook_version = cook_version.value();
      if (entry.cook_version > kCollisionCookVersion)
        return parse_error("wfph Descriptors section: cook_version " +
                           std::to_string(entry.cook_version) +
                           " newer than supported " +
                           std::to_string(kCollisionCookVersion));
      auto flags = r.u32();
      if (!flags) return flags.error();
      if (flags.value() != 1u)
        return parse_error(
            "wfph Descriptors section: flags must be exactly 1 (geometry embedded) "
            "in format v1");
      auto length = r.u32();
      if (!length) return length.error();
      if (length.value() > budgets.max_descriptor_bytes)
        return parse_error(
            "descriptor budget exceeded: single descriptor length " +
            std::to_string(length.value()) + " > limit " +
            std::to_string(budgets.max_descriptor_bytes));
      if (length.value() > r.remaining())
        return parse_error("wfph Descriptors section: canonical bytes truncated");
      std::uint64_t entry_bytes = 0;
      if (!checked_add(length.value(), kWfphDescriptorEntryOverheadBytes,
                       entry_bytes) ||
          !checked_add(total, entry_bytes, total) ||
          total > budgets.max_table_bytes)
        return parse_error(
            "descriptor budget exceeded: whole-save table > limit " +
            std::to_string(budgets.max_table_bytes));
      if (i > 0 && !(previous < entry.content_hash))
        return parse_error(
            "wfph Descriptors section: table not sorted/unique by hash");
      previous = entry.content_hash;
      entry.canonical_bytes.assign(r.data + r.pos, r.data + r.pos + length.value());
      r.pos += length.value();
      const Sha256Digest digest =
          sha256(entry.canonical_bytes.data(), entry.canonical_bytes.size());
      if (std::memcmp(digest.bytes, entry.content_hash.data(), 32) != 0)
        return parse_error(
            "wfph Descriptors section: hash mismatch (table lies about identity)");
      auto desc = parse_canonical_shape_bytes(entry.canonical_bytes);
      if (!desc) return desc.error();
      out.descriptors.push_back(std::move(entry));
    }
    if (r.remaining() != 0)
      return parse_error("wfph Descriptors section: trailing bytes");
  }
  return out;
}

// --- Inspection --------------------------------------------------------------

Result<PhysicsFileInspection> inspect_physics_file(const std::uint8_t* data,
                                                   std::size_t size) {
  if (data == nullptr || size < kWfphHeaderBytes + kWfphTrailerBytes)
    return parse_error("wfph: file too small for header + trailer");
  // Kind dispatch from the header word; full structural parse
  // happens in the kind-specific parser below.
  std::uint32_t kind_word = 0;
  std::memcpy(&kind_word, data + 16, 4);
  PhysicsFileInspection out;
  std::string text;
  auto append_sections = [&text](const std::vector<WfphSectionInfo>& sections) {
    for (const WfphSectionInfo& s : sections) {
      text += "  section type=" + std::to_string(s.type);
      if (s.type >= 1 && s.type <= 6)
        text += std::string(" (") +
                to_string(static_cast<WfphSectionType>(s.type)) + ")";
      text += s.required ? " required" : " optional";
      text += " offset=" + std::to_string(s.offset) +
              " length=" + std::to_string(s.length);
      if (s.skipped) text += " skipped(unknown-optional)";
      text += "\n";
    }
  };
  if (kind_word == static_cast<std::uint32_t>(WfphFileKind::Chunk)) {
    auto parsed = parse_chunk_state(data, size);
    if (!parsed) return parsed.error();
    out.header = parsed.value().header;
    out.sections = parsed.value().sections;
    for (const PhysicsBodyRecord& rec : parsed.value().state.bodies)
      out.body_ids.push_back(rec.id);
    text += "WFPH chunk file\n";
    text += "  format_version=" + std::to_string(out.header.format_version) +
            " state_version=" + std::to_string(out.header.state_version) + "\n";
    text += "  chunk=(" + std::to_string(out.header.coord.cx) + "," +
            std::to_string(out.header.coord.cz) + ") bodies=" +
            std::to_string(out.header.body_count) +
            " step_index=" + std::to_string(out.header.step_index) + "\n";
    append_sections(out.sections);
    text += "  warm_entries=" +
            std::to_string(parsed.value().state.warm_entries.size()) +
            " persistent_points=" +
            std::to_string(parsed.value().state.persistent_points.size()) + "\n";
    for (const BodyId& id : out.body_ids) text += "  body " + id.to_string() + "\n";
  } else if (kind_word == static_cast<std::uint32_t>(WfphFileKind::Header)) {
    auto parsed = parse_physics_header(data, size);
    if (!parsed) return parsed.error();
    out.header = parsed.value().header;
    out.sections = parsed.value().sections;
    for (const ShapeDescriptorEntry& entry : parsed.value().descriptors)
      out.descriptor_hashes.push_back(entry.content_hash);
    text += "WFPH physics header file\n";
    text += "  format_version=" + std::to_string(out.header.format_version) +
            " state_version=" + std::to_string(out.header.state_version) + "\n";
    text += "  step_index=" + std::to_string(parsed.value().info.step_index) +
            " descriptors=" + std::to_string(out.descriptor_hashes.size()) + "\n";
    append_sections(out.sections);
    for (const ShapeDescriptorEntry& entry : parsed.value().descriptors) {
      Sha256Digest digest;
      std::memcpy(digest.bytes, entry.content_hash.data(), 32);
      text += "  descriptor " + digest.hex() +
              " cook_version=" + std::to_string(entry.cook_version) +
              " bytes=" + std::to_string(entry.canonical_bytes.size()) + "\n";
    }
  } else {
    return parse_error("wfph: unknown file kind " + std::to_string(kind_word));
  }
  const Sha256Digest digest = sha256(data, size - kWfphTrailerBytes);
  out.sha256_hex = digest.hex();
  text += "  sha256=" + out.sha256_hex + " (verified)\n";
  out.dump_text = text;
  return out;
}

}  // namespace wf::physics
