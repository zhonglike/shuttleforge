// Shuttleforge M8-M11 advance, thirty-second cut
// (2026-12-26, based on advance31). Wiring pieces
// only; M8 is not touched by this cut:
//
//  M9+: rotating spot-check encode, fresh class --
//      run_vbv_rotate_fresh_encode() is the advance29
//      rotation at index 3 (camera_fresh_rerender,
//      the last of the four classes: synthetic_static
//      / camera_motion / beach_v17 /
//      camera_fresh_rerender, closing the rotation).
//      The fresh class pins tight_2p5m (bitrate
//      2500000, maxrate 2800000, bufsize 560000): the
//      VBV bound 3360000 exceeds the 3000000 window
//      cap, so guarantees_window_cap=false, written
//      out explicitly and dual-checked against both
//      the bound and the dry category summary
//      (advance29); a guarantees=true claim or any
//      other profile refuses by name. Frame source
//      disclosure has exactly two honest modes and
//      they may not be mixed: fresh mode
//      (fresh_per_frame_rerender=true) requires the
//      fresh_per_frame_rerender token, a synthetic
//      scene disclosure, no not_fresh token and no
//      derived claim, plus measured frame complexity
//      (mean/peak/min over frames-1 pairs, the
//      advance26 statistic; the advance26 measured
//      reference mean=3.3811 peak=4.2077
//      window=2677960 PSNR=37.87 rides every line as
//      reference only, never as this run's numbers);
//      derived mode (fresh=false) requires
//      derived/synthetic plus the explicit
//      not_fresh_per_frame_rerender token -- derived
//      frames never pose as a fresh re-render.
//      real_encode is explicit as in advance29-31
//      (true requires ffmpeg+libx264, false requires
//      observation_replay; the demo runs the real
//      ffmpeg encode over frames it re-renders per
//      frame from a disclosed synthetic CPU scene,
//      the unit test replays the advance26 measured
//      observation and says so). held = measured
//      worst sliding-1s window <= cap && PSNR >=
//      floor; a measured miss is a held=false
//      verdict, not a refusal. Legacy red 3031632
//      stays retained held=false on every result,
//      refusals included. Hardware encode / real
//      GPU NOT_VERIFIED.
//
//  M10+: multi-localized audit x index cross-check --
//      cross_check_av_offset_svg_batch_multi_
//      localized_audit_index() connects the advance31
//      multi-localized audit JSON to the advance28/29
//      audit-x-index cross-check: it parses BOTH
//      artifacts (advance31 audit JSON, schema
//      wf.m10.svg_batch_tamper_audit_multi.v1, and the
//      batch export index JSON, strict parser, exact
//      key sets) and cross-checks them document by
//      document against the export entries (identity,
//      hash, bytes, peak vs entry vs label tail,
//      match-flag consistency, exactly the two
//      localized rows mismatched with tamper offsets
//      inside their documents, every neighbour
//      matching, counts, stages, tamper_error,
//      verify_hash format, artifact hash drift last).
//      The chain overload renders the advance31 audit
//      from a two-tamper chain and cross-checks it
//      against that chain's own export index (full
//      chain). Any forged or inconsistent field
//      refuses by name naming document + field, with
//      no rows and no lines (no half-finished
//      cross-check). Pure data; real vsync / GPU /
//      audio NOT_VERIFIED.
//
//  AICL+: merged sequence + detail prune events --
//      build_aicl_nav_detail_merged_prune_sequence()
//      runs the advance31 nav+detail merged sequence
//      and names every expanded-detail transition
//      between consecutive steps: an expansion that
//      disappears on a poll step is an
//      ENTER_TOGGLE_PRUNED:<id>:reason=row_healed|
//      row_removed:via=poll event (the reason is
//      verified against that step's rows -- a prune
//      claim for a still-broken row refuses), one
//      that disappears on Enter is an
//      ENTER_COLLAPSE:<id> event (exactly the focused
//      row), one that appears on Enter is
//      ENTER_EXPAND:<id>; any other appear/vanish
//      (arrow keys, refused steps, initial step)
//      refuses by name as unnamed. The caller
//      supplies the expected event list per step and
//      it must equal the derived list exactly; where
//      the step carries an advance27 expansion diff,
//      its pruned/collapsed/added sets must agree
//      too. The sequence must contain at least one
//      poll prune and end with no expansion left
//      (healed-pruned). All-or-nothing: no partial
//      steps/text on refusal. The demo drives it from
//      real .aicl files (expand -> Enter collapse ->
//      re-expand -> heal poll prune). AiPolicy is
//      never widened, A3 online channel still
//      unauthorized (a3_online_authorized=false,
//      asserted offline in the demo), not done, no
//      GUI.
//
//  M11+: hash-chain console verify rows --
//      render_import_batch_hash_chain_console()
//      renders the advance31 five-segment
//      deterministic hash chain as fixed-width
//      console verify rows (one row per segment:
//      index, segment name, prev hash, segment hash,
//      OK link verdict, payload size + payload
//      snippet; every line exactly cfg.width) after
//      re-verifying the linkage segment by segment
//      (advance31 verify). A tampered payload /
//      prev-hash / segment hash / order / count /
//      final hash refuses by name naming the segment
//      with no text and no rows; a nonzero formal
//      count or an out-of-range width refuses by
//      name too. The chain overload takes the
//      advance31 progress-stream hash chain directly
//      (the demo produces it with the real
//      std::thread pool at workers={1,4}, twice, and
//      asserts the console text is identical across
//      rounds). formal_assets_present=0 rides the
//      header and footer rows. Pure text over caller
//      segments; real GPU NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance31.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Rotating spot-check encode, camera_fresh_rerender
// class, tight_2p5m pinned, guarantees=false.
inline constexpr std::int64_t kVbvRotateFreshBitrateBps =
    2'500'000;
inline constexpr std::int64_t kVbvRotateFreshMaxrateBps =
    2'800'000;
inline constexpr std::int64_t kVbvRotateFreshBufsizeBits =
    560'000;
// maxrate + bufsize = 3360000 > 3000000 cap.
inline constexpr std::int64_t kVbvRotateFreshBoundBps =
    kVbvRotateFreshMaxrateBps + kVbvRotateFreshBufsizeBits;
inline constexpr const char* kVbvRotateFreshProfile =
    "tight_2p5m";
inline constexpr const char* kVbvRotateFreshNotFreshToken =
    "not_fresh_per_frame_rerender";

struct VbvRotateFreshEncodeInput {
  VbvRotateEncodeObservation obs;
  // Structured frame-source claim, exactly one mode:
  // true = fresh per-frame re-render (disclosed
  // synthetic scene, complexity measured); false =
  // derived frames carrying the not_fresh token.
  bool fresh_per_frame_rerender = false;
  // Measured frame complexity over complexity_pairs
  // consecutive frame pairs (mean|frame diff|+0.01,
  // the advance26 statistic). Mandatory in fresh
  // mode (pairs == frames-1); in derived mode either
  // all-zero (not measured, disclosed as such) or a
  // valid measured set.
  double complexity_mean = 0.0;
  double complexity_peak = 0.0;
  double complexity_min = 0.0;
  std::int64_t complexity_pairs = 0;
};

struct VbvRotateFreshEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 3
  std::string profile_name = kVbvRotateFreshProfile;
  bool real_encode = false;
  bool fresh_per_frame_rerender = false;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always false: bound 3360000 > cap 3000000.
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotateFreshBoundBps;
  std::int64_t window_cap_bps = kVbvRotateWindowCapBps;
  double complexity_mean = 0.0;
  double complexity_peak = 0.0;
  double complexity_min = 0.0;
  std::int64_t complexity_pairs = 0;
  bool complexity_measured = false;
  // Legacy red record, retained on every result.
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Dry batch + camera_fresh_rerender spot-check
// observation at tight_2p5m. Profile/guarantees/
// disclosure shape refuses by name here; everything
// else (dry batch, category, encoder honesty,
// guarantees dual check against bound AND dry
// summary, held verdict) is the advance29 layer at
// rotation index 3, wrapped by name.
inline VbvRotateFreshEncode run_vbv_rotate_fresh_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotateFreshEncodeInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  const VbvRotateEncodeObservation& obs = in.obs;
  VbvRotateFreshEncode out;
  out.real_encode = obs.real_encode;
  out.fresh_per_frame_rerender =
      in.fresh_per_frame_rerender;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.rotate = VbvDryBatchRotateEncode{};
    out.held = false;
    out.window_within_cap = false;
    out.psnr_above_floor = false;
    out.guarantees_window_cap = false;
    out.complexity_mean = 0.0;
    out.complexity_peak = 0.0;
    out.complexity_min = 0.0;
    out.complexity_pairs = 0;
    out.complexity_measured = false;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "M9_ROTATE_FRESH_ENCODE_";
  if (vbv_rotate_category(3) != kVbvFreshCameraCategory)
    return refuse(prefix + "ROTATION_DRIFT:index=3:selected=" +
                  vbv_rotate_category(3) +
                  ":expected=camera_fresh_rerender");
  if (obs.category != kVbvFreshCameraCategory)
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=3:selected="
                           "camera_fresh_rerender"
                           ":observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotateFreshBitrateBps ||
      obs.maxrate_bps != kVbvRotateFreshMaxrateBps ||
      obs.bufsize_bits != kVbvRotateFreshBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotateFreshProfile) +
                  ":bitrate_bps=" +
                  std::to_string(obs.bitrate_bps) +
                  ":maxrate_bps=" +
                  std::to_string(obs.maxrate_bps) +
                  ":bufsize_bits=" +
                  std::to_string(obs.bufsize_bits) +
                  ":window_cap_bps=" +
                  std::to_string(obs.window_cap_bps) +
                  ":expected=2500000/2800000/560000/3000000");
  if (obs.guarantees_window_cap)
    return refuse(prefix + "GUARANTEES_MUST_BE_FALSE:"
                           "category=camera_fresh_rerender"
                           ":profile=tight_2p5m"
                           ":vbv_bound_bps=3360000"
                           ":window_cap_bps=3000000"
                           ":bound_exceeds_cap=true"
                           ":guarantees_window_cap=false");
  // Frame disclosure, exactly one honest mode.
  const std::string& src = obs.frame_source;
  const bool has_not_fresh =
      src.find(kVbvRotateFreshNotFreshToken) !=
      std::string::npos;
  if (in.fresh_per_frame_rerender) {
    if (has_not_fresh)
      return refuse(prefix + "FRAME_SOURCE_MODE_CONFLICT:"
                             "fresh_per_frame_rerender=true"
                             ":frame_source=" +
                    src + ":carries not_fresh token");
    if (src.find("fresh_per_frame_rerender") ==
        std::string::npos)
      return refuse(prefix + "FRAME_SOURCE_FRESH_UNDISCLOSED:"
                             "frame_source=" +
                    src +
                    ":fresh mode must carry the "
                    "fresh_per_frame_rerender token");
    // A derived claim contradicts fresh mode; the
    // explicit not_derived disclosure does not.
    if (src.find("derived") != std::string::npos &&
        src.find("not_derived") == std::string::npos)
      return refuse(prefix + "FRAME_SOURCE_DERIVED_CONFLICT:"
                             "fresh_per_frame_rerender=true"
                             ":frame_source=" +
                    src);
    if (src.find("synthetic") == std::string::npos)
      return refuse(prefix + "FRAME_SOURCE_UNDISCLOSED:"
                             "frame_source=" +
                    src +
                    ":fresh mode must disclose the "
                    "synthetic scene (advance29 layer)");
  } else {
    if (!has_not_fresh) {
      // A fresh claim without the structured flag, or
      // no disclosure at all: both refuse by name.
      if (src.find("fresh_per_frame_rerender") !=
          std::string::npos)
        return refuse(prefix + "FRAME_SOURCE_FRESH_CLAIM:"
                               "fresh_per_frame_rerender="
                               "false:frame_source=" +
                      src +
                      ":derived frames never pose as a "
                      "fresh re-render");
      return refuse(prefix + "FRAME_SOURCE_UNDISCLOSED:"
                             "frame_source=" +
                    src +
                    ":derived mode must carry "
                    "derived/synthetic and " +
                    kVbvRotateFreshNotFreshToken);
    }
  }
  // Complexity shape (advance26 statistic).
  const bool any_complexity = in.complexity_pairs != 0 ||
                              in.complexity_mean != 0.0 ||
                              in.complexity_peak != 0.0 ||
                              in.complexity_min != 0.0;
  if (in.fresh_per_frame_rerender && !any_complexity)
    return refuse(prefix + "COMPLEXITY_MISSING:fresh mode "
                           "must measure frame complexity "
                           "(mean/peak/min, pairs=frames-1)");
  if (any_complexity) {
    if (!std::isfinite(in.complexity_mean) ||
        !std::isfinite(in.complexity_peak) ||
        !std::isfinite(in.complexity_min) ||
        in.complexity_pairs != obs.frames - 1 ||
        in.complexity_min < 0.009 ||
        in.complexity_mean < in.complexity_min ||
        in.complexity_peak < in.complexity_mean ||
        in.complexity_peak > 255.0)
      return refuse(prefix + "COMPLEXITY_SHAPE_INVALID:mean=" +
                    fmt_fixed(in.complexity_mean, 4) +
                    ":peak=" +
                    fmt_fixed(in.complexity_peak, 4) +
                    ":min=" +
                    fmt_fixed(in.complexity_min, 4) +
                    ":pairs=" +
                    std::to_string(in.complexity_pairs) +
                    ":frames=" + std::to_string(obs.frames) +
                    ":expected=pairs=frames-1,"
                    "0.009<=min<=mean<=peak<=255");
  }

  VbvDryBatchRotateEncode rotate =
      run_vbv_dry_batch_rotate_encode(dry_inputs, 3, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != kVbvFreshCameraCategory ||
      rotate.rotation_index != 3 ||
      rotate.vbv_bound_bps != kVbvRotateFreshBoundBps ||
      rotate.guarantees_window_cap ||
      rotate.legacy_failure_window_bps != 3'031'632 ||
      rotate.legacy_held || !rotate.legacy_retained)
    return refuse(prefix + "ROTATE_SHAPE:selected=" +
                  rotate.selected_category +
                  ":vbv_bound_bps=" +
                  std::to_string(rotate.vbv_bound_bps) +
                  ":guarantees_window_cap=" +
                  bool_name(rotate.guarantees_window_cap) +
                  ":expected=camera_fresh_rerender/"
                  "3360000/false");

  out.held = rotate.held;
  out.window_within_cap = rotate.window_within_cap;
  out.psnr_above_floor = rotate.psnr_above_floor;
  out.guarantees_window_cap = false;
  out.complexity_mean = in.complexity_mean;
  out.complexity_peak = in.complexity_peak;
  out.complexity_min = in.complexity_min;
  out.complexity_pairs = in.complexity_pairs;
  out.complexity_measured = any_complexity;
  out.lines = rotate.lines;
  out.rotate = std::move(rotate);
  out.lines.push_back(
      "M9_ROTATE_FRESH_ENCODE rotation_index=3"
      " selected_category=camera_fresh_rerender"
      " profile=tight_2p5m frame_source=" +
      obs.frame_source + " fresh_per_frame_rerender=" +
      bool_name(in.fresh_per_frame_rerender) +
      " real_encode=" + bool_name(obs.real_encode) +
      " encoder=" + obs.encoder +
      " bitrate_bps=2500000 maxrate_bps=2800000"
      " bufsize_bits=560000 vbv_bound_bps=3360000"
      " window_cap_bps=3000000 bound_exceeds_cap=true"
      " guarantees_window_cap=false"
      " measured_window_bps=" +
      std::to_string(obs.measured_window_bps) +
      " window_within_cap=" +
      bool_name(out.window_within_cap) +
      " measured_psnr_db=" +
      fmt_fixed(obs.measured_psnr_db, 2) +
      " psnr_floor_db=" + fmt_fixed(obs.psnr_floor_db, 2) +
      " psnr_above_floor=" +
      bool_name(out.psnr_above_floor) +
      " measured_avg_bps=" +
      std::to_string(obs.measured_avg_bps) +
      " frames=" + std::to_string(obs.frames) + " size=" +
      std::to_string(obs.width) + "x" +
      std::to_string(obs.height) +
      " fps=" + std::to_string(obs.fps) +
      " complexity_measured=" +
      bool_name(out.complexity_measured) +
      " complexity_mean=" + fmt_fixed(in.complexity_mean, 4) +
      " complexity_peak=" + fmt_fixed(in.complexity_peak, 4) +
      " complexity_min=" + fmt_fixed(in.complexity_min, 4) +
      " complexity_pairs=" +
      std::to_string(in.complexity_pairs) +
      " reference_advance26_mean=" +
      fmt_fixed(kVbvFreshComplexityMean, 4) +
      " reference_advance26_peak=" +
      fmt_fixed(kVbvFreshComplexityPeak, 4) +
      " reference_advance26_window_bps=" +
      std::to_string(kVbvFreshWindowBps) +
      " reference_advance26_psnr_db=" +
      fmt_fixed(kVbvFreshPsnrDb, 2) +
      " held=" + bool_name(out.held) +
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.rotate.hash);
  h = hash_str(h, out.profile_name);
  h = hash_mix(h, out.held ? 1u : 2u);
  h = hash_mix(h, 3u);  // guarantees_window_cap=false
  h = hash_mix(h, in.fresh_per_frame_rerender ? 4u : 5u);
  h = hash_double_milli(h, in.complexity_mean);
  h = hash_double_milli(h, in.complexity_peak);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Multi-localized audit JSON x batch index cross-check.
struct AvOffsetSvgBatchMultiLocalizedCrossCheckRow {
  std::string id;
  std::string file_name;
  std::int64_t index_position = -1;
  std::uint64_t hash = 0;  // audit expected == index ==
                           // entry, cross-checked
  std::int64_t bytes = 0;  // audit expected == index ==
                           // entry, cross-checked
  double peak_ms = 0.0;    // index == entry (3dp) ==
                           // label tail (2dp)
  double peak_t_s = 0.0;
  std::int64_t peak_bucket_index = -1;  // index == entry
  bool audit_match = false;  // audit row match flag
  bool localized = false;
  std::int64_t tamper_offset = -1;  // localized rows only
};

struct AvOffsetSvgBatchMultiLocalizedCrossCheck {
  std::string error;  // "" when both artifacts agree
  std::vector<AvOffsetSvgBatchMultiLocalizedCrossCheckRow>
      rows;  // empty on refusal, never partial
  std::int64_t document_count = 0;
  std::int64_t hash_checked = 0;
  std::int64_t peak_checked = 0;
  std::int64_t mismatched = 0;   // 2 on success
  std::int64_t unaffected = 0;   // documents - 2
  std::vector<std::string> localized_ids;  // index order
  std::vector<std::int64_t> localized_index_positions;
  std::vector<std::int64_t> tamper_offsets;
  std::int64_t total_bytes = 0;
  std::uint64_t verify_hash = 0;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Cross-check one advance31 multi-localized audit
// JSON against the batch export index
// (exported.index_json) and the export entries,
// document by document. Any inconsistency refuses
// by name naming document + field + both values,
// rows/lines empty (no half-finished cross-check).
inline AvOffsetSvgBatchMultiLocalizedCrossCheck
cross_check_av_offset_svg_batch_multi_localized_audit_index(
    const AvOffsetSvgBatchTwoTamperAuditJson& audit,
    const AvOffsetSvgBatchExport& exported) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  using advance23_detail::JsonValue;
  AvOffsetSvgBatchMultiLocalizedCrossCheck out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.rows.clear();
    out.document_count = 0;
    out.hash_checked = 0;
    out.peak_checked = 0;
    out.mismatched = 0;
    out.unaffected = 0;
    out.localized_ids.clear();
    out.localized_index_positions.clear();
    out.tamper_offsets.clear();
    out.total_bytes = 0;
    out.verify_hash = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_MULTI_LOCALIZED_CROSS_CHECK_";
  if (!audit.ok())
    return refuse(prefix + "AUDIT_REFUSED:" + audit.error);
  if (!exported.ok())
    return refuse(prefix + "EXPORT_REFUSED:" +
                  exported.error);
  if (audit.json.empty() || exported.index_json.empty())
    return refuse(prefix + "ARTIFACT_EMPTY:audit_bytes=" +
                  std::to_string(audit.json.size()) +
                  ":index_bytes=" +
                  std::to_string(exported.index_json.size()));
  if (audit.json.size() > kAvOffsetSvgBatchIndexMaxBytes ||
      exported.index_json.size() >
          kAvOffsetSvgBatchIndexMaxBytes)
    return refuse(prefix + "ARTIFACT_TOO_LARGE:audit_bytes=" +
                  std::to_string(audit.json.size()) +
                  ":index_bytes=" +
                  std::to_string(exported.index_json.size()) +
                  ":max=" +
                  std::to_string(
                      kAvOffsetSvgBatchIndexMaxBytes));

  JsonValue audit_root;
  {
    advance23_detail::JsonParser parser(audit.json);
    if (!parser.parse(audit_root))
      return refuse(prefix + "AUDIT_JSON_INVALID:" +
                    parser.error);
  }
  JsonValue index_root;
  {
    advance23_detail::JsonParser parser(
        exported.index_json);
    if (!parser.parse(index_root))
      return refuse(prefix + "INDEX_JSON_INVALID:" +
                    parser.error);
  }
  auto exact_keys = [&prefix](const JsonValue& object,
                              const std::vector<const char*>&
                                  keys,
                              const char* where)
      -> std::string {
    if (object.type != JsonValue::Type::Object)
      return prefix + "NOT_OBJECT:" + where;
    const std::string err =
        advance23_detail::exact_keys_error(object, keys);
    if (!err.empty()) return prefix + err + ":" + where;
    return "";
  };
  std::string err = exact_keys(
      audit_root,
      {"schema", "document_count", "localized_count",
       "localized", "mismatched", "unaffected",
       "tamper_error", "stages", "audit", "verify_hash",
       "peak_bucket_index_rederived", "real_gpu"},
      "audit");
  if (!err.empty()) return refuse(err);
  err = exact_keys(index_root,
                   {"schema", "document_count", "total_bytes",
                    "documents", "real_gpu"},
                   "index");
  if (!err.empty()) return refuse(err);

  auto get_string = [](const JsonValue& object,
                       const char* key, std::string& value) {
    const JsonValue* v = object.find(key);
    if (v == nullptr || v->type != JsonValue::Type::String)
      return false;
    value = v->str;
    return true;
  };
  auto get_int = [](const JsonValue& object, const char* key,
                    std::int64_t& value) {
    const JsonValue* v = object.find(key);
    return v != nullptr && v->is_integer(value);
  };
  auto parse_hex64 = [](const std::string& text,
                        std::uint64_t& value) {
    if (text.size() != 16) return false;
    value = 0;
    for (const char ch : text) {
      value <<= 4;
      if (ch >= '0' && ch <= '9')
        value |= static_cast<std::uint64_t>(ch - '0');
      else if (ch >= 'a' && ch <= 'f')
        value |= static_cast<std::uint64_t>(ch - 'a' + 10);
      else
        return false;
    }
    return true;
  };

  std::string audit_schema;
  std::string index_schema;
  std::string audit_gpu;
  std::string index_gpu;
  if (!get_string(audit_root, "schema", audit_schema) ||
      audit_schema != kAvOffsetSvgBatchTwoTamperAuditSchema)
    return refuse(prefix + "AUDIT_SCHEMA_UNEXPECTED:schema=" +
                  audit_schema + ":expected=" +
                  kAvOffsetSvgBatchTwoTamperAuditSchema);
  if (!get_string(index_root, "schema", index_schema) ||
      index_schema != kAvOffsetSvgBatchIndexSchema)
    return refuse(prefix + "INDEX_SCHEMA_UNEXPECTED:schema=" +
                  index_schema + ":expected=" +
                  kAvOffsetSvgBatchIndexSchema);
  if (!get_string(audit_root, "real_gpu", audit_gpu) ||
      audit_gpu != "NOT_VERIFIED" ||
      !get_string(index_root, "real_gpu", index_gpu) ||
      index_gpu != "NOT_VERIFIED")
    return refuse(prefix + "REAL_GPU_CLAIM:audit=" + audit_gpu +
                  ":index=" + index_gpu +
                  ":expected=NOT_VERIFIED");
  const JsonValue* rederived =
      audit_root.find("peak_bucket_index_rederived");
  if (rederived == nullptr ||
      rederived->type != JsonValue::Type::Bool ||
      rederived->boolean)
    return refuse(prefix +
                  "PEAK_REDERIVED_CLAIM:expected=false");

  std::int64_t audit_count = -1;
  std::int64_t index_count = -1;
  std::int64_t index_total_bytes = -1;
  std::int64_t localized_count = -1;
  std::int64_t audit_mismatched = -1;
  std::int64_t audit_unaffected = -1;
  if (!get_int(audit_root, "document_count", audit_count) ||
      !get_int(index_root, "document_count", index_count) ||
      !get_int(index_root, "total_bytes",
               index_total_bytes) ||
      !get_int(audit_root, "localized_count",
               localized_count) ||
      !get_int(audit_root, "mismatched", audit_mismatched) ||
      !get_int(audit_root, "unaffected", audit_unaffected))
    return refuse(prefix + "COUNT_FIELD_INVALID");
  const JsonValue& audit_rows = *audit_root.find("audit");
  const JsonValue& index_docs = *index_root.find("documents");
  const JsonValue& localized_arr =
      *audit_root.find("localized");
  if (audit_rows.type != JsonValue::Type::Array ||
      index_docs.type != JsonValue::Type::Array ||
      localized_arr.type != JsonValue::Type::Array)
    return refuse(prefix + "ROWS_NOT_ARRAY");
  const std::int64_t documents =
      static_cast<std::int64_t>(audit_rows.items.size());
  if (documents < 3 || audit_count != documents ||
      index_count != documents ||
      static_cast<std::int64_t>(index_docs.items.size()) !=
          documents ||
      static_cast<std::int64_t>(exported.entries.size()) !=
          documents ||
      audit.document_count != documents)
    return refuse(prefix + "DOCUMENT_COUNT_MISMATCH:audit_json=" +
                  std::to_string(audit_count) +
                  ":audit_rows=" + std::to_string(documents) +
                  ":index_json=" +
                  std::to_string(index_count) +
                  ":index_documents=" +
                  std::to_string(index_docs.items.size()) +
                  ":export_entries=" +
                  std::to_string(exported.entries.size()) +
                  ":audit_struct=" +
                  std::to_string(audit.document_count));
  if (localized_count != 2 ||
      localized_arr.items.size() != 2 ||
      audit.localized.size() != 2 ||
      audit_mismatched != 2 ||
      audit_unaffected != documents - 2 ||
      audit.mismatched != audit_mismatched ||
      audit.unaffected != audit_unaffected)
    return refuse(prefix + "MISMATCH_COUNT_MISMATCH:audit_json_"
                           "localized_count=" +
                  std::to_string(localized_count) +
                  ":localized_entries=" +
                  std::to_string(localized_arr.items.size()) +
                  ":mismatched=" +
                  std::to_string(audit_mismatched) +
                  ":unaffected=" +
                  std::to_string(audit_unaffected) +
                  ":documents=" + std::to_string(documents) +
                  ":expected=localized2/mismatched2");

  // Localized entries (JSON) vs audit struct, index
  // order, strictly increasing positions.
  struct LocalizedClaim {
    std::string id;
    std::string file;
    std::string path;
    std::int64_t pos = -1;
    std::int64_t offset = -1;
  };
  std::vector<LocalizedClaim> claims;
  for (std::size_t k = 0; k < 2; ++k) {
    const JsonValue& entry = localized_arr.items[k];
    err = exact_keys(entry,
                     {"id", "file", "path", "index_position",
                      "tamper_offset"},
                     "audit.localized[]");
    if (!err.empty())
      return refuse(err + ":slot=" + std::to_string(k));
    LocalizedClaim claim;
    if (!get_string(entry, "id", claim.id) ||
        !get_string(entry, "file", claim.file) ||
        !get_string(entry, "path", claim.path) ||
        !get_int(entry, "index_position", claim.pos) ||
        !get_int(entry, "tamper_offset", claim.offset))
      return refuse(prefix + "LOCALIZED_FIELD_INVALID:slot=" +
                    std::to_string(k));
    const AvOffsetSvgBatchLocalizedEntry& s =
        audit.localized[k];
    if (claim.id != s.id || claim.file != s.file ||
        claim.path != s.path ||
        claim.pos != s.index_position ||
        claim.offset != s.tamper_offset || claim.pos < 0 ||
        claim.pos >= documents)
      return refuse(prefix + "LOCALIZED_MISMATCH:slot=" +
                    std::to_string(k) + ":json_id=" + claim.id +
                    ":struct_id=" + s.id +
                    ":json_index_position=" +
                    std::to_string(claim.pos) +
                    ":struct_index_position=" +
                    std::to_string(s.index_position) +
                    ":json_tamper_offset=" +
                    std::to_string(claim.offset) +
                    ":struct_tamper_offset=" +
                    std::to_string(s.tamper_offset));
    claims.push_back(claim);
  }
  if (claims[0].id.empty() || claims[0].id == claims[1].id ||
      claims[1].pos <= claims[0].pos)
    return refuse(prefix + "LOCALIZED_ORDER_INVALID:ids=" +
                  claims[0].id + "," + claims[1].id +
                  ":positions=" +
                  std::to_string(claims[0].pos) + "," +
                  std::to_string(claims[1].pos) +
                  ":expected=distinct_ids_strictly_"
                  "increasing_positions");
  std::string tamper_error;
  const std::string want_tamper =
      "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:" + claims[0].id;
  if (!get_string(audit_root, "tamper_error", tamper_error) ||
      tamper_error.rfind(want_tamper, 0) != 0)
    return refuse(prefix + "TAMPER_ERROR_UNEXPECTED:expected=" +
                  want_tamper + ":actual=" + tamper_error);
  const JsonValue& stages = *audit_root.find("stages");
  const std::vector<std::string> want_stages = {
      "export",       "index",
      "verify_clean", "document_tamper_x2",
      "verify_refused", "tamper_localized_x2",
      "document_restore_x2", "verify_restored",
      "reverify"};
  bool stages_ok =
      stages.type == JsonValue::Type::Array &&
      stages.items.size() == want_stages.size();
  for (std::size_t i = 0; stages_ok && i < want_stages.size();
       ++i)
    stages_ok = stages.items[i].type ==
                    JsonValue::Type::String &&
                stages.items[i].str == want_stages[i];
  if (!stages_ok)
    return refuse(prefix + "STAGES_UNEXPECTED");
  std::string verify_hash_text;
  std::uint64_t verify_hash = 0;
  if (!get_string(audit_root, "verify_hash",
                  verify_hash_text) ||
      !parse_hex64(verify_hash_text, verify_hash))
    return refuse(prefix + "VERIFY_HASH_FORMAT:verify_hash=" +
                  verify_hash_text);

  std::vector<AvOffsetSvgBatchMultiLocalizedCrossCheckRow>
      rows;
  std::int64_t sum_bytes = 0;
  std::int64_t mismatched_seen = 0;
  std::set<std::string> ids;
  for (std::int64_t i = 0; i < documents; ++i) {
    const JsonValue& a =
        audit_rows.items[static_cast<std::size_t>(i)];
    const JsonValue& d =
        index_docs.items[static_cast<std::size_t>(i)];
    const AvOffsetSvgBatchEntry& e =
        exported.entries[static_cast<std::size_t>(i)];
    const std::string at =
        ":index=" + std::to_string(i) + ":id=" + e.id;
    err = exact_keys(a,
                     {"id", "file", "path", "index_position",
                      "match", "expected_hash", "actual_hash",
                      "expected_bytes", "actual_bytes"},
                     "audit.audit[]");
    if (!err.empty()) return refuse(err + at);
    err = exact_keys(d,
                     {"id", "file", "bytes", "hash", "peak_ms",
                      "peak_t_s", "peak_bucket_index",
                      "label"},
                     "index.documents[]");
    if (!err.empty()) return refuse(err + at);

    std::string a_id, a_file, a_path, a_expected_hash_text,
        a_actual_hash_text;
    std::string d_id, d_file, d_hash_text, d_label;
    std::int64_t a_pos = -1, a_expected_bytes = -1,
                 a_actual_bytes = -1;
    std::int64_t d_bytes = -1, d_bucket = -1;
    const JsonValue* a_match = a.find("match");
    const JsonValue* d_peak_ms = d.find("peak_ms");
    const JsonValue* d_peak_t = d.find("peak_t_s");
    if (!get_string(a, "id", a_id) ||
        !get_string(a, "file", a_file) ||
        !get_string(a, "path", a_path) ||
        !get_string(a, "expected_hash",
                    a_expected_hash_text) ||
        !get_string(a, "actual_hash", a_actual_hash_text) ||
        !get_int(a, "index_position", a_pos) ||
        !get_int(a, "expected_bytes", a_expected_bytes) ||
        !get_int(a, "actual_bytes", a_actual_bytes) ||
        a_match == nullptr ||
        a_match->type != JsonValue::Type::Bool ||
        !get_string(d, "id", d_id) ||
        !get_string(d, "file", d_file) ||
        !get_string(d, "hash", d_hash_text) ||
        !get_string(d, "label", d_label) ||
        !get_int(d, "bytes", d_bytes) ||
        !get_int(d, "peak_bucket_index", d_bucket) ||
        d_peak_ms == nullptr ||
        d_peak_ms->type != JsonValue::Type::Number ||
        d_peak_t == nullptr ||
        d_peak_t->type != JsonValue::Type::Number)
      return refuse(prefix + "ROW_FIELD_INVALID" + at);
    if (!ids.insert(a_id).second)
      return refuse(prefix + "ID_DUPLICATE" + at);
    if (a_id != d_id || a_id != e.id || a_file != d_file ||
        a_file != e.file_name || a_pos != i)
      return refuse(prefix + "IDENTITY_MISMATCH" + at +
                    ":audit_id=" + a_id + ":index_id=" + d_id +
                    ":audit_file=" + a_file +
                    ":index_file=" + d_file +
                    ":entry_file=" + e.file_name +
                    ":audit_index_position=" +
                    std::to_string(a_pos));
    if (a_path.empty() ||
        advance22_detail::has_control_char(a_path) ||
        a_path.size() < a_file.size() ||
        a_path.compare(a_path.size() - a_file.size(),
                       a_file.size(), a_file) != 0)
      return refuse(prefix + "AUDIT_PATH_MISMATCH" + at +
                    ":path=" + a_path + ":file=" + a_file);

    std::uint64_t a_expected_hash = 0, a_actual_hash = 0,
                  d_hash = 0;
    if (!parse_hex64(a_expected_hash_text, a_expected_hash) ||
        !parse_hex64(a_actual_hash_text, a_actual_hash) ||
        !parse_hex64(d_hash_text, d_hash))
      return refuse(prefix + "HASH_FORMAT_INVALID" + at +
                    ":audit_expected=" + a_expected_hash_text +
                    ":index=" + d_hash_text);
    if (a_expected_hash != d_hash || d_hash != e.hash)
      return refuse(prefix + "HASH_MISMATCH" + at +
                    ":audit_expected_hash=" +
                    a_expected_hash_text +
                    ":index_hash=" + d_hash_text +
                    ":entry_hash=" +
                    advance21_detail::hex64(e.hash));
    if (a_expected_bytes != d_bytes || d_bytes != e.bytes ||
        d_bytes <= 0 || a_actual_bytes <= 0)
      return refuse(prefix + "BYTES_MISMATCH" + at +
                    ":audit_expected_bytes=" +
                    std::to_string(a_expected_bytes) +
                    ":index_bytes=" + std::to_string(d_bytes) +
                    ":entry_bytes=" + std::to_string(e.bytes) +
                    ":audit_actual_bytes=" +
                    std::to_string(a_actual_bytes));
    const bool match_consistent =
        a_match->boolean ==
        (a_actual_hash == a_expected_hash &&
         a_actual_bytes == a_expected_bytes);
    if (!match_consistent)
      return refuse(prefix + "AUDIT_MATCH_FLAG_INCONSISTENT" +
                    at + ":match=" +
                    bool_name(a_match->boolean) +
                    ":actual_hash=" + a_actual_hash_text +
                    ":expected_hash=" + a_expected_hash_text);
    const LocalizedClaim* claim = nullptr;
    for (const LocalizedClaim& c : claims)
      if (c.pos == i) claim = &c;
    const bool is_localized = claim != nullptr;
    if (is_localized &&
        (a_id != claim->id || a_file != claim->file ||
         a_path != claim->path || a_match->boolean ||
         a_actual_hash == a_expected_hash))
      return refuse(prefix + "LOCALIZED_ROW_MISMATCH" + at +
                    ":localized_id=" + claim->id +
                    ":match=" + bool_name(a_match->boolean));
    if (is_localized &&
        (claim->offset < 0 ||
         claim->offset >= a_expected_bytes))
      return refuse(prefix + "TAMPER_OFFSET_INVALID" + at +
                    ":tamper_offset=" +
                    std::to_string(claim->offset) +
                    ":expected_bytes=" +
                    std::to_string(a_expected_bytes));
    if (!is_localized && !a_match->boolean)
      return refuse(prefix + "NEIGHBOUR_MISMATCHED" + at +
                    ":localized=" + claims[0].id + "," +
                    claims[1].id);
    if (!a_match->boolean) ++mismatched_seen;

    // Peak: index vs entry vs label tail. The audit
    // JSON has no peak field; nothing is re-derived
    // from the SVG here.
    const double peak_ms = d_peak_ms->number;
    const double peak_t_s = d_peak_t->number;
    if (!std::isfinite(peak_ms) || !std::isfinite(peak_t_s) ||
        !std::isfinite(e.peak_ms) ||
        !std::isfinite(e.peak_t_s) || d_bucket < 0)
      return refuse(prefix + "PEAK_INVALID" + at +
                    ":index_peak_ms=" + fmt_fixed(peak_ms, 3) +
                    ":index_peak_t_s=" +
                    fmt_fixed(peak_t_s, 3) +
                    ":peak_bucket_index=" +
                    std::to_string(d_bucket));
    if (d_bucket != e.peak_bucket_index)
      return refuse(prefix + "PEAK_BUCKET_MISMATCH" + at +
                    ":index_peak_bucket_index=" +
                    std::to_string(d_bucket) +
                    ":entry_peak_bucket_index=" +
                    std::to_string(e.peak_bucket_index));
    if (std::abs(peak_ms - e.peak_ms) > 0.0006 ||
        std::abs(peak_t_s - e.peak_t_s) > 0.0006)
      return refuse(prefix + "PEAK_MISMATCH" + at +
                    ":index_peak_ms=" + fmt_fixed(peak_ms, 3) +
                    ":entry_peak_ms=" +
                    fmt_fixed(e.peak_ms, 3) +
                    ":index_peak_t_s=" +
                    fmt_fixed(peak_t_s, 3) +
                    ":entry_peak_t_s=" +
                    fmt_fixed(e.peak_t_s, 3));
    if (d_label != e.label || d_label.empty() ||
        advance22_detail::has_control_char(d_label))
      return refuse(prefix + "LABEL_MISMATCH" + at +
                    ":index_label=\"" + d_label +
                    "\":entry_label=\"" + e.label + "\"");
    double label_peak_ms = 0.0, label_peak_t_s = 0.0;
    if (!advance23_detail::parse_peak_label(
            d_label, label_peak_ms, label_peak_t_s))
      return refuse(prefix + "PEAK_LABEL_UNPARSEABLE" + at +
                    ":label=\"" + d_label + "\"");
    if (std::abs(label_peak_ms - peak_ms) > 0.0051 ||
        std::abs(label_peak_t_s - peak_t_s) > 0.0051)
      return refuse(prefix + "PEAK_LABEL_MISMATCH" + at +
                    ":index_peak_ms=" + fmt_fixed(peak_ms, 3) +
                    ":label_peak_ms=" +
                    fmt_fixed(label_peak_ms, 2) +
                    ":index_peak_t_s=" +
                    fmt_fixed(peak_t_s, 3) +
                    ":label_peak_t_s=" +
                    fmt_fixed(label_peak_t_s, 2));

    AvOffsetSvgBatchMultiLocalizedCrossCheckRow row;
    row.id = a_id;
    row.file_name = a_file;
    row.index_position = i;
    row.hash = d_hash;
    row.bytes = d_bytes;
    row.peak_ms = peak_ms;
    row.peak_t_s = peak_t_s;
    row.peak_bucket_index = d_bucket;
    row.audit_match = a_match->boolean;
    row.localized = is_localized;
    row.tamper_offset = is_localized ? claim->offset : -1;
    rows.push_back(row);
    sum_bytes += d_bytes;
  }
  if (mismatched_seen != 2)
    return refuse(prefix + "MISMATCHED_COUNT:count=" +
                  std::to_string(mismatched_seen) +
                  ":expected=2");
  if (sum_bytes != index_total_bytes ||
      index_total_bytes != exported.total_bytes)
    return refuse(prefix + "TOTAL_BYTES_MISMATCH:sum=" +
                  std::to_string(sum_bytes) +
                  ":index_total_bytes=" +
                  std::to_string(index_total_bytes) +
                  ":export_total_bytes=" +
                  std::to_string(exported.total_bytes));

  // Artifact hashes last: a forged field above is
  // named by the cross-check; a stale artifact hash
  // with otherwise-agreeing fields is named here.
  if (audit.hash != advance20_detail::fnv1a(audit.json))
    return refuse(prefix + "AUDIT_HASH_DRIFT:struct_hash=" +
                  advance21_detail::hex64(audit.hash) +
                  ":fnv1a_json=" +
                  advance21_detail::hex64(
                      advance20_detail::fnv1a(audit.json)));
  {
    std::uint64_t h = kHashSeed;
    for (const AvOffsetSvgBatchEntry& e : exported.entries) {
      h = hash_str(h, e.id);
      h = hash_mix(h, e.hash);
      h = hash_mix(h, static_cast<std::uint64_t>(e.bytes));
    }
    h = hash_str(h, exported.index_json);
    if (exported.hash != h)
      return refuse(prefix + "EXPORT_HASH_DRIFT:struct_hash=" +
                    advance21_detail::hex64(exported.hash) +
                    ":rederived=" +
                    advance21_detail::hex64(h));
  }

  out.rows = rows;
  out.document_count = documents;
  out.hash_checked = documents;
  out.peak_checked = documents;
  out.mismatched = mismatched_seen;
  out.unaffected = documents - mismatched_seen;
  out.localized_ids = {claims[0].id, claims[1].id};
  out.localized_index_positions = {claims[0].pos,
                                   claims[1].pos};
  out.tamper_offsets = {claims[0].offset, claims[1].offset};
  out.total_bytes = sum_bytes;
  out.verify_hash = verify_hash;
  for (const AvOffsetSvgBatchMultiLocalizedCrossCheckRow&
           row : rows)
    out.lines.push_back(
        "M10_SVG_BATCH_MULTI_LOCALIZED_CROSS_DOCUMENT id=" +
        row.id + " file=" + row.file_name +
        " index_position=" +
        std::to_string(row.index_position) +
        " hash=" + advance21_detail::hex64(row.hash) +
        " hash_match=true bytes=" +
        std::to_string(row.bytes) +
        " peak_ms=" + fmt_fixed(row.peak_ms, 3) +
        " peak_t_s=" + fmt_fixed(row.peak_t_s, 3) +
        " peak_bucket_index=" +
        std::to_string(row.peak_bucket_index) +
        " peak_match=true audit_match=" +
        bool_name(row.audit_match) +
        " localized=" + bool_name(row.localized) +
        " tamper_offset=" +
        std::to_string(row.tamper_offset));
  out.lines.push_back(
      "M10_SVG_BATCH_MULTI_LOCALIZED_CROSS_CHECK documents=" +
      std::to_string(documents) +
      " hash_checked=" + std::to_string(out.hash_checked) +
      " peak_checked=" + std::to_string(out.peak_checked) +
      " localized_count=2 localized_ids=" + claims[0].id +
      "," + claims[1].id + " localized_index_positions=" +
      std::to_string(claims[0].pos) + "," +
      std::to_string(claims[1].pos) + " tamper_offsets=" +
      std::to_string(claims[0].offset) + "," +
      std::to_string(claims[1].offset) +
      " mismatched=" + std::to_string(out.mismatched) +
      " unaffected=" + std::to_string(out.unaffected) +
      " total_bytes=" + std::to_string(sum_bytes) +
      " verify_hash=" + verify_hash_text +
      " peak_bucket_index_rederived=false"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_str(h, audit.json);
  h = hash_str(h, exported.index_json);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// Full-chain overload: render the advance31
// multi-localized audit JSON from the two-tamper
// chain, then cross-check it against that chain's
// own export index.
inline AvOffsetSvgBatchMultiLocalizedCrossCheck
cross_check_av_offset_svg_batch_multi_localized_audit_index(
    const AvOffsetSvgBatchTwoTamperChain& chain) {
  const AvOffsetSvgBatchTwoTamperAuditJson audit =
      render_av_offset_svg_batch_two_tamper_audit_json(chain);
  if (!audit.ok()) {
    AvOffsetSvgBatchMultiLocalizedCrossCheck out;
    out.error = "M10_SVG_BATCH_MULTI_LOCALIZED_CROSS_CHECK_"
                "AUDIT_RENDER_REFUSED:" +
                audit.error;
    return out;
  }
  return cross_check_av_offset_svg_batch_multi_localized_audit_index(
      audit, chain.exported);
}

// ============================ AICL+ =========================
// Nav+detail merged sequence with named prune /
// collapse / expand detail events per step.
struct AiclNavDetailMergedPruneStepInput {
  AiclNavDetailMergedStepInput merged;
  // Caller expectation: the exact derived event
  // list for this step (ENTER_EXPAND / ENTER_COLLAPSE
  // / ENTER_TOGGLE_PRUNED, in derivation order).
  std::vector<std::string> expected_events;
};

struct AiclNavDetailMergedPruneStep {
  std::string label;
  std::string key;
  std::vector<std::string> events;  // derived, asserted
  std::vector<std::string> expanded_added;
  std::vector<std::string> pruned_ids;     // poll heal
  std::vector<std::string> collapsed_ids;  // Enter
  std::vector<std::string> detail_ids;     // after step
};

struct AiclNavDetailMergedPruneSequence {
  std::string error;  // "" when every step asserted
  AiclNavDetailMergedSequence merged;  // advance31
  std::vector<AiclNavDetailMergedPruneStep> steps;
  std::int64_t step_count = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::int64_t prune_steps = 0;  // steps with >=1 prune
  // Whole-sequence text: per-step header, that
  // step's merged text, then its fixed-width
  // [DETAIL PRUNE EVENTS] header plus one
  // fixed-width line per named event. Empty on
  // refusal.
  std::string text;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Advance31 merged validation first, then per-step
// transition naming. All-or-nothing: the first
// unnamed/forged transition refuses the whole
// sequence by name (step label + index + id), no
// partial steps or text.
inline AiclNavDetailMergedPruneSequence
build_aicl_nav_detail_merged_prune_sequence(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclNavDetailMergedSequenceConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  AiclNavDetailMergedPruneSequence out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.merged = AiclNavDetailMergedSequence{};
    out.steps.clear();
    out.step_count = 0;
    out.expand_events = 0;
    out.collapse_events = 0;
    out.prune_events = 0;
    out.prune_steps = 0;
    out.text.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "AICL_NAV_DETAIL_MERGED_PRUNE_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:merged prune "
                  "sequence never widens AiPolicy (A3 "
                  "unauthorized)");
  std::vector<AiclNavDetailMergedStepInput> merged_inputs;
  merged_inputs.reserve(inputs.size());
  for (const AiclNavDetailMergedPruneStepInput& in : inputs)
    merged_inputs.push_back(in.merged);
  AiclNavDetailMergedSequence merged =
      build_aicl_nav_detail_merged_sequence(merged_inputs,
                                            cfg);
  if (!merged.ok())
    return refuse(prefix + "MERGED_SEQUENCE_REFUSED:" +
                  merged.error);
  if (merged.ai_policy_widened ||
      merged.a3_online_authorized ||
      merged.steps.size() != inputs.size())
    return refuse(prefix + "MERGED_SEQUENCE_SHAPE:steps=" +
                  std::to_string(merged.steps.size()) +
                  ":inputs=" +
                  std::to_string(inputs.size()));

  auto join = [](const std::vector<std::string>& items,
                 const char* sep) {
    std::string s;
    for (const std::string& item : items) {
      if (!s.empty()) s += sep;
      s += item;
    }
    return s.empty() ? std::string("none") : s;
  };
  const std::size_t width = static_cast<std::size_t>(cfg.width);
  std::vector<std::string> prev_detail;
  std::string text;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclNavDetailMergedPruneStepInput& in = inputs[i];
    const AiclNavDetailMergedStep& step = merged.steps[i];
    const std::string at = ":step=" + step.label +
                           ":index=" + std::to_string(i) +
                           ":key=" + step.key;
    const std::vector<std::string>& curr = step.detail_ids;
    std::vector<std::string> added;
    std::vector<std::string> removed;
    for (const std::string& id : curr)
      if (std::find(prev_detail.begin(), prev_detail.end(),
                    id) == prev_detail.end())
        added.push_back(id);
    for (const std::string& id : prev_detail)
      if (std::find(curr.begin(), curr.end(), id) ==
          curr.end())
        removed.push_back(id);

    AiclNavDetailMergedPruneStep prune_step;
    prune_step.label = step.label;
    prune_step.key = step.key;
    prune_step.detail_ids = curr;
    if (step.nav_step.refused &&
        (!added.empty() || !removed.empty()))
      return refuse(prefix +
                    "REFUSED_STEP_EXPANSION_CHANGED" + at +
                    ":added=" + join(added, ",") +
                    ":removed=" + join(removed, ",") +
                    ":refusal_error=" +
                    step.nav_step.refusal_error);
    // Removals first (panel order of the previous
    // step), then additions.
    for (const std::string& id : removed) {
      if (step.key == "poll") {
        const AiclPanelRow* row = nullptr;
        for (const AiclPanelRow& r : in.merged.nav.rows)
          if (r.id == id) row = &r;
        const char* reason = nullptr;
        if (row == nullptr)
          reason = "row_removed";
        else if (row->error.empty() || row->healthy())
          reason = "row_healed";
        else
          return refuse(prefix + "PRUNE_UNJUSTIFIED" + at +
                        ":id=" + id +
                        ":row still broken (status=" +
                        row->status +
                        "), a poll prune may only name a "
                        "healed/removed row");
        prune_step.pruned_ids.push_back(id);
        prune_step.events.push_back(
            "ENTER_TOGGLE_PRUNED:" + id +
            ":reason=" + reason + ":via=poll");
      } else if (step.key == "Enter") {
        if (removed.size() != 1 ||
            id != step.nav_step.focused_after)
          return refuse(prefix + "COLLAPSE_SHAPE" + at +
                        ":removed=" + join(removed, ",") +
                        ":focused_after=" +
                        step.nav_step.focused_after +
                        ":Enter collapses exactly the "
                        "focused row");
        prune_step.collapsed_ids.push_back(id);
        prune_step.events.push_back(
            "ENTER_COLLAPSE:" + id + ":expanded=" +
            std::to_string(curr.size()));
      } else {
        return refuse(prefix + "UNNAMED_VANISH" + at +
                      ":id=" + id +
                      ":expanded detail disappeared "
                      "without a PRUNED (poll heal) or "
                      "COLLAPSE (Enter) event");
      }
    }
    for (const std::string& id : added) {
      if (step.key != "Enter" || added.size() != 1 ||
          id != step.nav_step.focused_after)
        return refuse(prefix + "UNNAMED_APPEAR" + at +
                      ":id=" + id + ":added=" +
                      join(added, ",") +
                      ":focused_after=" +
                      step.nav_step.focused_after +
                      ":expansion appears only via Enter "
                      "on the focused row");
      prune_step.expanded_added.push_back(id);
      prune_step.events.push_back(
          "ENTER_EXPAND:" + id + ":expanded=" +
          std::to_string(curr.size()));
    }
    // Advance27 expansion diff, when the caller
    // carried one, must agree set for set.
    const AiclPanelExpansionDiff& diff = in.merged.nav.diff;
    if (diff.hash != 0) {
      if (diff.ai_policy_widened ||
          diff.a3_online_authorized)
        return refuse(prefix + "DIFF_POLICY_WIDENED" + at);
      if (diff.expanded_added != prune_step.expanded_added ||
          diff.expanded_removed_pruned !=
              prune_step.pruned_ids ||
          diff.expanded_removed_collapsed !=
              prune_step.collapsed_ids)
        return refuse(prefix + "DIFF_EVENT_MISMATCH" + at +
                      ":diff_added=" +
                      join(diff.expanded_added, ",") +
                      ":derived_added=" +
                      join(prune_step.expanded_added, ",") +
                      ":diff_pruned=" +
                      join(diff.expanded_removed_pruned,
                           ",") +
                      ":derived_pruned=" +
                      join(prune_step.pruned_ids, ",") +
                      ":diff_collapsed=" +
                      join(diff.expanded_removed_collapsed,
                           ",") +
                      ":derived_collapsed=" +
                      join(prune_step.collapsed_ids, ","));
    }
    if (in.expected_events != prune_step.events)
      return refuse(prefix + "EXPECTED_EVENTS_MISMATCH" + at +
                    ":expected=" +
                    join(in.expected_events, ";") +
                    ":derived=" +
                    join(prune_step.events, ";"));

    out.expand_events +=
        static_cast<std::int64_t>(prune_step.expanded_added
                                      .size());
    out.collapse_events +=
        static_cast<std::int64_t>(prune_step.collapsed_ids
                                      .size());
    out.prune_events +=
        static_cast<std::int64_t>(prune_step.pruned_ids
                                      .size());
    if (!prune_step.pruned_ids.empty()) ++out.prune_steps;
    text += "=== step " + step.label + " key=" + step.key +
            " glyph_sequence=" +
            step.nav_step.glyph_sequence + " refused=" +
            bool_name(step.nav_step.refused) + " ===\n";
    text += step.merged_text;
    text += fit_width(
        "[DETAIL PRUNE EVENTS] step=" + step.label +
            " key=" + step.key +
            " event_count=" +
            std::to_string(prune_step.events.size()) +
            " pruned=" + join(prune_step.pruned_ids, ",") +
            " collapsed=" +
            join(prune_step.collapsed_ids, ",") +
            " detail_ids=" + join(curr, ",") +
            " ai_policy_widened=false"
            " a3_online_authorized=false",
        width);
    text += '\n';
    // One fixed-width line per named event, verbatim
    // (never truncated into the header line).
    if (prune_step.events.empty()) {
      text += fit_width("  event none", width);
      text += '\n';
    }
    for (const std::string& event : prune_step.events) {
      text += fit_width("  event " + event, width);
      text += '\n';
    }
    out.lines.push_back(
        "AICL_NAV_DETAIL_MERGED_PRUNE_STEP step=" +
        step.label + " index=" + std::to_string(i) +
        " key=" + step.key +
        " events=" + join(prune_step.events, ";") +
        " pruned_ids=" + join(prune_step.pruned_ids, ",") +
        " collapsed_ids=" +
        join(prune_step.collapsed_ids, ",") +
        " expanded_added=" +
        join(prune_step.expanded_added, ",") +
        " detail_ids=" + join(curr, ",") +
        " ai_policy_widened=false"
        " a3_online_authorized=false");
    out.steps.push_back(std::move(prune_step));
    prev_detail = curr;
  }
  if (out.prune_events == 0)
    return refuse(prefix +
                  "NO_PRUNE_EVENT:sequence never prunes a "
                  "healed expansion on poll");
  if (!prev_detail.empty())
    return refuse(prefix +
                  "FINAL_EXPANDED_NOT_PRUNED:detail_ids=" +
                  join(prev_detail, ",") +
                  ":sequence must end healed-pruned");
  out.step_count = static_cast<std::int64_t>(inputs.size());
  out.text = text;
  out.lines.push_back(
      "AICL_NAV_DETAIL_MERGED_PRUNE_SEQUENCE steps=" +
      std::to_string(out.step_count) +
      " expand_events=" + std::to_string(out.expand_events) +
      " collapse_events=" +
      std::to_string(out.collapse_events) +
      " prune_events=" + std::to_string(out.prune_events) +
      " prune_steps=" + std::to_string(out.prune_steps) +
      " detail_blocks=" + std::to_string(merged.detail_blocks) +
      " max_expanded=" + std::to_string(merged.max_expanded) +
      " final_expanded=0"
      " ai_policy_widened=false"
      " a3_online_authorized=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  out.merged = std::move(merged);
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.merged.hash);
  for (const AiclNavDetailMergedPruneStep& step : out.steps) {
    h = hash_str(h, step.label);
    for (const std::string& e : step.events) h = hash_str(h, e);
  }
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M11+ ==========================
// Hash-chain console verify rows, fixed width.
inline constexpr int kImportBatchHashChainConsoleMinWidth =
    100;
inline constexpr int kImportBatchHashChainConsoleMaxWidth =
    200;

struct ImportBatchHashChainConsoleConfig {
  int width = 100;
  // Asserted 0; a nonzero claim refuses by name.
  int formal_assets_present = 0;
};

struct ImportBatchHashChainConsole {
  std::string error;  // "" when the console rendered
  ImportBatchHashChainVerification verification;
  // One fixed-width verify row per segment, in
  // chain order (index/name/prev/hash/OK). Empty on
  // refusal, never partial.
  std::vector<std::string> rows;
  // Header + column header + rows + footer, every
  // line exactly cfg.width. Empty on refusal.
  std::string text;
  std::int64_t segment_count = 0;
  std::uint64_t chain_hash = 0;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over text
  bool ok() const { return error.empty(); }
};

// Verify the five-segment chain (advance31), then
// render the console verify rows. Tampering refuses
// by name naming the segment, with no text.
inline ImportBatchHashChainConsole
render_import_batch_hash_chain_console(
    const std::vector<ImportBatchHashChainSegment>& segments,
    std::uint64_t expected_chain_hash,
    const ImportBatchHashChainConsoleConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  ImportBatchHashChainConsole out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.verification = ImportBatchHashChainVerification{};
    out.rows.clear();
    out.text.clear();
    out.segment_count = 0;
    out.chain_hash = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "IMPORT_BATCH_HASH_CHAIN_CONSOLE_";
  if (cfg.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:formal_"
                           "assets_present=" +
                  std::to_string(cfg.formal_assets_present) +
                  ":expected=0");
  if (cfg.width < kImportBatchHashChainConsoleMinWidth ||
      cfg.width > kImportBatchHashChainConsoleMaxWidth)
    return refuse(prefix + "WIDTH_INVALID:" +
                  std::to_string(cfg.width) + ":valid=" +
                  std::to_string(
                      kImportBatchHashChainConsoleMinWidth) +
                  ".." +
                  std::to_string(
                      kImportBatchHashChainConsoleMaxWidth));
  const ImportBatchHashChainVerification verified =
      verify_import_batch_hash_chain_segments(
          segments, expected_chain_hash);
  if (!verified.ok() || !verified.verified)
    return refuse(prefix + "VERIFY_REFUSED:" + verified.error);

  const std::size_t width = static_cast<std::size_t>(cfg.width);
  std::string text;
  text += fit_width(
      "[HASH CHAIN CONSOLE VERIFY] segments=5 workers=1,4"
      " live_order_excluded=true formal_assets_present=0",
      width);
  text += '\n';
  text += fit_width(
      "IDX " + fit_width("SEGMENT", 22) + " " +
          fit_width("PREV_HASH", 16) + " " +
          fit_width("HASH", 16) + " LINK PAYLOAD",
      width);
  text += '\n';
  for (std::size_t i = 0; i < segments.size(); ++i) {
    const ImportBatchHashChainSegment& seg = segments[i];
    const std::string row = fit_width(
        fit_width(std::to_string(i), 3) + " " +
            fit_width(seg.name, 22) + " " +
            advance21_detail::hex64(seg.prev_hash) + " " +
            advance21_detail::hex64(seg.hash) + " OK   " +
            "payload_bytes=" +
            std::to_string(seg.payload.size()) + " \"" +
            seg.payload + "\"",
        width);
    if (row.size() != width ||
        row.find(seg.name) == std::string::npos ||
        row.find(advance21_detail::hex64(seg.prev_hash)) ==
            std::string::npos ||
        row.find(advance21_detail::hex64(seg.hash)) ==
            std::string::npos ||
        row.find(" OK ") == std::string::npos)
      return refuse(prefix + "ROW_SHAPE:segment=" +
                    std::to_string(i) + ":name=" + seg.name);
    out.rows.push_back(row);
    text += row;
    text += '\n';
  }
  text += fit_width(
      "chain_verified=true segments=5 chain_hash=" +
          advance21_detail::hex64(verified.chain_hash) +
          " formal_assets_present=0"
          " real_gpu=NOT_VERIFIED",
      width);
  text += '\n';
  out.verification = verified;
  out.text = text;
  out.segment_count = verified.segment_count;
  out.chain_hash = verified.chain_hash;
  out.formal_assets_present = 0;
  out.hash = advance20_detail::fnv1a(out.text);
  out.lines.push_back(
      "M11_HASH_CHAIN_CONSOLE segments=5 width=" +
      std::to_string(cfg.width) + " rows=5 link_ok=5"
      " chain_hash=" +
      advance21_detail::hex64(out.chain_hash) +
      " chain_verified=true live_order_excluded=true"
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  return out;
}

// Chain overload: console rows over the advance31
// progress-stream hash chain directly.
inline ImportBatchHashChainConsole
render_import_batch_hash_chain_console(
    const ImportBatchProgressStreamHashChain& chain,
    const ImportBatchHashChainConsoleConfig& cfg = {}) {
  if (!chain.ok()) {
    ImportBatchHashChainConsole out;
    out.error = "IMPORT_BATCH_HASH_CHAIN_CONSOLE_"
                "CHAIN_REFUSED:" +
                chain.error;
    return out;
  }
  if (chain.formal_assets_present != 0) {
    ImportBatchHashChainConsole out;
    out.error = "IMPORT_BATCH_HASH_CHAIN_CONSOLE_"
                "FORMAL_ASSETS_PRESENT:formal_assets_"
                "present=" +
                std::to_string(chain.formal_assets_present) +
                ":expected=0";
    return out;
  }
  return render_import_batch_hash_chain_console(
      chain.segments, chain.chain_hash, cfg);
}

}  // namespace wf::milestone
