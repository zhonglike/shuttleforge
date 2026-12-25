// Shuttleforge M8-M11 advance, thirteenth cut
// (2026-12-25 late, based on advance12). Data-layer
// pieces only:
//
//  M10+: dissolve+audio joint presentation report --
//      the advance12 DissolveAlignResult (per-vsync-tick
//      presentation offsets + correction decisions,
//      dissolve vs plain) reduced to a distribution
//      report: |offset| percentiles (p50/p90/p95/p99/max)
//      and histogram for all ticks and for dissolve
//      ticks, first-presentation stats, decision counts,
//      skipped/repeated blend frames, deterministic hash,
//      and a stable JSON export (tools/
//      m10_av_report_demo.cpp prints it). Named refusal
//      on a failed/empty simulation; nothing is
//      fabricated. No real vsync / GPU / audio device
//      (NOT_VERIFIED beyond this model).
//
//  AICL+: editor panel live-row update model --
//      AiclPanelPollDiffer consumes successive
//      AiclEditorPanelModel row snapshots (the advance12
//      panel, rebuilt per poll from the hot-reload /
//      package consoles) and emits the incremental diff
//      a GUI would apply: added / removed / changed rows
//      (changed names WHICH fields moved: status /
//      status_class / detail / error / jump), unchanged
//      count, poll sequence number, deterministic hash.
//      Duplicate row ids in one snapshot are a named
//      refusal and leave the previous snapshot intact.
//      Pure data layer: loads nothing, cannot widen
//      AiPolicy (A3 online channel still needs owner
//      authorization, not done), no GUI.
//
//  M11+: Model Forge pack-format interop validation --
//      the engine reads a .wmfproj container (WEFT MODEL
//      FORGE project pack: stored-entry ZIP holding
//      project.json + manifest.json, manifest fields
//      format/schema_version/project_name/
//      content_sha256/producer{name,version}/versions,
//      as written by Model Forge project_save) and
//      validates it with named refusals: not-a-zip,
//      truncated entry, unsupported compression method,
//      missing manifest/project entry, missing manifest
//      field, format != "wmfproj", content_sha256 not
//      64-hex or not matching SHA-256(project.json),
//      project schema_version != "wmf.project.v1",
//      manifest/project name mismatch. Validation only:
//      nothing is imported, registered or marked formal
//      (formal_assets_present stays 0; the licence gate
//      is untouched). Real third-party .wmfproj files
//      beyond the toy fixture shape are NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance12.h"

namespace wf::milestone {

// ============================ M10+ ==========================
// Dissolve+audio joint presentation report + JSON export.
struct AvOffsetDistribution {
  std::int64_t count = 0;
  double mean_ms = 0.0;    // signed
  double p50_abs_ms = 0.0;
  double p90_abs_ms = 0.0;
  double p95_abs_ms = 0.0;
  double p99_abs_ms = 0.0;
  double max_abs_ms = 0.0;
  // |offset| histogram buckets (ms):
  // [0,5) [5,10) [10,16.7) [16.7,33.4) [33.4,inf)
  std::array<std::int64_t, 5> histogram{};
};

struct AvPresentationReport {
  std::string error;
  std::int64_t ticks = 0;
  AvOffsetDistribution overall;
  AvOffsetDistribution dissolve;
  std::int64_t dissolve_frames = 0;
  std::int64_t dissolve_first_presentations = 0;
  double dissolve_first_offset_mean_ms = 0.0;
  double dissolve_first_offset_max_abs_ms = 0.0;
  std::int64_t dissolve_present = 0;
  std::int64_t dissolve_drop = 0;
  std::int64_t dissolve_repeat = 0;
  std::int64_t dissolve_trim = 0;
  std::int64_t plain_drop = 0;
  std::int64_t plain_repeat = 0;
  std::int64_t plain_trim = 0;
  std::int64_t dissolve_frames_skipped = 0;
  std::int64_t dissolve_frames_repeated = 0;
  std::uint64_t source_hash = 0;  // DissolveAlignResult.hash
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

namespace advance13_detail {
inline AvOffsetDistribution offset_distribution(
    const std::vector<double>& offsets_ms) {
  AvOffsetDistribution d;
  d.count = static_cast<std::int64_t>(offsets_ms.size());
  if (offsets_ms.empty()) return d;
  std::vector<double> abs_sorted;
  abs_sorted.reserve(offsets_ms.size());
  double sum = 0.0;
  for (double o : offsets_ms) {
    sum += o;
    const double a = std::abs(o);
    abs_sorted.push_back(a);
    const std::size_t bucket =
        a < 5.0 ? 0 : a < 10.0 ? 1 : a < 16.7 ? 2
                    : a < 33.4 ? 3 : 4;
    ++d.histogram[bucket];
  }
  d.mean_ms = sum / static_cast<double>(offsets_ms.size());
  std::sort(abs_sorted.begin(), abs_sorted.end());
  auto pct = [&abs_sorted](double q) {
    const std::size_t idx = static_cast<std::size_t>(
        std::ceil(q * static_cast<double>(
                          abs_sorted.size()))) - 1;
    return abs_sorted[std::min(idx, abs_sorted.size() - 1)];
  };
  d.p50_abs_ms = pct(0.50);
  d.p90_abs_ms = pct(0.90);
  d.p95_abs_ms = pct(0.95);
  d.p99_abs_ms = pct(0.99);
  d.max_abs_ms = abs_sorted.back();
  return d;
}
inline std::string json_escape(const std::string& s) {
  std::string out;
  for (char c : s) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (static_cast<unsigned char>(c) < 0x20) {
          char buf[8];
          std::snprintf(buf, sizeof(buf), "\\u%04x", c);
          out += buf;
        } else {
          out += c;
        }
    }
  }
  return out;
}
inline std::string json_num(double v) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.4f", v);
  return buf;
}
inline std::string distribution_json(
    const AvOffsetDistribution& d) {
  std::string s = "{\"count\":" + std::to_string(d.count) +
      ",\"mean_ms\":" + json_num(d.mean_ms) +
      ",\"p50_abs_ms\":" + json_num(d.p50_abs_ms) +
      ",\"p90_abs_ms\":" + json_num(d.p90_abs_ms) +
      ",\"p95_abs_ms\":" + json_num(d.p95_abs_ms) +
      ",\"p99_abs_ms\":" + json_num(d.p99_abs_ms) +
      ",\"max_abs_ms\":" + json_num(d.max_abs_ms) +
      ",\"histogram_abs_ms\":[";
  for (std::size_t i = 0; i < d.histogram.size(); ++i) {
    if (i) s += ",";
    s += std::to_string(d.histogram[i]);
  }
  s += "]}";
  return s;
}
}  // namespace advance13_detail

inline AvPresentationReport av_presentation_report(
    const DissolveAlignResult& sim) {
  AvPresentationReport out;
  if (!sim.ok()) {
    out.error = "AV_REPORT_SOURCE_FAILED:" + sim.error;
    return out;
  }
  if (sim.ticks.empty()) {
    out.error = "AV_REPORT_NO_TICKS";
    return out;
  }
  std::vector<double> all;
  std::vector<double> dissolve;
  all.reserve(sim.ticks.size());
  for (const DissolveAlignTick& t : sim.ticks) {
    all.push_back(t.offset_ms);
    if (t.dissolving) dissolve.push_back(t.offset_ms);
  }
  out.ticks = static_cast<std::int64_t>(sim.ticks.size());
  out.overall =
      advance13_detail::offset_distribution(all);
  out.dissolve =
      advance13_detail::offset_distribution(dissolve);
  out.dissolve_frames = sim.dissolve_frames;
  out.dissolve_first_presentations =
      sim.dissolve_first_presentations;
  out.dissolve_first_offset_mean_ms =
      sim.dissolve_first_offset_mean_ms;
  out.dissolve_first_offset_max_abs_ms =
      sim.dissolve_first_offset_max_ms;
  out.dissolve_present = sim.dissolve_present;
  out.dissolve_drop = sim.dissolve_drop;
  out.dissolve_repeat = sim.dissolve_repeat;
  out.dissolve_trim = sim.dissolve_trim;
  out.plain_drop = sim.plain_drop;
  out.plain_repeat = sim.plain_repeat;
  out.plain_trim = sim.plain_trim;
  out.dissolve_frames_skipped = sim.dissolve_frames_skipped;
  out.dissolve_frames_repeated =
      sim.dissolve_frames_repeated;
  out.source_hash = sim.hash;
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  };
  mix(sim.hash);
  mix(static_cast<std::uint64_t>(out.ticks));
  for (const AvOffsetDistribution* d :
       {&out.overall, &out.dissolve}) {
    mix(static_cast<std::uint64_t>(d->count));
    mix(static_cast<std::uint64_t>(
        std::llround(d->mean_ms * 1000.0)));
    mix(static_cast<std::uint64_t>(
        std::llround(d->p95_abs_ms * 1000.0)));
    mix(static_cast<std::uint64_t>(
        std::llround(d->max_abs_ms * 1000.0)));
    for (std::int64_t n : d->histogram)
      mix(static_cast<std::uint64_t>(n));
  }
  mix(static_cast<std::uint64_t>(out.dissolve_drop));
  mix(static_cast<std::uint64_t>(out.dissolve_repeat));
  mix(static_cast<std::uint64_t>(
      out.dissolve_frames_skipped));
  out.hash = h;
  return out;
}

// Stable JSON export of the report (fixed key order,
// 4-decimal floats). A failed report exports its named
// error only, never partial statistics.
inline std::string av_presentation_report_json(
    const AvPresentationReport& r,
    const std::string& label = "") {
  using advance13_detail::distribution_json;
  using advance13_detail::json_escape;
  using advance13_detail::json_num;
  if (!r.ok())
    return "{\"format\":\"wf-av-presentation-report\","
           "\"version\":1,\"error\":\"" +
           json_escape(r.error) + "\"}";
  std::string s =
      "{\"format\":\"wf-av-presentation-report\","
      "\"version\":1";
  if (!label.empty())
    s += ",\"label\":\"" + json_escape(label) + "\"";
  s += ",\"ticks\":" + std::to_string(r.ticks);
  s += ",\"overall\":" + distribution_json(r.overall);
  s += ",\"dissolve\":" + distribution_json(r.dissolve);
  s += ",\"dissolve_frames\":" +
       std::to_string(r.dissolve_frames);
  s += ",\"dissolve_first_presentations\":" +
       std::to_string(r.dissolve_first_presentations);
  s += ",\"dissolve_first_offset_mean_ms\":" +
       json_num(r.dissolve_first_offset_mean_ms);
  s += ",\"dissolve_first_offset_max_abs_ms\":" +
       json_num(r.dissolve_first_offset_max_abs_ms);
  s += ",\"decisions\":{\"dissolve\":{\"present\":" +
       std::to_string(r.dissolve_present) +
       ",\"drop\":" + std::to_string(r.dissolve_drop) +
       ",\"repeat\":" + std::to_string(r.dissolve_repeat) +
       ",\"trim\":" + std::to_string(r.dissolve_trim) +
       "},\"plain\":{\"drop\":" +
       std::to_string(r.plain_drop) +
       ",\"repeat\":" + std::to_string(r.plain_repeat) +
       ",\"trim\":" + std::to_string(r.plain_trim) + "}}";
  s += ",\"dissolve_frames_skipped\":" +
       std::to_string(r.dissolve_frames_skipped);
  s += ",\"dissolve_frames_repeated\":" +
       std::to_string(r.dissolve_frames_repeated);
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(r.hash));
  s += ",\"hash\":\"";
  s += buf;
  s += "\"}";
  return s;
}

// ============================ AICL+ =========================
// Panel live-row poll diff (advance12 panel snapshots).
struct AiclPanelRowChange {
  std::string id;
  // Which fields moved, named: any of "status",
  // "status_class", "detail", "error", "jump".
  std::vector<std::string> fields;
  AiclPanelRow before;
  AiclPanelRow after;
};

struct AiclPanelPollDiff {
  std::string error;
  std::int64_t sequence = 0;  // 1-based poll number
  std::vector<AiclPanelRow> added;    // new rows, in order
  std::vector<std::string> removed;   // ids, previous order
  std::vector<AiclPanelRowChange> changed;  // snapshot order
  std::int64_t unchanged = 0;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
  bool empty() const {
    return added.empty() && removed.empty() &&
           changed.empty();
  }
};

class AiclPanelPollDiffer {
 public:
  // Feed one rebuilt panel snapshot. First poll diffs
  // against empty (everything added). Duplicate ids are
  // a named refusal; the previous snapshot and sequence
  // stay intact so the next good poll diffs correctly.
  AiclPanelPollDiff poll(
      const std::vector<AiclPanelRow>& rows) {
    AiclPanelPollDiff out;
    std::map<std::string, const AiclPanelRow*> next;
    for (const AiclPanelRow& r : rows) {
      if (r.id.empty()) {
        out.error = "AICL_PANEL_DIFF_EMPTY_ROW_ID";
        return out;
      }
      if (!next.emplace(r.id, &r).second) {
        out.error = "AICL_PANEL_DIFF_DUPLICATE_ROW:" + r.id;
        return out;
      }
    }
    out.sequence = sequence_ + 1;
    for (const AiclPanelRow& r : rows) {
      const auto it = prev_.find(r.id);
      if (it == prev_.end()) {
        out.added.push_back(r);
        continue;
      }
      const AiclPanelRow& b = it->second;
      AiclPanelRowChange change;
      change.id = r.id;
      if (b.status != r.status)
        change.fields.push_back("status");
      if (b.status_class != r.status_class)
        change.fields.push_back("status_class");
      if (b.detail != r.detail)
        change.fields.push_back("detail");
      if (b.error != r.error)
        change.fields.push_back("error");
      if (b.jump.valid != r.jump.valid ||
          b.jump.file != r.jump.file ||
          b.jump.line != r.jump.line ||
          b.jump.column != r.jump.column)
        change.fields.push_back("jump");
      if (change.fields.empty()) {
        ++out.unchanged;
      } else {
        change.before = b;
        change.after = r;
        out.changed.push_back(std::move(change));
      }
    }
    for (const std::string& id : prev_order_)
      if (next.find(id) == next.end())
        out.removed.push_back(id);
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&h](std::uint64_t v) {
      h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
    };
    auto mix_str = [&mix](const std::string& s) {
      for (char c : s) mix(static_cast<unsigned char>(c));
      mix(0xffu);
    };
    mix(static_cast<std::uint64_t>(out.sequence));
    for (const AiclPanelRow& r : out.added) {
      mix(1u);
      mix_str(r.id);
      mix_str(r.status);
    }
    for (const std::string& id : out.removed) {
      mix(2u);
      mix_str(id);
    }
    for (const AiclPanelRowChange& c : out.changed) {
      mix(3u);
      mix_str(c.id);
      for (const std::string& f : c.fields) mix_str(f);
      mix_str(c.after.status);
      mix_str(c.after.error);
    }
    mix(static_cast<std::uint64_t>(out.unchanged));
    out.hash = h;
    // Commit snapshot only on success.
    prev_.clear();
    prev_order_.clear();
    for (const AiclPanelRow& r : rows) {
      prev_.emplace(r.id, r);
      prev_order_.push_back(r.id);
    }
    sequence_ = out.sequence;
    return out;
  }
  std::int64_t sequence() const { return sequence_; }
  std::size_t tracked_rows() const { return prev_.size(); }
  void reset() {
    prev_.clear();
    prev_order_.clear();
    sequence_ = 0;
  }

 private:
  std::map<std::string, AiclPanelRow> prev_;
  std::vector<std::string> prev_order_;
  std::int64_t sequence_ = 0;
};

// ============================ M11+ ==========================
// Model Forge .wmfproj pack interop validation.
struct WmfprojValidation {
  std::string error;
  std::string project_name;
  std::string schema_version;
  std::string producer_name;
  std::string producer_version;
  std::string content_sha256;   // declared in manifest
  std::size_t project_bytes = 0;
  std::size_t entry_count = 0;
  bool content_hash_verified = false;
  // Validation registers nothing formal, ever.
  std::int64_t formal_assets_present = 0;
  bool ok() const { return error.empty(); }
};

namespace advance13_detail {
// Minimal JSON string-field extraction for the flat
// manifest shape Model Forge writes. Not a general JSON
// parser: finds "key" then ':' then a quoted string,
// honouring backslash escapes in the value. Returns
// false when absent or not a string.
inline bool json_string_field(const std::string& text,
                              const std::string& key,
                              std::string& out,
                              std::size_t from = 0) {
  const std::string needle = "\"" + key + "\"";
  std::size_t pos = text.find(needle, from);
  if (pos == std::string::npos) return false;
  pos += needle.size();
  while (pos < text.size() &&
         (text[pos] == ' ' || text[pos] == '\t' ||
          text[pos] == '\n' || text[pos] == '\r' ||
          text[pos] == ':'))
    ++pos;
  if (pos >= text.size() || text[pos] != '"') return false;
  ++pos;
  out.clear();
  while (pos < text.size()) {
    const char c = text[pos++];
    if (c == '"') return true;
    if (c == '\\' && pos < text.size()) {
      const char e = text[pos++];
      switch (e) {
        case 'n': out += '\n'; break;
        case 't': out += '\t'; break;
        case 'r': out += '\r'; break;
        case 'u':  // \uXXXX: keep ASCII, else '?'
          if (pos + 4 <= text.size()) {
            unsigned v = 0;
            bool hex_ok = true;
            for (int i = 0; i < 4; ++i) {
              const char hc = text[pos + i];
              v <<= 4;
              if (hc >= '0' && hc <= '9') v += hc - '0';
              else if (hc >= 'a' && hc <= 'f')
                v += 10 + hc - 'a';
              else if (hc >= 'A' && hc <= 'F')
                v += 10 + hc - 'A';
              else hex_ok = false;
            }
            pos += 4;
            out += (hex_ok && v < 0x80)
                       ? static_cast<char>(v) : '?';
          }
          break;
        default: out += e; break;
      }
    } else {
      out += c;
    }
  }
  return false;  // unterminated string
}
inline std::uint16_t zip_u16(const std::uint8_t* p) {
  return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
}
inline std::uint32_t zip_u32(const std::uint8_t* p) {
  return static_cast<std::uint32_t>(p[0]) |
         (static_cast<std::uint32_t>(p[1]) << 8) |
         (static_cast<std::uint32_t>(p[2]) << 16) |
         (static_cast<std::uint32_t>(p[3]) << 24);
}
}  // namespace advance13_detail

// Validate .wmfproj bytes (stored-entry ZIP written by
// Model Forge project_save). Named refusals, in check
// order; on success the manifest identity fields are
// filled and content_hash_verified is true. This never
// imports or registers an asset.
inline WmfprojValidation validate_wmfproj(
    const std::vector<std::uint8_t>& bytes) {
  using namespace advance13_detail;
  WmfprojValidation out;
  if (bytes.size() < 30 || zip_u32(bytes.data()) != 0x04034b50u) {
    out.error = "WMFPROJ_NOT_ZIP";
    return out;
  }
  std::map<std::string, std::vector<std::uint8_t>> entries;
  std::size_t pos = 0;
  while (pos + 30 <= bytes.size() &&
         zip_u32(&bytes[pos]) == 0x04034b50u) {
    const std::uint16_t method = zip_u16(&bytes[pos + 8]);
    const std::uint32_t comp_size = zip_u32(&bytes[pos + 18]);
    const std::uint32_t raw_size = zip_u32(&bytes[pos + 22]);
    const std::uint16_t name_len = zip_u16(&bytes[pos + 26]);
    const std::uint16_t extra_len = zip_u16(&bytes[pos + 28]);
    const std::size_t name_begin = pos + 30;
    const std::size_t data_begin =
        name_begin + name_len + extra_len;
    if (data_begin > bytes.size() ||
        comp_size > bytes.size() - data_begin) {
      out.error = "WMFPROJ_ENTRY_TRUNCATED";
      return out;
    }
    const std::string name(
        reinterpret_cast<const char*>(&bytes[name_begin]),
        name_len);
    if (method != 0) {
      out.error = "WMFPROJ_UNSUPPORTED_METHOD:" + name +
                  ":" + std::to_string(method);
      return out;
    }
    if (comp_size != raw_size) {
      out.error = "WMFPROJ_STORED_SIZE_MISMATCH:" + name;
      return out;
    }
    if (!entries.emplace(
             name,
             std::vector<std::uint8_t>(
                 bytes.begin() +
                     static_cast<std::ptrdiff_t>(data_begin),
                 bytes.begin() + static_cast<std::ptrdiff_t>(
                                     data_begin + comp_size)))
             .second) {
      out.error = "WMFPROJ_DUPLICATE_ENTRY:" + name;
      return out;
    }
    pos = data_begin + comp_size;
  }
  out.entry_count = entries.size();
  const auto manifest_it = entries.find("manifest.json");
  if (manifest_it == entries.end()) {
    out.error = "WMFPROJ_MANIFEST_MISSING";
    return out;
  }
  const auto project_it = entries.find("project.json");
  if (project_it == entries.end()) {
    out.error = "WMFPROJ_PROJECT_MISSING";
    return out;
  }
  const std::string manifest(manifest_it->second.begin(),
                             manifest_it->second.end());
  const std::string project(project_it->second.begin(),
                            project_it->second.end());
  out.project_bytes = project_it->second.size();
  std::string format;
  if (!json_string_field(manifest, "format", format)) {
    out.error = "WMFPROJ_MANIFEST_FIELD_MISSING:format";
    return out;
  }
  if (format != "wmfproj") {
    out.error = "WMFPROJ_FORMAT_NOT_WMFPROJ:" + format;
    return out;
  }
  if (!json_string_field(manifest, "schema_version",
                         out.schema_version)) {
    out.error =
        "WMFPROJ_MANIFEST_FIELD_MISSING:schema_version";
    return out;
  }
  if (!json_string_field(manifest, "project_name",
                         out.project_name)) {
    out.error =
        "WMFPROJ_MANIFEST_FIELD_MISSING:project_name";
    return out;
  }
  if (!json_string_field(manifest, "content_sha256",
                         out.content_sha256)) {
    out.error =
        "WMFPROJ_MANIFEST_FIELD_MISSING:content_sha256";
    return out;
  }
  if (!formal_gate_is_sha256_hex(out.content_sha256)) {
    out.error = "WMFPROJ_CONTENT_SHA_NOT_HEX64";
    return out;
  }
  const std::size_t producer_pos =
      manifest.find("\"producer\"");
  if (producer_pos == std::string::npos ||
      !json_string_field(manifest, "name",
                         out.producer_name, producer_pos) ||
      !json_string_field(manifest, "version",
                         out.producer_version, producer_pos)) {
    out.error = "WMFPROJ_MANIFEST_FIELD_MISSING:producer";
    return out;
  }
  if (manifest.find("\"versions\"") == std::string::npos) {
    out.error = "WMFPROJ_MANIFEST_FIELD_MISSING:versions";
    return out;
  }
  std::string project_schema;
  if (!json_string_field(project, "schema_version",
                         project_schema)) {
    out.error = "WMFPROJ_PROJECT_FIELD_MISSING:schema_version";
    return out;
  }
  if (project_schema != "wmf.project.v1") {
    out.error =
        "WMFPROJ_PROJECT_SCHEMA_UNSUPPORTED:" + project_schema;
    return out;
  }
  if (out.schema_version != project_schema) {
    out.error = "WMFPROJ_SCHEMA_VERSION_MISMATCH:manifest=" +
                out.schema_version +
                " project=" + project_schema;
    return out;
  }
  std::string project_name;
  if (!json_string_field(project, "name", project_name)) {
    out.error = "WMFPROJ_PROJECT_FIELD_MISSING:name";
    return out;
  }
  if (project_name != out.project_name) {
    out.error = "WMFPROJ_PROJECT_NAME_MISMATCH:manifest=" +
                out.project_name + " project=" + project_name;
    return out;
  }
  const std::string actual = formal_asset_sha256_hex(
      project_it->second.data(), project_it->second.size());
  if (actual != out.content_sha256) {
    out.error = "WMFPROJ_CONTENT_SHA_MISMATCH";
    return out;
  }
  out.content_hash_verified = true;
  return out;
}

}  // namespace wf::milestone
