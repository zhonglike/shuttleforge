// Shuttleforge M8-M11 advance, twelfth cut (2026-12-25
// late, based on advance11). Data-layer pieces only:
//
//  M10+: dissolve-frame presentation offset -- the
//      advance6/7/8 dissolve document evaluation (which
//      frames are blend frames, weight_b per frame) joined
//      with the advance11 AvAlignSim (audio master clock x
//      vsync grid). For every vsync tick that presents a
//      dissolving frame, the presentation offset
//      (offset_ms, sync error before the correction
//      decision) is recorded: distribution (mean / p95 /
//      max), correction-decision counts during dissolves
//      vs outside, and how many dissolve frames were
//      dropped/repeated by alignment corrections (a blend
//      frame skipped or shown twice changes the dissolve
//      the viewer sees -- quantified, not hidden).
//      Deterministic hash; illegal config named-refused.
//      No real vsync / GPU presentation / audio device
//      (NOT_VERIFIED beyond this model).
//
//  AICL+: editor panel data layer merging the advance11
//      package console rows with the aicl_console.h script
//      console rows into one panel model: unified rows
//      (package rows + script rows, each with named status
//      and error), selection (by stable row id, survives
//      filtering), filtering (status class / keyword,
//      case-insensitive), error jump targets (file + line
//      parsed from named errors: "path.aicl:12[:3]" or a
//      "line N" mention against the row's known script
//      path; unparseable errors yield no target, never a
//      guessed one), and summary counts. Pure data layer:
//      loads nothing, cannot widen AiPolicy (A3 online
//      channel still needs owner authorization, not done).
//
//  M11+: QEM LOD over a real glTF-parsed mesh -- a
//      synthetic sphere mesh is written as a binary glTF
//      (.glb) by glb_write_mesh, parsed back through the
//      engine glTF parser (assets/import_parsers.h
//      parse_glb, the header-only import layer; the RHI
//      scene loader gltf_loader.h is not used), converted
//      to the advance11 LodMesh, simplified per level by
//      qem_simplify, each level exported to .glb and
//      re-parsed for round-trip verification (face/vertex
//      counts, sampled error monotonicity). The sphere is
//      synthetic and named as such everywhere;
//      formal_assets_present stays 0 -- this fabricates no
//      formal asset and the licence gate is untouched.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/assets/import_parsers.h"
#include "weftforge/framework/aicl_console.h"
#include "weftforge/render/m8_m11_advance11.h"

namespace wf::milestone {

// ============================ M10+ ==========================
// Dissolve-frame presentation offset over AvAlignSim.
struct DissolveAlignConfig {
  AvAlignConfig align;  // refresh/fps/drift/duration...
  std::string initial_shot;
};

struct DissolveAlignTick {
  std::int64_t vsync_index = 0;
  std::int64_t frame = -1;      // content frame presented
  bool dissolving = false;      // frame is a blend frame
  float weight_b = 0.0f;        // dissolve weight if so
  AudioSyncDecision decision = AudioSyncDecision::Present;
  double offset_ms = 0.0;       // sync error before decision
};

struct DissolveAlignResult {
  std::string error;
  std::vector<DissolveAlignTick> ticks;
  // Dissolve-frame presentation offset distribution.
  std::int64_t dissolve_ticks = 0;    // ticks showing blend
  std::int64_t dissolve_frames = 0;   // distinct blend frames
  double dissolve_offset_mean_ms = 0.0;
  double dissolve_offset_p95_ms = 0.0;  // of |offset|
  double dissolve_offset_max_ms = 0.0;  // of |offset|
  // Offset at the tick each blend frame is FIRST shown
  // (per-tick offsets above include pulldown repeats,
  // which quantize to +-1 frame by construction).
  std::int64_t dissolve_first_presentations = 0;
  double dissolve_first_offset_mean_ms = 0.0;
  double dissolve_first_offset_max_ms = 0.0;  // of |offset|
  double overall_offset_max_ms = 0.0;
  // Correction decisions split by dissolve membership.
  std::int64_t dissolve_present = 0;
  std::int64_t dissolve_drop = 0;     // DROP_FRAME on blend
  std::int64_t dissolve_repeat = 0;   // REPEAT_FRAME on blend
  std::int64_t dissolve_trim = 0;     // RATE_TRIM on blend
  std::int64_t plain_drop = 0;
  std::int64_t plain_repeat = 0;
  std::int64_t plain_trim = 0;
  // Blend frames never presented, or held beyond normal
  // pulldown cadence, because alignment corrections
  // skipped/repeated them (the dissolve as seen).
  std::int64_t dissolve_frames_skipped = 0;
  std::int64_t dissolve_frames_repeated = 0;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline DissolveAlignResult simulate_dissolve_align(
    const DissolveDocument& doc,
    const DissolveAlignConfig& cfg) {
  DissolveAlignResult out;
  if (cfg.initial_shot.empty()) {
    out.error = "DISSOLVE_ALIGN_INITIAL_SHOT_EMPTY";
    return out;
  }
  if (!std::isfinite(cfg.align.fps) || cfg.align.fps <= 0.0) {
    out.error = "DISSOLVE_ALIGN_FPS_INVALID";
    return out;
  }
  if (!std::isfinite(cfg.align.duration_s) ||
      cfg.align.duration_s <= 0.0) {
    out.error = "DISSOLVE_ALIGN_DURATION_INVALID";
    return out;
  }
  const int frame_count = static_cast<int>(
      std::llround(cfg.align.duration_s * cfg.align.fps));
  if (frame_count <= 0) {
    out.error = "DISSOLVE_ALIGN_FRAME_COUNT_INVALID";
    return out;
  }
  const DissolvePlayback pb = evaluate_dissolve_document(
      doc, cfg.align.fps, frame_count, cfg.initial_shot);
  if (!pb.ok()) {
    out.error = pb.error;
    return out;
  }
  const AvAlignResult av = simulate_av_align(cfg.align);
  if (!av.ok()) {
    out.error = av.error;
    return out;
  }
  std::vector<std::int64_t> shown(
      static_cast<std::size_t>(frame_count), 0);
  std::vector<double> dissolve_abs_offsets;
  double dissolve_offset_sum = 0.0;
  double dissolve_first_offset_sum = 0.0;
  std::int64_t prev_frame = -2;
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  };
  mix(av.hash);
  mix(pb.hash);
  for (const AvAlignTick& t : av.ticks) {
    DissolveAlignTick dt;
    dt.vsync_index = t.vsync_index;
    dt.frame = t.frame;
    dt.decision = t.decision;
    dt.offset_ms = t.offset_ms;
    if (t.frame >= 0 && t.frame < frame_count) {
      const DissolveFrameState& st =
          pb.frames[static_cast<std::size_t>(t.frame)];
      dt.dissolving = st.dissolving && st.weight_b > 0.0f &&
                      st.weight_b < 1.0f;
      dt.weight_b = st.weight_b;
      shown[static_cast<std::size_t>(t.frame)] += 1;
    }
    out.ticks.push_back(dt);
    out.overall_offset_max_ms = std::max(
        out.overall_offset_max_ms, std::abs(t.offset_ms));
    if (dt.dissolving) {
      ++out.dissolve_ticks;
      if (t.frame != prev_frame) {
        ++out.dissolve_first_presentations;
        dissolve_first_offset_sum += t.offset_ms;
        out.dissolve_first_offset_max_ms = std::max(
            out.dissolve_first_offset_max_ms,
            std::abs(t.offset_ms));
      }
      dissolve_offset_sum += t.offset_ms;
      dissolve_abs_offsets.push_back(std::abs(t.offset_ms));
      switch (t.decision) {
        case AudioSyncDecision::Present:
          ++out.dissolve_present; break;
        case AudioSyncDecision::DropFrame:
          ++out.dissolve_drop; break;
        case AudioSyncDecision::RepeatFrame:
          ++out.dissolve_repeat; break;
        case AudioSyncDecision::RateTrim:
          ++out.dissolve_trim; break;
      }
    } else {
      switch (t.decision) {
        case AudioSyncDecision::Present: break;
        case AudioSyncDecision::DropFrame:
          ++out.plain_drop; break;
        case AudioSyncDecision::RepeatFrame:
          ++out.plain_repeat; break;
        case AudioSyncDecision::RateTrim:
          ++out.plain_trim; break;
      }
    }
    prev_frame = t.frame;
    mix(static_cast<std::uint64_t>(t.frame + 2));
    mix(dt.dissolving ? 1u : 0u);
    mix(static_cast<std::uint64_t>(
        std::llround(dt.weight_b * 100000.0)));
    mix(static_cast<std::uint64_t>(t.decision) + 1);
  }
  for (int f = 0; f < frame_count; ++f) {
    const DissolveFrameState& st =
        pb.frames[static_cast<std::size_t>(f)];
    if (!(st.dissolving && st.weight_b > 0.0f &&
          st.weight_b < 1.0f))
      continue;
    ++out.dissolve_frames;
    const std::int64_t n = shown[static_cast<std::size_t>(f)];
    if (n == 0) ++out.dissolve_frames_skipped;
    // Normal pulldown shows a frame ceil(refresh/fps)
    // ticks (2.5 -> up to 3 at 24fps/60Hz); only beyond
    // that (+1 slack) is a blend frame truly held over.
    const std::int64_t expected_max =
        static_cast<std::int64_t>(std::ceil(
            cfg.align.refresh_hz / cfg.align.fps)) + 1;
    if (n > expected_max) ++out.dissolve_frames_repeated;
  }
  if (out.dissolve_ticks > 0) {
    out.dissolve_offset_mean_ms =
        dissolve_offset_sum /
        static_cast<double>(out.dissolve_ticks);
    std::sort(dissolve_abs_offsets.begin(),
              dissolve_abs_offsets.end());
    const std::size_t idx = static_cast<std::size_t>(
        std::ceil(0.95 * static_cast<double>(
                             dissolve_abs_offsets.size()))) - 1;
    out.dissolve_offset_p95_ms = dissolve_abs_offsets[idx];
    out.dissolve_offset_max_ms = dissolve_abs_offsets.back();
  }
  if (out.dissolve_first_presentations > 0)
    out.dissolve_first_offset_mean_ms =
        dissolve_first_offset_sum /
        static_cast<double>(out.dissolve_first_presentations);
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Merged editor panel model: package console rows
// (advance11) + script console rows (aicl_console.h).
enum class AiclPanelRowKind { Package, Script };
enum class AiclPanelStatusClass { Ok, Warn, Error };

inline const char* aicl_panel_status_class_name(
    AiclPanelStatusClass c) {
  switch (c) {
    case AiclPanelStatusClass::Ok: return "OK";
    case AiclPanelStatusClass::Warn: return "WARN";
    case AiclPanelStatusClass::Error: return "ERROR";
  }
  return "?";
}

struct AiclErrorJump {
  bool valid = false;
  std::string file;
  std::int64_t line = 0;    // 1-based when valid
  std::int64_t column = 0;  // 0 = not present in error
};

// Parse a jump target out of a named error. Recognised
// shapes: "<path>.aicl:<line>[:<col>]" / ".aijs:" anywhere
// in the string (path taken back to the last whitespace
// or ':'-free token start), and "line <N>" combined with
// the row's known script path. Anything else: invalid,
// never guessed.
inline AiclErrorJump aicl_parse_error_jump(
    const std::string& error,
    const std::string& known_script_path = "") {
  AiclErrorJump out;
  for (const char* ext : {".aicl:", ".aijs:"}) {
    const std::size_t pos = error.find(ext);
    if (pos == std::string::npos) continue;
    const std::size_t num_begin = pos + std::strlen(ext);
    std::size_t i = num_begin;
    std::int64_t line = 0;
    bool any = false;
    while (i < error.size() &&
           std::isdigit(static_cast<unsigned char>(error[i]))) {
      line = line * 10 + (error[i] - '0');
      ++i;
      any = true;
    }
    if (!any || line <= 0) continue;
    std::int64_t column = 0;
    if (i < error.size() && error[i] == ':') {
      std::size_t j = i + 1;
      std::int64_t col = 0;
      bool any_col = false;
      while (j < error.size() &&
             std::isdigit(static_cast<unsigned char>(error[j]))) {
        col = col * 10 + (error[j] - '0');
        ++j;
        any_col = true;
      }
      if (any_col) column = col;
    }
    // Path start: walk back over path characters.
    std::size_t begin = pos;
    while (begin > 0) {
      const char c = error[begin - 1];
      if (std::isalnum(static_cast<unsigned char>(c)) ||
          c == '/' || c == '.' || c == '_' || c == '-' ||
          c == '\\')
        --begin;
      else
        break;
    }
    out.valid = true;
    out.file = error.substr(begin, pos - begin) +
               std::string(ext).substr(0, 5);
    out.line = line;
    out.column = column;
    return out;
  }
  if (!known_script_path.empty()) {
    const std::size_t pos = error.find("line ");
    if (pos != std::string::npos) {
      std::size_t i = pos + 5;
      std::int64_t line = 0;
      bool any = false;
      while (i < error.size() &&
             std::isdigit(static_cast<unsigned char>(error[i]))) {
        line = line * 10 + (error[i] - '0');
        ++i;
        any = true;
      }
      if (any && line > 0) {
        out.valid = true;
        out.file = known_script_path;
        out.line = line;
        return out;
      }
    }
  }
  return out;
}

struct AiclPanelRow {
  std::string id;  // stable: "pkg:<name>" / "script:<name>"
  AiclPanelRowKind kind = AiclPanelRowKind::Script;
  std::string title;        // package or script name
  std::string status;       // named status/outcome
  AiclPanelStatusClass status_class =
      AiclPanelStatusClass::Ok;
  std::string detail;       // counts / version line
  std::string error;        // first named error, "" if none
  AiclErrorJump jump;       // parsed from error when possible
  bool healthy() const {
    return status_class == AiclPanelStatusClass::Ok;
  }
};

struct AiclPanelSummary {
  std::size_t rows = 0;
  std::size_t packages = 0;
  std::size_t scripts = 0;
  std::size_t ok = 0;
  std::size_t warn = 0;
  std::size_t error = 0;
  std::size_t jumpable = 0;  // rows with a valid jump target
  std::uint64_t hash = 0;
  bool all_healthy() const { return warn == 0 && error == 0; }
};

struct AiclPanelFilter {
  bool show_ok = true;
  bool show_warn = true;
  bool show_error = true;
  std::string keyword;  // case-insensitive substring, ""=all
};

class AiclEditorPanelModel {
 public:
  // Rebuild rows from the two console sources. Package
  // rows first (load order), then script rows (registry
  // order). Selection survives a rebuild when the row id
  // still exists; otherwise it clears (named by
  // selection_cleared() until the next select).
  void rebuild(const AiclPackageConsoleSummary& packages,
               const std::vector<aicl_host::AiclConsoleRow>&
                   scripts) {
    rows_.clear();
    for (const AiclPackageConsoleRow& r : packages.rows) {
      AiclPanelRow row;
      row.id = "pkg:" + r.package_name;
      row.kind = AiclPanelRowKind::Package;
      row.title = r.package_name;
      row.status = aicl_package_status_name(r.status);
      row.status_class =
          r.status == AiclPackageStatus::AllLoaded
              ? AiclPanelStatusClass::Ok
              : r.status == AiclPackageStatus::Partial
                    ? AiclPanelStatusClass::Warn
                    : AiclPanelStatusClass::Error;
      row.detail = "loaded=" + std::to_string(r.loaded) +
                   "/" + std::to_string(r.scripts) +
                   " failed=" + std::to_string(r.failed) +
                   " skipped=" + std::to_string(r.skipped) +
                   " rolled_back=" +
                   std::to_string(r.rolled_back);
      row.error = r.first_error;
      row.jump = aicl_parse_error_jump(row.error);
      rows_.push_back(std::move(row));
    }
    for (const aicl_host::AiclConsoleRow& r : scripts) {
      AiclPanelRow row;
      row.id = "script:" + r.name;
      row.kind = AiclPanelRowKind::Script;
      row.title = r.name;
      row.status = r.outcome.empty() ? "NOT_POLLED" : r.outcome;
      row.status_class =
          r.healthy()
              ? AiclPanelStatusClass::Ok
              : (r.has_active ? AiclPanelStatusClass::Warn
                              : AiclPanelStatusClass::Error);
      row.detail = r.script_path + " v" +
                   std::to_string(r.version) +
                   (r.has_active ? " active" : " inactive");
      if (!r.healthy()) row.error = r.message;
      row.jump =
          aicl_parse_error_jump(row.error, r.script_path);
      rows_.push_back(std::move(row));
    }
    if (!selected_id_.empty() &&
        find_row(selected_id_) == nullptr) {
      selected_id_.clear();
      selection_cleared_ = true;
    }
  }

  const std::vector<AiclPanelRow>& rows() const {
    return rows_;
  }
  const AiclPanelRow* find_row(const std::string& id) const {
    for (const AiclPanelRow& r : rows_)
      if (r.id == id) return &r;
    return nullptr;
  }

  // Selection by stable id. Unknown id is a named refusal
  // and leaves the previous selection untouched.
  std::string select(const std::string& id) {
    if (find_row(id) == nullptr)
      return "AICL_PANEL_UNKNOWN_ROW:" + id;
    selected_id_ = id;
    selection_cleared_ = false;
    return "";
  }
  void clear_selection() {
    selected_id_.clear();
    selection_cleared_ = false;
  }
  const std::string& selected_id() const {
    return selected_id_;
  }
  bool selection_cleared() const { return selection_cleared_; }
  const AiclPanelRow* selected_row() const {
    return selected_id_.empty() ? nullptr
                                : find_row(selected_id_);
  }
  // Jump target of the selected row; invalid when nothing
  // is selected or its error carries no location.
  AiclErrorJump selected_jump() const {
    const AiclPanelRow* r = selected_row();
    return r == nullptr ? AiclErrorJump{} : r->jump;
  }
  // Move selection to the next/previous error-class row
  // (editor "next problem" key). Named refusal when there
  // is no error row at all; wraps around.
  std::string select_next_error(bool forward = true) {
    if (rows_.empty()) return "AICL_PANEL_EMPTY";
    const std::size_t n = rows_.size();
    std::size_t cur = n;  // n = no selection
    for (std::size_t i = 0; i < n; ++i)
      if (rows_[i].id == selected_id_) cur = i;
    for (std::size_t step = 1; step <= n; ++step) {
      const std::size_t idx =
          cur == n
              ? (forward ? step - 1 : n - step)
              : (forward ? (cur + step) % n
                         : (cur + n - (step % n)) % n);
      if (rows_[idx].status_class ==
          AiclPanelStatusClass::Error) {
        selected_id_ = rows_[idx].id;
        selection_cleared_ = false;
        return "";
      }
    }
    return "AICL_PANEL_NO_ERROR_ROW";
  }

  std::vector<const AiclPanelRow*> visible_rows(
      const AiclPanelFilter& filter) const {
    std::vector<const AiclPanelRow*> out;
    const std::string kw = lower(filter.keyword);
    for (const AiclPanelRow& r : rows_) {
      const bool class_shown =
          (r.status_class == AiclPanelStatusClass::Ok &&
           filter.show_ok) ||
          (r.status_class == AiclPanelStatusClass::Warn &&
           filter.show_warn) ||
          (r.status_class == AiclPanelStatusClass::Error &&
           filter.show_error);
      if (!class_shown) continue;
      if (!kw.empty()) {
        const std::string hay = lower(
            r.title + " " + r.status + " " + r.detail + " " +
            r.error);
        if (hay.find(kw) == std::string::npos) continue;
      }
      out.push_back(&r);
    }
    return out;
  }

  AiclPanelSummary summary() const {
    AiclPanelSummary s;
    s.rows = rows_.size();
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&h](std::uint64_t v) {
      h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
    };
    for (const AiclPanelRow& r : rows_) {
      if (r.kind == AiclPanelRowKind::Package)
        ++s.packages;
      else
        ++s.scripts;
      switch (r.status_class) {
        case AiclPanelStatusClass::Ok: ++s.ok; break;
        case AiclPanelStatusClass::Warn: ++s.warn; break;
        case AiclPanelStatusClass::Error: ++s.error; break;
      }
      if (r.jump.valid) ++s.jumpable;
      for (char c : r.id) mix(static_cast<unsigned char>(c));
      mix(static_cast<std::uint64_t>(r.status_class) + 1);
      for (char c : r.status)
        mix(static_cast<unsigned char>(c));
    }
    s.hash = h;
    return s;
  }

  // Deterministic text rendering (panel/log/tests).
  std::vector<std::string> lines(
      const AiclPanelFilter& filter = {}) const {
    std::vector<std::string> out;
    for (const AiclPanelRow* r : visible_rows(filter)) {
      std::string line =
          (r->id == selected_id_ ? "> " : "  ") +
          std::string(r->kind == AiclPanelRowKind::Package
                          ? "PKG "
                          : "SCRIPT ") +
          r->title + " " + r->status + " " + r->detail;
      if (!r->error.empty()) line += " error=" + r->error;
      if (r->jump.valid)
        line += " jump=" + r->jump.file + ":" +
                std::to_string(r->jump.line);
      out.push_back(line);
    }
    return out;
  }

 private:
  static std::string lower(std::string s) {
    for (char& c : s)
      c = static_cast<char>(
          std::tolower(static_cast<unsigned char>(c)));
    return s;
  }
  std::vector<AiclPanelRow> rows_;
  std::string selected_id_;
  bool selection_cleared_ = false;
};

// ============================ M11+ ==========================
// glTF mesh -> QEM LOD levels -> glb export -> re-parse.
// Synthetic input only in tests; nothing here registers a
// formal asset (formal_assets_present stays 0).

// Minimal binary glTF writer for one indexed triangle
// mesh (POSITION float32 + indices uint32, no material).
// Deterministic byte output for identical input.
inline std::vector<std::uint8_t> glb_write_mesh(
    const LodMesh& mesh, const std::string& name) {
  std::vector<std::uint8_t> bin;
  auto push_f32 = [&bin](float v) {
    std::uint8_t b[4];
    std::memcpy(b, &v, 4);
    bin.insert(bin.end(), b, b + 4);
  };
  auto push_u32 = [&bin](std::uint32_t v) {
    for (int i = 0; i < 4; ++i)
      bin.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
  };
  std::array<float, 3> mn{1e30f, 1e30f, 1e30f};
  std::array<float, 3> mx{-1e30f, -1e30f, -1e30f};
  for (const LodVec3& p : mesh.positions) {
    const std::array<float, 3> f{static_cast<float>(p.x),
                                 static_cast<float>(p.y),
                                 static_cast<float>(p.z)};
    for (int i = 0; i < 3; ++i) {
      mn[i] = std::min(mn[i], f[i]);
      mx[i] = std::max(mx[i], f[i]);
      push_f32(f[i]);
    }
  }
  const std::size_t pos_bytes = bin.size();
  for (const auto& face : mesh.faces)
    for (std::uint32_t idx : face) push_u32(idx);
  const std::size_t idx_bytes = bin.size() - pos_bytes;
  auto num = [](double v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.9g", v);
    return std::string(buf);
  };
  const std::string json =
      "{\"asset\":{\"version\":\"2.0\",\"generator\":"
      "\"shuttleforge-advance12-synthetic\"},"
      "\"scene\":0,\"scenes\":[{\"nodes\":[0]}],"
      "\"nodes\":[{\"mesh\":0,\"name\":\"" + name + "\"}],"
      "\"meshes\":[{\"name\":\"" + name +
      "\",\"primitives\":[{\"attributes\":{\"POSITION\":0},"
      "\"indices\":1,\"mode\":4}]}],"
      "\"accessors\":["
      "{\"bufferView\":0,\"componentType\":5126,"
      "\"count\":" +
      std::to_string(mesh.positions.size()) +
      ",\"type\":\"VEC3\",\"min\":[" + num(mn[0]) + "," +
      num(mn[1]) + "," + num(mn[2]) + "],\"max\":[" +
      num(mx[0]) + "," + num(mx[1]) + "," + num(mx[2]) +
      "]},"
      "{\"bufferView\":1,\"componentType\":5125,\"count\":" +
      std::to_string(mesh.faces.size() * 3) +
      ",\"type\":\"SCALAR\"}],"
      "\"bufferViews\":["
      "{\"buffer\":0,\"byteOffset\":0,\"byteLength\":" +
      std::to_string(pos_bytes) + "},"
      "{\"buffer\":0,\"byteOffset\":" +
      std::to_string(pos_bytes) + ",\"byteLength\":" +
      std::to_string(idx_bytes) + "}],"
      "\"buffers\":[{\"byteLength\":" +
      std::to_string(bin.size()) + "}]}";
  std::vector<std::uint8_t> out;
  auto out_u32 = [&out](std::uint32_t v) {
    for (int i = 0; i < 4; ++i)
      out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
  };
  const std::size_t json_padded = (json.size() + 3) & ~3u;
  const std::size_t bin_padded = (bin.size() + 3) & ~3u;
  out_u32(0x46546C67u);  // "glTF"
  out_u32(2u);
  out_u32(static_cast<std::uint32_t>(12 + 8 + json_padded +
                                     8 + bin_padded));
  out_u32(static_cast<std::uint32_t>(json_padded));
  out_u32(0x4E4F534Au);  // "JSON"
  out.insert(out.end(), json.begin(), json.end());
  out.insert(out.end(), json_padded - json.size(), ' ');
  out_u32(static_cast<std::uint32_t>(bin_padded));
  out_u32(0x004E4942u);  // "BIN\0"
  out.insert(out.end(), bin.begin(), bin.end());
  out.insert(out.end(), bin_padded - bin.size(), 0);
  return out;
}

struct GltfLodLevel {
  int level = 0;
  double ratio = 1.0;
  std::size_t faces = 0;
  std::size_t vertices = 0;
  double error_max = 0.0;   // sampled, vs source vertices
  double error_mean = 0.0;
  std::size_t glb_bytes = 0;
  // Round-trip re-parse of the exported glb.
  std::size_t roundtrip_faces = 0;
  std::size_t roundtrip_vertices = 0;
  bool roundtrip_ok = false;
};

struct GltfLodResult {
  std::string error;
  std::string mesh_name;
  std::size_t source_faces = 0;
  std::size_t source_vertices = 0;
  std::vector<GltfLodLevel> levels;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Parse glb bytes with the engine glTF import parser,
// take the first mesh primitive, QEM-simplify it at
// ratio 0.5^level for `levels` levels, export each level
// to glb and re-parse it. Named refusals: unparseable
// input, no mesh/primitive, non-triangle primitive,
// empty mesh, invalid levels, QEM refusal (propagated),
// round-trip mismatch.
inline GltfLodResult gltf_qem_lod_roundtrip(
    const std::vector<std::uint8_t>& glb, int levels) {
  GltfLodResult out;
  if (levels < 1 || levels > 8) {
    out.error = "GLTF_LOD_LEVELS_INVALID:" +
                std::to_string(levels);
    return out;
  }
  if (glb.empty()) {
    out.error = "GLTF_LOD_INPUT_EMPTY";
    return out;
  }
  const assetpipe::GltfImport imp = assetpipe::parse_glb(
      glb.data(), glb.size(), "advance12_input.glb");
  if (!imp.ok()) {
    out.error = "GLTF_LOD_PARSE_FAILED";
    for (const auto& e : imp.file.report.issues)
      if (e.severity == assetpipe::Severity::Error)
        out.error += ":" + e.code;
    return out;
  }
  if (imp.meshes.empty() ||
      imp.meshes.front().primitives.empty()) {
    out.error = "GLTF_LOD_NO_MESH";
    return out;
  }
  const assetpipe::GltfPrimitive& prim =
      imp.meshes.front().primitives.front();
  if (prim.mode != 4) {
    out.error = "GLTF_LOD_PRIMITIVE_NOT_TRIANGLES:" +
                std::to_string(prim.mode);
    return out;
  }
  out.mesh_name = imp.meshes.front().name;
  LodMesh source;
  for (const auto& p : prim.mesh.positions)
    source.positions.push_back(
        {static_cast<double>(p[0]), static_cast<double>(p[1]),
         static_cast<double>(p[2])});
  if (prim.mesh.indices.size() % 3 != 0) {
    out.error = "GLTF_LOD_INDEX_COUNT_NOT_MULTIPLE_OF_3";
    return out;
  }
  for (std::size_t i = 0; i < prim.mesh.indices.size();
       i += 3)
    source.faces.push_back({prim.mesh.indices[i],
                            prim.mesh.indices[i + 1],
                            prim.mesh.indices[i + 2]});
  if (source.positions.empty() || source.faces.empty()) {
    out.error = "GLTF_LOD_MESH_EMPTY";
    return out;
  }
  out.source_faces = source.faces.size();
  out.source_vertices = source.positions.size();
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  };
  mix(out.source_faces);
  mix(out.source_vertices);
  for (int level = 0; level < levels; ++level) {
    const double ratio = std::pow(0.5, level);
    QemSimplifyResult r = qem_simplify(source, ratio);
    if (!r.ok()) {
      out.error = r.error;
      out.levels.clear();
      return out;
    }
    GltfLodLevel lv;
    lv.level = level;
    lv.ratio = ratio;
    lv.faces = r.mesh.faces.size();
    lv.vertices = r.mesh.positions.size();
    lv.error_max = r.stats.error_max;
    lv.error_mean = r.stats.error_mean;
    const std::vector<std::uint8_t> exported = glb_write_mesh(
        r.mesh, out.mesh_name + "_lod" + std::to_string(level));
    lv.glb_bytes = exported.size();
    const assetpipe::GltfImport re = assetpipe::parse_glb(
        exported.data(), exported.size(), "advance12_lod.glb");
    if (!re.ok() || re.meshes.empty() ||
        re.meshes.front().primitives.empty()) {
      out.error = "GLTF_LOD_ROUNDTRIP_PARSE_FAILED:level" +
                  std::to_string(level);
      out.levels.clear();
      return out;
    }
    const assetpipe::MeshData& rm =
        re.meshes.front().primitives.front().mesh;
    lv.roundtrip_faces = rm.indices.size() / 3;
    lv.roundtrip_vertices = rm.positions.size();
    lv.roundtrip_ok = lv.roundtrip_faces == lv.faces &&
                      lv.roundtrip_vertices == lv.vertices;
    if (!lv.roundtrip_ok) {
      out.error = "GLTF_LOD_ROUNDTRIP_MISMATCH:level" +
                  std::to_string(level);
      out.levels.clear();
      return out;
    }
    mix(lv.faces);
    mix(lv.vertices);
    mix(static_cast<std::uint64_t>(
        std::llround(lv.error_max * 1.0e6)));
    out.levels.push_back(lv);
  }
  out.hash = h;
  return out;
}

}  // namespace wf::milestone
