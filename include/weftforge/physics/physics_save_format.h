#pragma once

// WEFTFORGE physics: WFPH persistence file format (WF-M5-008 P1,
// design docs/design/M5_008_PERSISTENCE_DESIGN.md s.4/s.16;
// Q4/Q5 supplementary review docs/reviews/M5_008_Q45_REVIEW.md).
//
// P1 SCOPE: the byte format only — canonical little-endian
// encoding, PhysicsChunkState (state v1..v3) serialization,
// shape-descriptor encode/decode/content-hash, corruption
// rejection, and file inspection for wfphys_dump. Save/load
// integration with the ADR-0006 world save (atomic commit, dirty
// tracking, partition hooks) is P2; nothing here touches disk
// except through caller-provided byte buffers.
//
// Format invariants (all enforced on parse, before allocation
// sized by untrusted input):
// - Fixed 64-byte header: magic "WFPH", format_version,
//   header_length, state_version, file kind, chunk coord, body
//   count, salt check value, step index, section count; reserved
//   fields must be zero.
// - Section table (32-byte entries): type, flags (bit 0 =
//   required), offset, length, CRC-32. Sections never overlap the
//   header, the table, each other, or the trailer. Duplicate
//   section types are rejected. Unknown required sections are
//   rejected; unknown optional sections are skipped and reported.
// - Trailer: SHA-256 over every preceding byte (the manifest
//   hash); verified before any section is interpreted.
// - All length/offset/count arithmetic is overflow-checked
//   before allocation. Truncation, malicious lengths, and
//   out-of-bounds offsets are named ParseError rejections.
// - Floats are stored as IEEE bit patterns and round-trip
//   bit-exactly (including NaN payloads and subnormals) at the
//   codec layer. Semantic finiteness/range validation is the
//   separate validate_physics_chunk_state() step the load path
//   runs before restore; the codec never rewrites bits.
// - Hashes cover canonical byte sequences only; platform struct
//   layout never participates. Bit-exactness is a same-build
//   guarantee and is not extrapolated to cross-platform solver
//   determinism (ADR-0012 s.9 boundary).
//
// Shape descriptors store the canonical source bytes verbatim
// (design s.16): identity (SHA-256 over those bytes) and
// recovery data are the same byte string. Budgets: single
// descriptor 32 MiB, per-chunk referenced set 64 MiB, whole
// table 256 MiB (entry overhead 44 B included).

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/physics_types.h"
#include "weftforge/physics/shape_registry.h"
#include "weftforge/physics/solver_settings.h"

namespace wf::physics {

inline constexpr std::uint32_t kWfphFormatVersion = 1;
inline constexpr std::size_t kWfphHeaderBytes = 64;
inline constexpr std::size_t kWfphSectionEntryBytes = 32;
inline constexpr std::size_t kWfphTrailerBytes = 32;  // SHA-256
inline constexpr std::uint32_t kWfphMaxSections = 64;

// Fixed record sizes (format v1). Body record layout by state
// version: v1 = identity/pose/shape/material/filter only; v2
// adds velocities, sleep, bounds, character flag + policy; v3
// keeps the v2 body layout and adds the Characters section.
inline constexpr std::size_t kWfphBodyRecordV1Bytes = 116;
inline constexpr std::size_t kWfphBodyRecordBytes = 184;  // v2/v3
inline constexpr std::size_t kWfphCharacterRecordBytes = 408;
inline constexpr std::size_t kWfphDescriptorEntryOverheadBytes = 44;

inline constexpr std::uint64_t kMaxDescriptorBytes = 32ull << 20;
inline constexpr std::uint64_t kMaxChunkDescriptorBytes = 64ull << 20;
inline constexpr std::uint64_t kMaxDescriptorTableBytes = 256ull << 20;

enum class WfphFileKind : std::uint32_t {
  Chunk = 1,   // per-chunk physics state (Bodies [+ Characters])
  Header = 2,  // world-level physics header (HeaderInfo + Descriptors)
};

enum class WfphSectionType : std::uint32_t {
  Bodies = 1,
  Characters = 2,
  HeaderInfo = 3,
  Descriptors = 4,
  // Solver warm-start entries (WF-M5-008 P3 amendment):
  // optional; readers without support skip it, readers with
  // support validate it fully (count bound, finite impulses).
  WarmStart = 5,
  // Manifold persistence points (WF-M5-008 P3 amendment):
  // optional, same validation discipline as WarmStart.
  PersistentPoints = 6,
};

const char* to_string(WfphFileKind kind);
const char* to_string(WfphSectionType type);

// World-level physics header payload (design s.4.2): the saved
// simulation configuration a resumed world runs by default.
struct PhysicsHeaderInfo {
  std::uint64_t salt_check = 0;
  std::uint64_t step_index = 0;
  double dt_seconds = 1.0 / 60.0;
  double gravity_y = -9.81;
  BodyId body_id_high_water = kInvalidBodyId;  // next IDs never reuse
  SolverSettings solver;
};

struct WfphFileHeader {
  std::uint32_t format_version = kWfphFormatVersion;
  std::uint32_t state_version = kPhysicsStateVersion;
  WfphFileKind kind = WfphFileKind::Chunk;
  world::ChunkCoord coord{};
  std::uint32_t body_count = 0;
  std::uint64_t salt_check = 0;
  std::uint64_t step_index = 0;
};

struct WfphSectionInfo {
  std::uint32_t type = 0;
  bool required = false;
  bool skipped = false;  // unknown optional section, skipped on parse
  std::uint64_t offset = 0;
  std::uint64_t length = 0;
  std::uint32_t crc32 = 0;
};

// --- Chunk files -------------------------------------------------

// Serializes a chunk state (state_version must be supported;
// v1/v2 states serialize at their stored version for golden-file
// production, v3 is the write version for real saves). Bodies
// are encoded sorted by BodyId; duplicate BodyIds are
// InvalidArgument. Encoding is deterministic: identical input
// produces identical bytes.
Result<std::vector<std::uint8_t>> serialize_chunk_state(
    const PhysicsChunkState& state, std::uint64_t salt_check,
    std::uint64_t step_index = 0);

struct ParsedChunkFile {
  WfphFileHeader header;
  PhysicsChunkState state;
  std::vector<WfphSectionInfo> sections;
};

// Structural parse: header/section/trailer validation, CRC and
// SHA-256 verification, record decoding at the stored state
// version with v1/v2 migration into the in-memory record types
// (design s.4.3). Float bits are preserved exactly; semantic
// validation is validate_physics_chunk_state().
Result<ParsedChunkFile> parse_chunk_state(const std::uint8_t* data,
                                          std::size_t size);
inline Result<ParsedChunkFile> parse_chunk_state(
    const std::vector<std::uint8_t>& bytes) {
  return parse_chunk_state(bytes.data(), bytes.size());
}

// Semantic validation mirroring restore's whole-block checks:
// finite values, enum ranges, home-chunk match, BodyId
// uniqueness, character-record consistency. Named ParseError /
// InvalidArgument on failure; nothing is registered on failure.
Status validate_physics_chunk_state(const PhysicsChunkState& state);

// --- Shape descriptors (design s.16) ------------------------------

struct ShapeDescriptorEntry {
  std::array<std::uint8_t, 32> content_hash{};
  std::uint32_t cook_version = kCollisionCookVersion;
  std::vector<std::uint8_t> canonical_bytes;  // verbatim WFSH bytes
};

// Parses canonical shape bytes back into a ShapeDesc. Every
// count is bounds-checked against the remaining bytes and the
// 002 input caps before allocation; the parsed descriptor is
// re-validated and re-encoded — bytes that are not in canonical
// form (unsorted hull points, -0.0, trailing data) are
// ParseError. dynamic_mesh=1 is ParseError (never registrable,
// so never legitimately saved).
Result<ShapeDesc> parse_canonical_shape_bytes(const std::uint8_t* data,
                                              std::size_t size);
inline Result<ShapeDesc> parse_canonical_shape_bytes(
    const std::vector<std::uint8_t>& bytes) {
  return parse_canonical_shape_bytes(bytes.data(), bytes.size());
}

struct DescriptorBudgets {
  std::uint64_t max_descriptor_bytes = kMaxDescriptorBytes;
  std::uint64_t max_chunk_bytes = kMaxChunkDescriptorBytes;
  std::uint64_t max_table_bytes = kMaxDescriptorTableBytes;
};

// Builds a deduplicated, hash-sorted descriptor table from shape
// sources. Save-side budget enforcement: exceeding any budget
// is CapacityExceeded naming the budget. Two distinct canonical
// byte strings under one hash are a named collision error
// (full-byte comparison, design s.16.4).
Result<std::vector<ShapeDescriptorEntry>> build_descriptor_table(
    const std::vector<ShapeDesc>& descs,
    const DescriptorBudgets& budgets = {});

// Referenced-descriptor byte total for one chunk state (distinct
// hashes referenced by its bodies; 0-hash = no shape). Save-side
// chunk budget check (CapacityExceeded) and load-side variant
// (ParseError) share the accounting.
Result<std::uint64_t> chunk_descriptor_bytes(
    const std::vector<ShapeDescriptorEntry>& table,
    const PhysicsChunkState& state, const DescriptorBudgets& budgets,
    bool load_side);

// Registers every descriptor with the registry (dedup by hash;
// full-byte collision defense against resident geometry) and
// waits (bounded) for cooks. Cook failure is a named error
// naming the shape hash — never substitute geometry.
Result<std::vector<ShapeHandle>> register_shape_descriptors(
    ShapeRegistry& registry,
    const std::vector<ShapeDescriptorEntry>& table,
    double timeout_seconds = 30.0);

// --- Physics header files -----------------------------------------

Result<std::vector<std::uint8_t>> serialize_physics_header(
    const PhysicsHeaderInfo& info,
    const std::vector<ShapeDescriptorEntry>& descriptors,
    const DescriptorBudgets& budgets = {});

struct ParsedHeaderFile {
  WfphFileHeader header;
  PhysicsHeaderInfo info;
  std::vector<ShapeDescriptorEntry> descriptors;
  std::vector<WfphSectionInfo> sections;
};

// Parses a physics header file. Load-side budget enforcement
// (ParseError), per-entry hash recomputation, canonical-form
// validation, sorted/unique table keys, and cook-version gating
// (newer than supported is ParseError before registration).
Result<ParsedHeaderFile> parse_physics_header(
    const std::uint8_t* data, std::size_t size,
    const DescriptorBudgets& budgets = {});
inline Result<ParsedHeaderFile> parse_physics_header(
    const std::vector<std::uint8_t>& bytes,
    const DescriptorBudgets& budgets = {}) {
  return parse_physics_header(bytes.data(), bytes.size(), budgets);
}

// --- Inspection (wfphys_dump backend) ------------------------------

struct PhysicsFileInspection {
  WfphFileHeader header;
  std::vector<WfphSectionInfo> sections;
  std::string sha256_hex;   // trailer manifest hash (verified)
  std::vector<BodyId> body_ids;                    // chunk files
  std::vector<std::array<std::uint8_t, 32>> descriptor_hashes;  // header files
  std::string dump_text;    // human-readable inspection report
};

// Inspects a WFPH file without registering anything. On failure
// the Error message names the rejection reason (the dump tool
// prints it verbatim).
Result<PhysicsFileInspection> inspect_physics_file(const std::uint8_t* data,
                                                   std::size_t size);
inline Result<PhysicsFileInspection> inspect_physics_file(
    const std::vector<std::uint8_t>& bytes) {
  return inspect_physics_file(bytes.data(), bytes.size());
}

}  // namespace wf::physics
