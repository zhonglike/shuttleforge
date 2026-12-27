#pragma once

// Shuttleforge editor step: lightmap density /
// bake-progress preview data layer
// (one-hundred-forty-fifth cut B group,
// 2026-12-27). The Lighting panel (panels78
// draw_lighting over lighting59) authors lights,
// ambient / exposure and shadow settings, but
// there was no way to inspect lightmap texel
// density per object or to preview how a bake
// job would report progress. This cut adds that
// preview data layer as a section of the
// existing Lighting panel, below the cascade
// split preview: it is not a new panel, it is
// not registered, the panel registry stays 68
// and the i18n table stays 114; the section copy
// is English matching the panel, so the CJK
// atlas merge (359) ripple is zero.
// editor_app.cpp is unchanged (reached through
// the existing lighting dispatch; the lightbake
// state lives in panels78 LightingState).
//
// Model: the preview state owns authored atlas
// pages (id + resolution tier in px) and
// authored object rows (object name, page, UV
// area as a fraction of its page, world area in
// m2, target density in texel/m, authored
// resolution tier). No mesh is imported and no
// UVs are read from a model file: every number
// is authored data (load_demo145 seeds a
// disclosed authored example).
//
// Density: allocated texels = uv_area *
// page_tier^2; effective density =
// sqrt(allocated / world_area) texel/m; density
// ratio = effective / target. Rows below the
// authored low ratio are named DensityTooLow,
// rows above the authored high ratio are named
// DensityTooHigh. An object with no UVs, a
// degenerate UV area or a degenerate world area
// is named per row and its density values are
// withheld (-1), never faked. Required texels
// for the target density, the required UV
// fraction of the page and the recommended
// resolution tier are derived per row; a page
// whose UV occupancy sums past 1 is named
// overfull. No atlas packing is solved: the
// canvas shelf layout is a preview drawing
// only (packing solver NOT_DONE).
//
// Bake job preview: a simulated state machine
// (idle / queued / baking / paused / done /
// failed / cancelled) with progress permille,
// percent, an ETA estimate from the authored
// estimated total and the simulated elapsed
// time, cancel and retry. It is
// simulated_preview_only=true everywhere:
// advancing it moves authored preview numbers,
// it never bakes a lightmap and never solves
// lighting. Real bake NOT_DONE, real lighting
// solve NOT_DONE; claim_real_bake145 and
// claim_lighting_solve145 refuse by name.
// Queueing is refused by name while any object
// has no UVs or a degenerate area, and
// structural edits are refused by name while a
// preview job is queued / baking / paused, so
// the preview denominator never changes under a
// running preview.
//
// Every edit is transactional: add / remove
// page, set page tier, add / remove object, set
// object UV / world area / target density /
// tier, move object to another page, set
// thresholds / estimated total, queue / start /
// pause / resume / cancel / retry / fail /
// advance the preview job, load demo and clear
// validate a candidate state whole and commit
// only on success; a named refusal (duplicate
// or missing page / object, page in use,
// parameter out of range, invalid tier, bake
// transition refused, capacity, null) leaves
// the state byte-identical (serialize145).
// Serialization is strict text with a strict
// parser: malformed input is refused by name
// and the target state is untouched.
//
// Honest gaps: real lightmap bake NOT_DONE,
// real lighting solve NOT_DONE, atlas packing
// solver NOT_DONE, mesh import NOT_DONE,
// lightbake persistence to disk or project
// files NOT_DONE (serialize145 is a canonical
// in-memory text form, not a saved format wired
// to files); real window, real click/drag and
// GPU rendering NOT_VERIFIED (headless injected
// ImGui IO + CPU rasterisation only). A3 is not
// authorized and no AiPolicy is widened here.
// Header-only; needs the vendored ImGui include
// path for the section render.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::lightbake145 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInLightingPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRealBakeDone = false;
inline constexpr bool kLightingSolveDone = false;
inline constexpr bool kPackingSolverDone = false;
inline constexpr bool kMeshImportDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kSimulatedPreviewOnly = true;
inline constexpr std::size_t kAppPanelCount145 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxPages145 = 64;
inline constexpr std::size_t kMaxObjects145 = 4096;
inline constexpr std::size_t kMaxIdLen145 = 64;
inline constexpr double kMaxWorldAreaM2_145 = 1e6;
inline constexpr double kMinTargetDensity145 = 1.0;
inline constexpr double kMaxTargetDensity145 = 4096.0;
inline constexpr double kAreaEpsilon145 = 1e-12;
inline constexpr double kMaxEstimatedTotalS145 = 86400.0;

inline bool is_valid_tier145(int tier_px) {
  return tier_px == 32 || tier_px == 64 ||
         tier_px == 128 || tier_px == 256 ||
         tier_px == 512 || tier_px == 1024 ||
         tier_px == 2048 || tier_px == 4096;
}

// Smallest resolution tier whose side covers
// the required side in px; -1 when the required
// side is withheld or beyond the largest tier.
inline int recommended_tier145(double required_side_px) {
  if (!(required_side_px > 0.0) ||
      !std::isfinite(required_side_px))
    return -1;
  const int tiers[8] = {32, 64, 128, 256,
                        512, 1024, 2048, 4096};
  for (int i = 0; i < 8; ++i)
    if (required_side_px <=
        static_cast<double>(tiers[i]))
      return tiers[i];
  return -1;
}

enum class JobStatus145 {
  Idle,
  Queued,
  Baking,
  Paused,
  Done,
  Failed,
  Cancelled
};

inline const char* job_status_name145(JobStatus145 status) {
  switch (status) {
    case JobStatus145::Idle: return "idle";
    case JobStatus145::Queued: return "queued";
    case JobStatus145::Baking: return "baking";
    case JobStatus145::Paused: return "paused";
    case JobStatus145::Done: return "done";
    case JobStatus145::Failed: return "failed";
    case JobStatus145::Cancelled: return "cancelled";
  }
  return "unknown";
}

inline bool job_active145(JobStatus145 status) {
  return status == JobStatus145::Queued ||
         status == JobStatus145::Baking ||
         status == JobStatus145::Paused;
}

namespace detail {
inline std::string err145(const char* name,
                          const std::string& detail) {
  std::string out = "Lightbake145";
  out += name;
  if (!detail.empty()) out += ":" + detail;
  return out;
}
inline std::string num145(double value) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.17g", value);
  return buffer;
}
inline bool id_ok145(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLen145) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool finite_in145(double value, double lo, double hi) {
  return std::isfinite(value) && value >= lo && value <= hi;
}
}  // namespace detail

// ---- State -----------------------------------------
struct Page145 {
  std::string id;
  int tier_px = 1024;
  bool operator==(const Page145& other) const {
    return id == other.id && tier_px == other.tier_px;
  }
};

struct Object145 {
  std::string id;  // object name
  std::string page_id;
  bool has_uv = true;
  // UV area as a fraction of the atlas page.
  // Zero with has_uv=true is degenerate UV;
  // has_uv=false requires exactly zero.
  double uv_area = 0.0;
  double world_area_m2 = 0.0;
  double target_density = 64.0;  // texel/m
  int tier_px = 256;             // authored tier
  bool operator==(const Object145& other) const {
    return id == other.id && page_id == other.page_id &&
           has_uv == other.has_uv &&
           uv_area == other.uv_area &&
           world_area_m2 == other.world_area_m2 &&
           target_density == other.target_density &&
           tier_px == other.tier_px;
  }
};

// Simulated bake preview job. Advancing it moves
// authored preview numbers only; no lightmap is
// baked and no lighting is solved (NOT_DONE).
struct Job145 {
  JobStatus145 status = JobStatus145::Idle;
  int progress_permille = 0;  // 0..1000
  double elapsed_preview_s = 0.0;
  int attempt = 0;
  std::string failure_reason;  // failed only
  bool simulated_preview_only = true;
  bool operator==(const Job145& other) const {
    return status == other.status &&
           progress_permille == other.progress_permille &&
           elapsed_preview_s == other.elapsed_preview_s &&
           attempt == other.attempt &&
           failure_reason == other.failure_reason &&
           simulated_preview_only ==
               other.simulated_preview_only;
  }
};

struct State145 {
  std::vector<Page145> pages;
  std::vector<Object145> objects;
  // Density ratio below low names DensityTooLow,
  // above high names DensityTooHigh.
  double density_low_ratio = 0.8;
  double density_high_ratio = 1.25;
  // Authored simulated estimate for ETA preview.
  double estimated_total_s = 120.0;
  Job145 job;
  // UI-only, excluded from serialization.
  std::string last_error;
  std::string last_status;
};

inline State145 make_default_state145() { return State145(); }

inline const Page145* find_page145(const State145& state,
                                   const std::string& id) {
  for (const Page145& page : state.pages)
    if (page.id == id) return &page;
  return nullptr;
}

inline const Object145* find_object145(
    const State145& state, const std::string& id) {
  for (const Object145& object : state.objects)
    if (object.id == id) return &object;
  return nullptr;
}

// ---- Validation ------------------------------------
inline std::string validate_state145(const State145& state) {
  if (!detail::finite_in145(state.density_low_ratio, 0.1,
                            1.0))
    return detail::err145(
        "DensityLowRatioOutOfRange",
        "low=" + detail::num145(state.density_low_ratio));
  if (!detail::finite_in145(state.density_high_ratio, 1.0,
                            10.0) ||
      state.density_high_ratio <= state.density_low_ratio)
    return detail::err145(
        "DensityHighRatioOutOfRange",
        "high=" + detail::num145(state.density_high_ratio) +
            " low=" +
            detail::num145(state.density_low_ratio));
  if (!detail::finite_in145(state.estimated_total_s, 1.0,
                            kMaxEstimatedTotalS145))
    return detail::err145(
        "EstimatedTotalOutOfRange",
        "estimated_total_s=" +
            detail::num145(state.estimated_total_s));
  if (state.pages.size() > kMaxPages145)
    return detail::err145(
        "TooManyPages",
        "pages=" + std::to_string(state.pages.size()));
  if (state.objects.size() > kMaxObjects145)
    return detail::err145(
        "TooManyObjects",
        "objects=" + std::to_string(state.objects.size()));
  for (std::size_t i = 0; i < state.pages.size(); ++i) {
    const Page145& page = state.pages[i];
    if (!detail::id_ok145(page.id))
      return detail::err145("PageIdInvalid",
                            "page=" + page.id);
    if (!is_valid_tier145(page.tier_px))
      return detail::err145(
          "TierInvalid", "page=" + page.id +
                             " tier=" +
                             std::to_string(page.tier_px));
    for (std::size_t j = i + 1; j < state.pages.size(); ++j)
      if (state.pages[j].id == page.id)
        return detail::err145("DuplicatePage",
                              "page=" + page.id);
  }
  for (std::size_t i = 0; i < state.objects.size(); ++i) {
    const Object145& object = state.objects[i];
    if (!detail::id_ok145(object.id))
      return detail::err145("ObjectIdInvalid",
                            "object=" + object.id);
    for (std::size_t j = i + 1; j < state.objects.size();
         ++j)
      if (state.objects[j].id == object.id)
        return detail::err145("DuplicateObject",
                              "object=" + object.id);
    if (find_page145(state, object.page_id) == nullptr)
      return detail::err145(
          "PageMissing", "object=" + object.id +
                             " page=" + object.page_id);
    if (!detail::finite_in145(object.uv_area, 0.0, 1.0))
      return detail::err145(
          "UvAreaOutOfRange",
          "object=" + object.id +
              " uv_area=" + detail::num145(object.uv_area));
    if (!object.has_uv && object.uv_area != 0.0)
      return detail::err145(
          "NoUvWithArea",
          "object=" + object.id +
              " uv_area=" + detail::num145(object.uv_area));
    if (!detail::finite_in145(object.world_area_m2, 0.0,
                              kMaxWorldAreaM2_145))
      return detail::err145(
          "WorldAreaOutOfRange",
          "object=" + object.id + " world_area_m2=" +
              detail::num145(object.world_area_m2));
    if (!detail::finite_in145(object.target_density,
                              kMinTargetDensity145,
                              kMaxTargetDensity145))
      return detail::err145(
          "TargetDensityOutOfRange",
          "object=" + object.id + " target_density=" +
              detail::num145(object.target_density));
    if (!is_valid_tier145(object.tier_px))
      return detail::err145(
          "TierInvalid", "object=" + object.id +
                             " tier=" +
                             std::to_string(object.tier_px));
  }
  const Job145& job = state.job;
  if (!job.simulated_preview_only)
    return detail::err145("SimulatedPreviewOnlyRequired",
                          "job");
  if (job.progress_permille < 0 ||
      job.progress_permille > 1000)
    return detail::err145(
        "ProgressOutOfRange",
        "progress_permille=" +
            std::to_string(job.progress_permille));
  if (!detail::finite_in145(job.elapsed_preview_s, 0.0,
                            kMaxEstimatedTotalS145))
    return detail::err145(
        "ElapsedOutOfRange",
        "elapsed_preview_s=" +
            detail::num145(job.elapsed_preview_s));
  if (job.attempt < 0 || job.attempt > 10000)
    return detail::err145(
        "AttemptOutOfRange",
        "attempt=" + std::to_string(job.attempt));
  const std::string status = job_status_name145(job.status);
  if (job.status == JobStatus145::Idle &&
      (job.progress_permille != 0 ||
       job.elapsed_preview_s != 0.0 || job.attempt != 0))
    return detail::err145("JobStateInconsistent",
                          "status=" + status);
  if (job.status != JobStatus145::Idle && job.attempt < 1)
    return detail::err145("JobStateInconsistent",
                          "status=" + status + " attempt=0");
  if (job.status == JobStatus145::Queued &&
      (job.progress_permille != 0 ||
       job.elapsed_preview_s != 0.0))
    return detail::err145("JobStateInconsistent",
                          "status=" + status);
  if ((job.status == JobStatus145::Baking ||
       job.status == JobStatus145::Paused ||
       job.status == JobStatus145::Failed ||
       job.status == JobStatus145::Cancelled) &&
      job.progress_permille >= 1000)
    return detail::err145("JobStateInconsistent",
                          "status=" + status);
  if (job.status == JobStatus145::Done &&
      job.progress_permille != 1000)
    return detail::err145("JobStateInconsistent",
                          "status=" + status);
  if (job.status == JobStatus145::Failed) {
    if (!detail::id_ok145(job.failure_reason) ||
        job.failure_reason == "none")
      return detail::err145(
          "FailureReasonInvalid",
          "reason=" + job.failure_reason);
  } else if (!job.failure_reason.empty()) {
    return detail::err145("JobStateInconsistent",
                          "status=" + status +
                              " failure_reason set");
  }
  return "";
}

// ---- Density rows ----------------------------------
// One named row per object. Withheld values are
// -1 and the status names why; nothing is faked
// for a no-UV or degenerate object.
struct ObjectRow145 {
  std::string object_id;
  std::string page_id;
  bool has_uv = true;
  double uv_area = 0.0;
  double world_area_m2 = 0.0;
  double target_density = 0.0;
  int tier_px = 0;
  int page_tier_px = 0;
  double allocated_texels = -1.0;
  double effective_density = -1.0;  // texel/m
  double density_ratio = -1.0;      // effective/target
  double required_texels = -1.0;
  double required_uv_fraction = -1.0;
  double required_side_px = -1.0;
  int recommended_tier_px = -1;
  bool no_uv = false;
  bool degenerate_uv = false;
  bool degenerate_world = false;
  bool too_low = false;
  bool too_high = false;
  bool tier_below_recommended = false;
  bool recommended_beyond_max = false;
  bool page_overfull = false;
  std::string status;
};

struct PageRow145 {
  std::string page_id;
  int tier_px = 0;
  std::size_t object_count = 0;
  double uv_occupancy = 0.0;
  double free_fraction = 1.0;
  double allocated_texels = 0.0;
  double world_area_m2 = 0.0;
  bool overfull = false;
  std::string status;
};

inline std::vector<PageRow145> page_rows145(
    const State145& state) {
  std::vector<PageRow145> rows;
  for (const Page145& page : state.pages) {
    PageRow145 row;
    row.page_id = page.id;
    row.tier_px = page.tier_px;
    const double page_texels =
        static_cast<double>(page.tier_px) *
        static_cast<double>(page.tier_px);
    for (const Object145& object : state.objects) {
      if (object.page_id != page.id) continue;
      ++row.object_count;
      row.uv_occupancy += object.uv_area;
      row.allocated_texels += object.uv_area * page_texels;
      row.world_area_m2 += object.world_area_m2;
    }
    row.free_fraction = 1.0 - row.uv_occupancy;
    row.overfull = row.uv_occupancy > 1.0 + 1e-9;
    row.status = row.overfull
                     ? detail::err145("PageOverfull",
                                      "page=" + page.id)
                     : "ok";
    rows.push_back(row);
  }
  return rows;
}

inline std::vector<ObjectRow145> object_rows145(
    const State145& state) {
  const std::vector<PageRow145> pages = page_rows145(state);
  std::vector<ObjectRow145> rows;
  for (const Object145& object : state.objects) {
    ObjectRow145 row;
    row.object_id = object.id;
    row.page_id = object.page_id;
    row.has_uv = object.has_uv;
    row.uv_area = object.uv_area;
    row.world_area_m2 = object.world_area_m2;
    row.target_density = object.target_density;
    row.tier_px = object.tier_px;
    const Page145* page = find_page145(state, object.page_id);
    row.page_tier_px = page != nullptr ? page->tier_px : 0;
    for (const PageRow145& page_row : pages)
      if (page_row.page_id == object.page_id)
        row.page_overfull = page_row.overfull;
    row.no_uv = !object.has_uv;
    row.degenerate_uv =
        object.has_uv && object.uv_area <= kAreaEpsilon145;
    row.degenerate_world =
        object.world_area_m2 <= kAreaEpsilon145;
    const double page_texels =
        static_cast<double>(row.page_tier_px) *
        static_cast<double>(row.page_tier_px);
    if (!row.degenerate_world && page_texels > 0.0) {
      row.required_texels = object.target_density *
                            object.target_density *
                            object.world_area_m2;
      row.required_uv_fraction =
          row.required_texels / page_texels;
      row.required_side_px = std::sqrt(row.required_texels);
      row.recommended_tier_px =
          recommended_tier145(row.required_side_px);
      row.recommended_beyond_max =
          row.recommended_tier_px < 0;
      row.tier_below_recommended =
          row.recommended_beyond_max ||
          object.tier_px < row.recommended_tier_px;
    }
    if (!row.no_uv && !row.degenerate_uv &&
        !row.degenerate_world && page_texels > 0.0) {
      row.allocated_texels = object.uv_area * page_texels;
      row.effective_density = std::sqrt(
          row.allocated_texels / object.world_area_m2);
      row.density_ratio =
          row.effective_density / object.target_density;
      row.too_low =
          row.density_ratio < state.density_low_ratio;
      row.too_high =
          row.density_ratio > state.density_high_ratio;
    }
    if (row.no_uv)
      row.status = detail::err145("NoUv",
                                  "object=" + object.id);
    else if (row.degenerate_uv)
      row.status = detail::err145("DegenerateUv",
                                  "object=" + object.id);
    else if (row.degenerate_world)
      row.status = detail::err145(
          "DegenerateWorldArea", "object=" + object.id);
    else if (row.too_low)
      row.status = detail::err145("DensityTooLow",
                                  "object=" + object.id);
    else if (row.too_high)
      row.status = detail::err145("DensityTooHigh",
                                  "object=" + object.id);
    else if (row.tier_below_recommended)
      row.status = detail::err145(
          "TierBelowRecommended", "object=" + object.id);
    else
      row.status = "ok";
    rows.push_back(row);
  }
  return rows;
}

// Objects that block queueing the preview job:
// no UVs or a degenerate area, named per object.
inline std::vector<std::string> blocked_objects145(
    const State145& state) {
  std::vector<std::string> blocked;
  for (const ObjectRow145& row : object_rows145(state))
    if (row.no_uv || row.degenerate_uv ||
        row.degenerate_world)
      blocked.push_back(row.object_id);
  return blocked;
}

// ---- Bake job preview row --------------------------
struct JobRow145 {
  std::string status;
  int progress_permille = 0;
  double percent = 0.0;
  // ETA estimate in simulated seconds; -1 withheld
  // (idle / failed / cancelled, or baking with no
  // simulated progress yet). Done reports 0.
  double eta_s = -1.0;
  double rate_permille_per_s = -1.0;
  int remaining_permille = 1000;
  int attempt = 0;
  bool simulated_preview_only = true;
  std::vector<std::string> blocked_object_ids;
  std::string status_line;
};

inline JobRow145 job_row145(const State145& state) {
  JobRow145 row;
  const Job145& job = state.job;
  row.status = job_status_name145(job.status);
  row.progress_permille = job.progress_permille;
  row.percent =
      static_cast<double>(job.progress_permille) / 10.0;
  row.remaining_permille = 1000 - job.progress_permille;
  row.attempt = job.attempt;
  row.simulated_preview_only = job.simulated_preview_only;
  row.blocked_object_ids = blocked_objects145(state);
  if (job.status == JobStatus145::Done) {
    row.eta_s = 0.0;
  } else if (job.status == JobStatus145::Queued) {
    row.eta_s = state.estimated_total_s;
  } else if ((job.status == JobStatus145::Baking ||
              job.status == JobStatus145::Paused) &&
             job.progress_permille > 0 &&
             job.elapsed_preview_s > 0.0) {
    row.eta_s = job.elapsed_preview_s *
                static_cast<double>(row.remaining_permille) /
                static_cast<double>(job.progress_permille);
    row.rate_permille_per_s =
        static_cast<double>(job.progress_permille) /
        job.elapsed_preview_s;
  }
  char buffer[256];
  std::snprintf(
      buffer, sizeof(buffer),
      "bake preview %s %.1f%% attempt=%d "
      "simulated_preview_only=true real_bake=NOT_DONE",
      row.status.c_str(), row.percent, row.attempt);
  row.status_line = buffer;
  if (job.status == JobStatus145::Failed)
    row.status_line += " failure=" + job.failure_reason;
  return row;
}

// ---- Serialization ---------------------------------
// Canonical strict text form (settings, pages,
// objects, preview job, fixed field order, %.17g
// doubles). Identity form for byte-identical
// refusal checks and strict round-trip; not a
// saved format wired to files (persistence
// NOT_DONE). UI status excluded.
inline std::string serialize145(const State145& state) {
  std::string out = "weftforge-lightbake145 1\n";
  out += "settings low=" +
         detail::num145(state.density_low_ratio);
  out += " high=" +
         detail::num145(state.density_high_ratio);
  out += " estimated_total_s=" +
         detail::num145(state.estimated_total_s);
  out += "\n";
  out += "pages count=" +
         std::to_string(state.pages.size()) + "\n";
  for (const Page145& page : state.pages) {
    out += "page id=" + page.id;
    out += " tier=" + std::to_string(page.tier_px);
    out += "\n";
  }
  out += "objects count=" +
         std::to_string(state.objects.size()) + "\n";
  for (const Object145& object : state.objects) {
    out += "object id=" + object.id;
    out += " page=" + object.page_id;
    out += object.has_uv ? " has_uv=1" : " has_uv=0";
    out += " uv_area=" + detail::num145(object.uv_area);
    out += " world_area=" +
           detail::num145(object.world_area_m2);
    out += " target_density=" +
           detail::num145(object.target_density);
    out += " tier=" + std::to_string(object.tier_px);
    out += "\n";
  }
  out += "job status=";
  out += job_status_name145(state.job.status);
  out += " progress_permille=" +
         std::to_string(state.job.progress_permille);
  out += " elapsed_s=" +
         detail::num145(state.job.elapsed_preview_s);
  out += " attempt=" + std::to_string(state.job.attempt);
  out += " failure=";
  out += state.job.failure_reason.empty()
             ? "none"
             : state.job.failure_reason;
  out += state.job.simulated_preview_only
             ? " simulated_preview_only=1\n"
             : " simulated_preview_only=0\n";
  out += "end\n";
  return out;
}

namespace detail {
inline std::vector<std::string> split_lines145(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields145(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin < line.size()) {
    const std::size_t sp = line.find(' ', begin);
    if (sp == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, sp - begin));
    begin = sp + 1;
  }
  return fields;
}
inline bool field145(const std::vector<std::string>& fields,
                     std::size_t at, const char* key,
                     std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return !value->empty();
}
inline bool parse_double145(const std::string& text,
                            double* value) {
  if (text.empty()) return false;
  char* end = nullptr;
  const double parsed = std::strtod(text.c_str(), &end);
  if (end == text.c_str() || *end != '\0' ||
      !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline bool parse_count145(const std::string& text,
                           std::size_t* value) {
  if (text.empty() || text.size() > 10) return false;
  std::size_t parsed = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    parsed = parsed * 10 + static_cast<std::size_t>(c - '0');
  }
  *value = parsed;
  return true;
}
inline std::string malformed145(const std::string& where) {
  return err145("MalformedText", where);
}
}  // namespace detail

// Strict parser: exact header, exact field order,
// counts must match the lines that follow, numbers
// must parse whole and finite, no trailing lines,
// simulated_preview_only must be 1. Any
// malformation is refused by name and the target
// state is left byte-identical.
inline std::string deserialize145(const std::string& text,
                                  State145* state) {
  if (state == nullptr)
    return detail::err145("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines145(text);
  std::size_t at = 0;
  const auto next_fields = [&]() {
    std::vector<std::string> fields;
    if (at < lines.size())
      fields = detail::split_fields145(lines[at]);
    ++at;
    return fields;
  };
  if (lines.empty() || lines[0] != "weftforge-lightbake145 1")
    return detail::malformed145("header");
  at = 1;
  State145 candidate;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  {
    const std::vector<std::string> fields = next_fields();
    std::string low;
    std::string high;
    std::string estimated;
    if (fields.size() != 4 || fields[0] != "settings" ||
        !detail::field145(fields, 1, "low", &low) ||
        !detail::field145(fields, 2, "high", &high) ||
        !detail::field145(fields, 3, "estimated_total_s",
                          &estimated) ||
        !detail::parse_double145(
            low, &candidate.density_low_ratio) ||
        !detail::parse_double145(
            high, &candidate.density_high_ratio) ||
        !detail::parse_double145(
            estimated, &candidate.estimated_total_s))
      return detail::malformed145("settings_line");
  }
  std::size_t page_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "pages" ||
        !detail::field145(fields, 1, "count", &count) ||
        !detail::parse_count145(count, &page_count))
      return detail::malformed145("pages_line");
  }
  if (page_count > kMaxPages145)
    return detail::err145(
        "TooManyPages",
        "pages=" + std::to_string(page_count));
  for (std::size_t i = 0; i < page_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string id;
    std::string tier;
    std::size_t tier_value = 0;
    if (fields.size() != 3 || fields[0] != "page" ||
        !detail::field145(fields, 1, "id", &id) ||
        !detail::field145(fields, 2, "tier", &tier) ||
        !detail::parse_count145(tier, &tier_value) ||
        tier_value > 1000000)
      return detail::malformed145(
          "page_line=" + std::to_string(i));
    Page145 page;
    page.id = id;
    page.tier_px = static_cast<int>(tier_value);
    candidate.pages.push_back(page);
  }
  std::size_t object_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "objects" ||
        !detail::field145(fields, 1, "count", &count) ||
        !detail::parse_count145(count, &object_count))
      return detail::malformed145("objects_line");
  }
  if (object_count > kMaxObjects145)
    return detail::err145(
        "TooManyObjects",
        "objects=" + std::to_string(object_count));
  for (std::size_t i = 0; i < object_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string id;
    std::string page_id;
    std::string has_uv;
    std::string uv_area;
    std::string world_area;
    std::string target;
    std::string tier;
    std::size_t tier_value = 0;
    Object145 object;
    if (fields.size() != 8 || fields[0] != "object" ||
        !detail::field145(fields, 1, "id", &id) ||
        !detail::field145(fields, 2, "page", &page_id) ||
        !detail::field145(fields, 3, "has_uv", &has_uv) ||
        !detail::field145(fields, 4, "uv_area", &uv_area) ||
        !detail::field145(fields, 5, "world_area",
                          &world_area) ||
        !detail::field145(fields, 6, "target_density",
                          &target) ||
        !detail::field145(fields, 7, "tier", &tier) ||
        (has_uv != "0" && has_uv != "1") ||
        !detail::parse_double145(uv_area, &object.uv_area) ||
        !detail::parse_double145(world_area,
                                 &object.world_area_m2) ||
        !detail::parse_double145(target,
                                 &object.target_density) ||
        !detail::parse_count145(tier, &tier_value) ||
        tier_value > 1000000)
      return detail::malformed145(
          "object_line=" + std::to_string(i));
    object.id = id;
    object.page_id = page_id;
    object.has_uv = has_uv == "1";
    object.tier_px = static_cast<int>(tier_value);
    candidate.objects.push_back(object);
  }
  {
    const std::vector<std::string> fields = next_fields();
    std::string status;
    std::string progress;
    std::string elapsed;
    std::string attempt;
    std::string failure;
    std::string simulated;
    std::size_t progress_value = 0;
    std::size_t attempt_value = 0;
    if (fields.size() != 7 || fields[0] != "job" ||
        !detail::field145(fields, 1, "status", &status) ||
        !detail::field145(fields, 2, "progress_permille",
                          &progress) ||
        !detail::field145(fields, 3, "elapsed_s", &elapsed) ||
        !detail::field145(fields, 4, "attempt", &attempt) ||
        !detail::field145(fields, 5, "failure", &failure) ||
        !detail::field145(fields, 6,
                          "simulated_preview_only",
                          &simulated) ||
        !detail::parse_count145(progress, &progress_value) ||
        progress_value > 1000000 ||
        !detail::parse_double145(
            elapsed, &candidate.job.elapsed_preview_s) ||
        !detail::parse_count145(attempt, &attempt_value) ||
        attempt_value > 1000000)
      return detail::malformed145("job_line");
    if (simulated != "1")
      return detail::err145("SimulatedPreviewOnlyRequired",
                            "job");
    candidate.job.simulated_preview_only = true;
    candidate.job.progress_permille =
        static_cast<int>(progress_value);
    candidate.job.attempt = static_cast<int>(attempt_value);
    candidate.job.failure_reason =
        failure == "none" ? "" : failure;
    if (status == "idle")
      candidate.job.status = JobStatus145::Idle;
    else if (status == "queued")
      candidate.job.status = JobStatus145::Queued;
    else if (status == "baking")
      candidate.job.status = JobStatus145::Baking;
    else if (status == "paused")
      candidate.job.status = JobStatus145::Paused;
    else if (status == "done")
      candidate.job.status = JobStatus145::Done;
    else if (status == "failed")
      candidate.job.status = JobStatus145::Failed;
    else if (status == "cancelled")
      candidate.job.status = JobStatus145::Cancelled;
    else
      return detail::err145("BakeStatusUnknown",
                            "status=" + status);
  }
  if (at >= lines.size() || lines[at] != "end")
    return detail::malformed145("end_line");
  ++at;
  if (at != lines.size())
    return detail::malformed145(
        "trailing_lines=" +
        std::to_string(lines.size() - at));
  const std::string valid = validate_state145(candidate);
  if (!valid.empty()) return valid;
  *state = std::move(candidate);
  return "";
}

namespace detail {
// Commit a candidate only when it validates whole;
// on refusal the state is untouched. UI status
// carries over.
inline std::string commit145(State145* state,
                             State145 candidate) {
  const std::string valid = validate_state145(candidate);
  if (!valid.empty()) return valid;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
// Structural edits are refused while a preview job
// is active, so the preview denominator never
// changes under a running preview.
inline std::string active_guard145(const State145& state,
                                   const char* edit) {
  if (!job_active145(state.job.status)) return "";
  return err145("BakePreviewActive",
                std::string("edit=") + edit + " status=" +
                    job_status_name145(state.job.status));
}
inline Object145 demo_object145(const char* id,
                                const char* page_id,
                                bool has_uv, double uv_area,
                                double world_area_m2,
                                double target_density,
                                int tier_px) {
  Object145 object;
  object.id = id;
  object.page_id = page_id;
  object.has_uv = has_uv;
  object.uv_area = uv_area;
  object.world_area_m2 = world_area_m2;
  object.target_density = target_density;
  object.tier_px = tier_px;
  return object;
}
}  // namespace detail

// ---- Transactional edits ---------------------------
inline std::string add_page145(State145* state,
                               const Page145& page) {
  if (state == nullptr)
    return detail::err145("NullTarget", "add_page");
  const std::string guard =
      detail::active_guard145(*state, "add_page");
  if (!guard.empty()) return guard;
  if (find_page145(*state, page.id) != nullptr)
    return detail::err145("DuplicatePage",
                          "page=" + page.id);
  if (state->pages.size() >= kMaxPages145)
    return detail::err145(
        "TooManyPages",
        "pages=" + std::to_string(state->pages.size()));
  State145 candidate = *state;
  candidate.pages.push_back(page);
  return detail::commit145(state, std::move(candidate));
}

// Removing a page that still holds objects is
// refused by name; objects are never silently
// dropped or moved.
inline std::string remove_page145(State145* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err145("NullTarget", "remove_page");
  const std::string guard =
      detail::active_guard145(*state, "remove_page");
  if (!guard.empty()) return guard;
  if (find_page145(*state, id) == nullptr)
    return detail::err145("PageMissing", "page=" + id);
  for (const Object145& object : state->objects)
    if (object.page_id == id)
      return detail::err145(
          "PageInUse",
          "page=" + id + " object=" + object.id);
  State145 candidate = *state;
  candidate.pages.erase(
      std::remove_if(candidate.pages.begin(),
                     candidate.pages.end(),
                     [&id](const Page145& page) {
                       return page.id == id;
                     }),
      candidate.pages.end());
  return detail::commit145(state, std::move(candidate));
}

inline std::string set_page_tier145(State145* state,
                                    const std::string& id,
                                    int tier_px) {
  if (state == nullptr)
    return detail::err145("NullTarget", "set_page_tier");
  const std::string guard =
      detail::active_guard145(*state, "set_page_tier");
  if (!guard.empty()) return guard;
  if (find_page145(*state, id) == nullptr)
    return detail::err145("PageMissing", "page=" + id);
  State145 candidate = *state;
  for (Page145& page : candidate.pages)
    if (page.id == id) page.tier_px = tier_px;
  return detail::commit145(state, std::move(candidate));
}

inline std::string add_object145(State145* state,
                                 const Object145& object) {
  if (state == nullptr)
    return detail::err145("NullTarget", "add_object");
  const std::string guard =
      detail::active_guard145(*state, "add_object");
  if (!guard.empty()) return guard;
  if (find_object145(*state, object.id) != nullptr)
    return detail::err145("DuplicateObject",
                          "object=" + object.id);
  if (state->objects.size() >= kMaxObjects145)
    return detail::err145(
        "TooManyObjects",
        "objects=" + std::to_string(state->objects.size()));
  State145 candidate = *state;
  candidate.objects.push_back(object);
  return detail::commit145(state, std::move(candidate));
}

inline std::string remove_object145(State145* state,
                                    const std::string& id) {
  if (state == nullptr)
    return detail::err145("NullTarget", "remove_object");
  const std::string guard =
      detail::active_guard145(*state, "remove_object");
  if (!guard.empty()) return guard;
  if (find_object145(*state, id) == nullptr)
    return detail::err145("ObjectMissing", "object=" + id);
  State145 candidate = *state;
  candidate.objects.erase(
      std::remove_if(candidate.objects.begin(),
                     candidate.objects.end(),
                     [&id](const Object145& object) {
                       return object.id == id;
                     }),
      candidate.objects.end());
  return detail::commit145(state, std::move(candidate));
}

namespace detail {
template <typename Mutate>
inline std::string edit_object145(State145* state,
                                  const std::string& id,
                                  const char* edit,
                                  Mutate mutate) {
  if (state == nullptr) return err145("NullTarget", edit);
  const std::string guard = active_guard145(*state, edit);
  if (!guard.empty()) return guard;
  if (find_object145(*state, id) == nullptr)
    return err145("ObjectMissing", "object=" + id);
  State145 candidate = *state;
  for (Object145& object : candidate.objects)
    if (object.id == id) mutate(&object);
  return commit145(state, std::move(candidate));
}
}  // namespace detail

inline std::string set_object_uv145(State145* state,
                                    const std::string& id,
                                    bool has_uv,
                                    double uv_area) {
  return detail::edit_object145(
      state, id, "set_object_uv",
      [has_uv, uv_area](Object145* object) {
        object->has_uv = has_uv;
        object->uv_area = uv_area;
      });
}

inline std::string set_object_world_area145(
    State145* state, const std::string& id,
    double world_area_m2) {
  return detail::edit_object145(
      state, id, "set_object_world_area",
      [world_area_m2](Object145* object) {
        object->world_area_m2 = world_area_m2;
      });
}

inline std::string set_object_target_density145(
    State145* state, const std::string& id,
    double target_density) {
  return detail::edit_object145(
      state, id, "set_object_target_density",
      [target_density](Object145* object) {
        object->target_density = target_density;
      });
}

inline std::string set_object_tier145(State145* state,
                                      const std::string& id,
                                      int tier_px) {
  return detail::edit_object145(
      state, id, "set_object_tier",
      [tier_px](Object145* object) {
        object->tier_px = tier_px;
      });
}

inline std::string move_object_to_page145(
    State145* state, const std::string& id,
    const std::string& page_id) {
  return detail::edit_object145(
      state, id, "move_object_to_page",
      [&page_id](Object145* object) {
        object->page_id = page_id;
      });
}

inline std::string set_density_thresholds145(State145* state,
                                             double low,
                                             double high) {
  if (state == nullptr)
    return detail::err145("NullTarget",
                          "set_density_thresholds");
  const std::string guard = detail::active_guard145(
      *state, "set_density_thresholds");
  if (!guard.empty()) return guard;
  State145 candidate = *state;
  candidate.density_low_ratio = low;
  candidate.density_high_ratio = high;
  return detail::commit145(state, std::move(candidate));
}

inline std::string set_estimated_total145(
    State145* state, double estimated_total_s) {
  if (state == nullptr)
    return detail::err145("NullTarget",
                          "set_estimated_total");
  const std::string guard =
      detail::active_guard145(*state, "set_estimated_total");
  if (!guard.empty()) return guard;
  State145 candidate = *state;
  candidate.estimated_total_s = estimated_total_s;
  return detail::commit145(state, std::move(candidate));
}

inline std::string clear145(State145* state) {
  if (state == nullptr)
    return detail::err145("NullTarget", "clear");
  const std::string guard =
      detail::active_guard145(*state, "clear");
  if (!guard.empty()) return guard;
  State145 candidate = *state;
  candidate.pages.clear();
  candidate.objects.clear();
  candidate.job = Job145();
  return detail::commit145(state, std::move(candidate));
}

// Seed the disclosed authored example: two atlas
// pages and five objects. floor_main sits exactly
// on its 128 texel/m target, wall_north is too
// low (64), crate_small too high (256),
// roof_panel exact on 64, and prop_no_uv has no
// UVs so queueing the preview is blocked by name
// until its UVs are authored. Nothing is imported
// and nothing is baked.
inline std::string load_demo145(State145* state) {
  if (state == nullptr)
    return detail::err145("NullTarget", "load_demo");
  const std::string guard =
      detail::active_guard145(*state, "load_demo");
  if (!guard.empty()) return guard;
  State145 candidate = *state;
  candidate.pages.clear();
  candidate.objects.clear();
  candidate.density_low_ratio = 0.8;
  candidate.density_high_ratio = 1.25;
  candidate.estimated_total_s = 120.0;
  candidate.job = Job145();
  Page145 page_a;
  page_a.id = "page_a";
  page_a.tier_px = 1024;
  candidate.pages.push_back(page_a);
  Page145 page_b;
  page_b.id = "page_b";
  page_b.tier_px = 512;
  candidate.pages.push_back(page_b);
  candidate.objects.push_back(detail::demo_object145(
      "floor_main", "page_a", true, 0.25, 16.0, 128.0, 512));
  candidate.objects.push_back(detail::demo_object145(
      "wall_north", "page_a", true, 0.0625, 16.0, 128.0,
      256));
  candidate.objects.push_back(detail::demo_object145(
      "crate_small", "page_a", true, 0.0625, 1.0, 128.0,
      256));
  candidate.objects.push_back(detail::demo_object145(
      "roof_panel", "page_b", true, 0.0625, 4.0, 64.0,
      256));
  candidate.objects.push_back(detail::demo_object145(
      "prop_no_uv", "page_b", false, 0.0, 2.0, 64.0, 128));
  return detail::commit145(state, std::move(candidate));
}

// ---- Bake preview transitions ----------------------
// Simulated preview only: these transitions move
// authored preview numbers, they never bake a
// lightmap and never solve lighting (NOT_DONE).
namespace detail {
inline std::string transition_refused145(
    const State145& state, const char* to) {
  return err145("BakeTransitionRefused",
                std::string("from=") +
                    job_status_name145(state.job.status) +
                    " to=" + to);
}
inline std::string queue_gate145(const State145& state) {
  if (state.objects.empty())
    return err145("BakeQueueEmpty", "objects=0");
  const std::vector<std::string> blocked =
      blocked_objects145(state);
  if (!blocked.empty())
    return err145("BakeQueueBlocked",
                  "object=" + blocked.front());
  return "";
}
}  // namespace detail

inline std::string queue_bake_preview145(State145* state) {
  if (state == nullptr)
    return detail::err145("NullTarget", "queue_bake");
  if (state->job.status != JobStatus145::Idle)
    return detail::transition_refused145(*state, "queued");
  const std::string gate = detail::queue_gate145(*state);
  if (!gate.empty()) return gate;
  State145 candidate = *state;
  candidate.job.status = JobStatus145::Queued;
  candidate.job.progress_permille = 0;
  candidate.job.elapsed_preview_s = 0.0;
  candidate.job.attempt += 1;
  candidate.job.failure_reason.clear();
  return detail::commit145(state, std::move(candidate));
}

inline std::string start_bake_preview145(State145* state) {
  if (state == nullptr)
    return detail::err145("NullTarget", "start_bake");
  if (state->job.status != JobStatus145::Queued)
    return detail::transition_refused145(*state, "baking");
  State145 candidate = *state;
  candidate.job.status = JobStatus145::Baking;
  return detail::commit145(state, std::move(candidate));
}

inline std::string pause_bake_preview145(State145* state) {
  if (state == nullptr)
    return detail::err145("NullTarget", "pause_bake");
  if (state->job.status != JobStatus145::Baking)
    return detail::transition_refused145(*state, "paused");
  State145 candidate = *state;
  candidate.job.status = JobStatus145::Paused;
  return detail::commit145(state, std::move(candidate));
}

inline std::string resume_bake_preview145(State145* state) {
  if (state == nullptr)
    return detail::err145("NullTarget", "resume_bake");
  if (state->job.status != JobStatus145::Paused)
    return detail::transition_refused145(*state, "baking");
  State145 candidate = *state;
  candidate.job.status = JobStatus145::Baking;
  return detail::commit145(state, std::move(candidate));
}

inline std::string cancel_bake_preview145(State145* state) {
  if (state == nullptr)
    return detail::err145("NullTarget", "cancel_bake");
  if (!job_active145(state->job.status))
    return detail::transition_refused145(*state,
                                         "cancelled");
  State145 candidate = *state;
  candidate.job.status = JobStatus145::Cancelled;
  return detail::commit145(state, std::move(candidate));
}

// Retry from a terminal preview state (done /
// failed / cancelled) re-queues with progress and
// simulated elapsed reset and the attempt counted.
inline std::string retry_bake_preview145(State145* state) {
  if (state == nullptr)
    return detail::err145("NullTarget", "retry_bake");
  const JobStatus145 status = state->job.status;
  if (status != JobStatus145::Done &&
      status != JobStatus145::Failed &&
      status != JobStatus145::Cancelled)
    return detail::transition_refused145(*state, "queued");
  const std::string gate = detail::queue_gate145(*state);
  if (!gate.empty()) return gate;
  State145 candidate = *state;
  candidate.job.status = JobStatus145::Queued;
  candidate.job.progress_permille = 0;
  candidate.job.elapsed_preview_s = 0.0;
  candidate.job.attempt += 1;
  candidate.job.failure_reason.clear();
  return detail::commit145(state, std::move(candidate));
}

// Simulated failure for previewing the failed
// state; the reason is an authored token.
inline std::string fail_bake_preview145(
    State145* state, const std::string& reason) {
  if (state == nullptr)
    return detail::err145("NullTarget", "fail_bake");
  if (!job_active145(state->job.status))
    return detail::transition_refused145(*state, "failed");
  if (!detail::id_ok145(reason) || reason == "none")
    return detail::err145("FailureReasonInvalid",
                          "reason=" + reason);
  State145 candidate = *state;
  candidate.job.status = JobStatus145::Failed;
  candidate.job.failure_reason = reason;
  return detail::commit145(state, std::move(candidate));
}

// Advance the simulated preview by authored
// permille and simulated seconds. Reaching 1000
// permille lands in done. This moves preview
// numbers only; no texel is baked.
inline std::string advance_bake_preview145(
    State145* state, int delta_permille, double delta_s) {
  if (state == nullptr)
    return detail::err145("NullTarget", "advance_bake");
  if (state->job.status != JobStatus145::Baking)
    return detail::transition_refused145(*state, "advance");
  if (delta_permille < 1 || delta_permille > 1000 ||
      !detail::finite_in145(delta_s, 0.0,
                            kMaxEstimatedTotalS145))
    return detail::err145(
        "AdvanceOutOfRange",
        "delta_permille=" + std::to_string(delta_permille) +
            " delta_s=" + detail::num145(delta_s));
  State145 candidate = *state;
  candidate.job.progress_permille += delta_permille;
  candidate.job.elapsed_preview_s += delta_s;
  if (candidate.job.progress_permille >= 1000) {
    candidate.job.progress_permille = 1000;
    candidate.job.status = JobStatus145::Done;
  }
  return detail::commit145(state, std::move(candidate));
}

inline std::string claim_real_bake145() {
  return detail::err145("RealBakeNotDone", "lightbake145");
}
inline std::string claim_lighting_solve145() {
  return detail::err145("LightingSolveNotDone",
                        "lightbake145");
}
inline std::string claim_real_gpu145() {
  return detail::err145("RealGpuNotVerified",
                        "lightbake145");
}

inline std::string describe145(const State145& state) {
  const std::vector<ObjectRow145> rows =
      object_rows145(state);
  std::size_t too_low = 0;
  std::size_t too_high = 0;
  std::size_t no_uv = 0;
  std::size_t degenerate = 0;
  for (const ObjectRow145& row : rows) {
    if (row.too_low) ++too_low;
    if (row.too_high) ++too_high;
    if (row.no_uv) ++no_uv;
    if (row.degenerate_uv || row.degenerate_world)
      ++degenerate;
  }
  const JobRow145 job = job_row145(state);
  std::string out = "lightbake145 pages=";
  out += std::to_string(state.pages.size());
  out += " objects=" + std::to_string(state.objects.size());
  out += " too_low=" + std::to_string(too_low);
  out += " too_high=" + std::to_string(too_high);
  out += " no_uv=" + std::to_string(no_uv);
  out += " degenerate=" + std::to_string(degenerate);
  out += " job=" + job.status;
  char progress[64];
  std::snprintf(progress, sizeof(progress), " progress=%.1f%%",
                job.percent);
  out += progress;
  out += " simulated_preview_only=true";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " real_bake=NOT_DONE";
  out += " lighting_solve=NOT_DONE";
  out += " packing_solver=NOT_DONE";
  out += " mesh_import=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
// English copy matching the Lighting panel; drawn
// inside draw_lighting below the cascade split
// preview. Controls edit through the transactional
// API above; the canvas draws authored atlas pages
// with shelf-layout object blocks coloured by
// density status (preview drawing only, no packing
// is solved), and the tables draw the page rows,
// per-object density rows with too-low / too-high /
// no-UV / degenerate objects named per row, and the
// simulated bake preview job with its progress bar.

struct Probe145 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t page_count = 0;
  std::size_t object_count = 0;
  std::size_t too_low_count = 0;
  std::size_t too_high_count = 0;
  std::size_t no_uv_count = 0;
  std::size_t degenerate_count = 0;
  std::size_t overfull_page_count = 0;
  std::string job_status;
  int progress_permille = 0;
  double eta_s = -1.0;
  bool simulated_preview_only = true;
  std::vector<PageRow145> page_rows;
  std::vector<ObjectRow145> rows;
  JobRow145 job_row;
};

struct SectionResult145 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t page_rows_shown = 0;
};

namespace detail {
inline void apply_edit145(State145* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline ImU32 status_colour145(const ObjectRow145& row) {
  if (row.no_uv || row.degenerate_uv ||
      row.degenerate_world)
    return IM_COL32(220, 60, 200, 210);
  if (row.too_low) return IM_COL32(225, 70, 60, 210);
  if (row.too_high) return IM_COL32(90, 140, 235, 210);
  if (row.tier_below_recommended)
    return IM_COL32(235, 190, 70, 210);
  return IM_COL32(90, 200, 110, 200);
}
}  // namespace detail

inline SectionResult145 render_section145(
    State145* state, Probe145* probe = nullptr) {
  SectionResult145 result;
  Probe145 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe145();
  if (state == nullptr) {
    result.error = detail::err145("NullTarget",
                                  "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title =
      "Lightmap density / bake preview (simulated only)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Lightmap density / bake preview (simulated only)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Lighting; simulated_preview_only, "
      "real bake NOT_DONE, lighting solve NOT_DONE, "
      "real window NOT_VERIFIED)");

  // Authored demo / clear and the simulated job
  // transitions through the transactional API; a
  // refusal stands by name below.
  if (ImGui::SmallButton("Load Authored Demo"))
    detail::apply_edit145(
        state, load_demo145(state),
        "loaded authored demo (2 pages, 5 objects, "
        "nothing imported, nothing baked)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear"))
    detail::apply_edit145(state, clear145(state),
                          "cleared lightbake preview");
  ImGui::SameLine();
  if (ImGui::SmallButton("Queue Bake Preview"))
    detail::apply_edit145(
        state, queue_bake_preview145(state),
        "bake preview queued (simulated only)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Start"))
    detail::apply_edit145(
        state, start_bake_preview145(state),
        "bake preview baking (simulated only)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Pause"))
    detail::apply_edit145(state,
                          pause_bake_preview145(state),
                          "bake preview paused");
  ImGui::SameLine();
  if (ImGui::SmallButton("Resume"))
    detail::apply_edit145(state,
                          resume_bake_preview145(state),
                          "bake preview resumed");
  ImGui::SameLine();
  if (ImGui::SmallButton("Advance +10%"))
    detail::apply_edit145(
        state,
        advance_bake_preview145(
            state, 100, state->estimated_total_s / 10.0),
        "bake preview advanced (simulated numbers "
        "only)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Cancel"))
    detail::apply_edit145(state,
                          cancel_bake_preview145(state),
                          "bake preview cancelled");
  ImGui::SameLine();
  if (ImGui::SmallButton("Retry"))
    detail::apply_edit145(
        state, retry_bake_preview145(state),
        "bake preview re-queued (simulated only)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Simulate Failure"))
    detail::apply_edit145(
        state,
        fail_bake_preview145(state, "simulated_failure"),
        "bake preview failed (simulated)");

  float low = static_cast<float>(state->density_low_ratio);
  float high =
      static_cast<float>(state->density_high_ratio);
  ImGui::SetNextItemWidth(160.0f);
  const bool low_edited = ImGui::SliderFloat(
      "Density low ratio", &low, 0.1f, 1.0f, "%.3g");
  ImGui::SameLine();
  ImGui::SetNextItemWidth(160.0f);
  const bool high_edited = ImGui::SliderFloat(
      "Density high ratio", &high, 1.0f, 4.0f, "%.3g");
  if (low_edited || high_edited) {
    double new_low = static_cast<double>(low);
    double new_high = static_cast<double>(high);
    if (new_high <= new_low) new_high = new_low + 0.05;
    detail::apply_edit145(
        state,
        set_density_thresholds145(state, new_low, new_high),
        "density thresholds updated");
  }
  ImGui::SameLine();
  float estimated =
      static_cast<float>(state->estimated_total_s);
  ImGui::SetNextItemWidth(180.0f);
  if (ImGui::SliderFloat("Estimated total (simulated s)",
                         &estimated, 10.0f, 3600.0f,
                         "%.0f"))
    detail::apply_edit145(
        state,
        set_estimated_total145(
            state, static_cast<double>(estimated)),
        "estimated total updated (simulated)");
  ImGui::TextDisabled(
      "(%zu authored pages, %zu authored objects; "
      "density measured from authored areas, no mesh "
      "imported)",
      state->pages.size(), state->objects.size());

  const std::vector<ObjectRow145> rows =
      object_rows145(*state);
  const std::vector<PageRow145> page_rows =
      page_rows145(*state);
  const JobRow145 job = job_row145(*state);
  probe->rows = rows;
  probe->page_rows = page_rows;
  probe->job_row = job;
  probe->page_count = state->pages.size();
  probe->object_count = state->objects.size();
  probe->job_status = job.status;
  probe->progress_permille = job.progress_permille;
  probe->eta_s = job.eta_s;
  probe->simulated_preview_only =
      job.simulated_preview_only;
  for (const ObjectRow145& row : rows) {
    if (row.too_low) ++probe->too_low_count;
    if (row.too_high) ++probe->too_high_count;
    if (row.no_uv) ++probe->no_uv_count;
    if (row.degenerate_uv || row.degenerate_world)
      ++probe->degenerate_count;
  }
  for (const PageRow145& page_row : page_rows)
    if (page_row.overfull) ++probe->overfull_page_count;

  // Atlas canvas: authored pages as squares, object
  // blocks shelf-laid by sqrt(uv_area) and coloured
  // by density status. Preview drawing only; no
  // packing is solved (packing solver NOT_DONE).
  if (ImGui::BeginChild("##lightbake145_canvas",
                        ImVec2(0.0f, 330.0f), true,
                        ImGuiWindowFlags_NoScrollbar |
                            ImGuiWindowFlags_NoScrollWithMouse)) {
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float side = 250.0f;
    const std::size_t drawn_pages =
        std::min<std::size_t>(state->pages.size(), 3);
    for (std::size_t p = 0; p < drawn_pages; ++p) {
      const Page145& page = state->pages[p];
      const ImVec2 box_min(
          origin.x + 12.0f +
              static_cast<float>(p) * (side + 28.0f),
          origin.y + 30.0f);
      const ImVec2 box_max(box_min.x + side,
                           box_min.y + side);
      draw->AddRectFilled(box_min, box_max,
                          IM_COL32(28, 30, 38, 255));
      char page_label[128];
      std::snprintf(page_label, sizeof(page_label),
                    "%s tier %d occupancy %.3g", page.id.c_str(),
                    page.tier_px,
                    page_rows[p].uv_occupancy);
      draw->AddText(ImVec2(box_min.x, origin.y + 8.0f),
                    page_rows[p].overfull
                        ? IM_COL32(255, 120, 90, 255)
                        : IM_COL32(215, 218, 226, 255),
                    page_label);
      float cursor_x = box_min.x + 4.0f;
      float cursor_y = box_min.y + 4.0f;
      float row_height = 0.0f;
      int no_uv_chips = 0;
      for (const ObjectRow145& row : rows) {
        if (row.page_id != page.id) continue;
        if (row.no_uv || row.degenerate_uv) {
          const ImVec2 chip_min(
              box_min.x + 6.0f +
                  static_cast<float>(no_uv_chips) * 22.0f,
              box_max.y - 24.0f);
          draw->AddRectFilled(
              chip_min,
              ImVec2(chip_min.x + 18.0f, chip_min.y + 18.0f),
              IM_COL32(220, 60, 200, 230));
          ++no_uv_chips;
          continue;
        }
        const float block = static_cast<float>(
            std::sqrt(std::max(row.uv_area, 0.0)) *
            static_cast<double>(side - 8.0f));
        if (cursor_x + block > box_max.x - 4.0f &&
            cursor_x > box_min.x + 4.0f) {
          cursor_x = box_min.x + 4.0f;
          cursor_y += row_height + 4.0f;
          row_height = 0.0f;
        }
        if (cursor_y + block > box_max.y - 4.0f) continue;
        const ImVec2 block_min(cursor_x, cursor_y);
        const ImVec2 block_max(cursor_x + block,
                               cursor_y + block);
        draw->AddRectFilled(block_min, block_max,
                            detail::status_colour145(row));
        draw->AddRect(block_min, block_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        if (block > 44.0f)
          draw->AddText(
              ImVec2(block_min.x + 4.0f, block_min.y + 4.0f),
              IM_COL32(10, 12, 16, 255),
              row.object_id.c_str());
        cursor_x += block + 4.0f;
        row_height = std::max(row_height, block);
      }
      draw->AddRect(box_min, box_max,
                    page_rows[p].overfull
                        ? IM_COL32(255, 120, 90, 255)
                        : IM_COL32(200, 205, 220, 255),
                    0.0f, 0, 1.5f);
    }
    if (state->pages.empty())
      draw->AddText(
          ImVec2(origin.x + 12.0f, origin.y + 12.0f),
          IM_COL32(160, 165, 178, 255),
          "No authored atlas pages (none is invented); "
          "load the authored demo");
    const float legend_y = origin.y + 30.0f + side + 10.0f;
    draw->AddText(ImVec2(origin.x + 12.0f, legend_y),
                  IM_COL32(90, 200, 110, 255),
                  "green: density ok");
    draw->AddText(ImVec2(origin.x + 190.0f, legend_y),
                  IM_COL32(225, 90, 80, 255),
                  "red: density too low");
    draw->AddText(ImVec2(origin.x + 390.0f, legend_y),
                  IM_COL32(120, 165, 245, 255),
                  "blue: density too high");
    draw->AddText(ImVec2(origin.x + 590.0f, legend_y),
                  IM_COL32(235, 190, 70, 255),
                  "yellow: tier below recommended");
    draw->AddText(ImVec2(origin.x + 860.0f, legend_y),
                  IM_COL32(230, 90, 210, 255),
                  "magenta chip: no UV / degenerate");
  }
  ImGui::EndChild();

  // Page rows; overfull pages named per row.
  if (!page_rows.empty() &&
      ImGui::BeginTable("##lightbake145_pages", 7,
                        ImGuiTableFlags_Borders |
                            ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Page", ImGuiTableColumnFlags_WidthFixed, 130.0f);
    ImGui::TableSetupColumn(
        "Tier", ImGuiTableColumnFlags_WidthFixed, 70.0f);
    ImGui::TableSetupColumn(
        "Objects", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "UV occupancy", ImGuiTableColumnFlags_WidthFixed,
        120.0f);
    ImGui::TableSetupColumn(
        "Free", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Allocated texels",
        ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const PageRow145& page_row : page_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(page_row.page_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%d", page_row.tier_px);
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%zu", page_row.object_count);
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%.4g", page_row.uv_occupancy);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%.4g", page_row.free_fraction);
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%.6g", page_row.allocated_texels);
      ImGui::TableSetColumnIndex(6);
      if (page_row.status == "ok") {
        ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                           "ok");
      } else {
        ImGui::PushStyleColor(ImGuiCol_Text,
                              ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
        ImGui::TextWrapped("%s", page_row.status.c_str());
        ImGui::PopStyleColor();
      }
      ++result.page_rows_shown;
    }
    ImGui::EndTable();
  }

  // Per-object density rows; too-low / too-high /
  // no-UV / degenerate objects named per row, with
  // withheld values shown as withheld.
  if (rows.empty()) {
    ImGui::TextDisabled(
        "No lightbake objects; load the authored demo "
        "above (none is invented)");
  } else if (ImGui::BeginTable(
                 "##lightbake145_rows", 11,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Object", ImGuiTableColumnFlags_WidthFixed, 130.0f);
    ImGui::TableSetupColumn(
        "Page", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "UV area", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "World m2", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Target texel/m", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Tier", ImGuiTableColumnFlags_WidthFixed, 60.0f);
    ImGui::TableSetupColumn(
        "Effective texel/m",
        ImGuiTableColumnFlags_WidthFixed, 130.0f);
    ImGui::TableSetupColumn(
        "Ratio", ImGuiTableColumnFlags_WidthFixed, 70.0f);
    ImGui::TableSetupColumn(
        "Required UV", ImGuiTableColumnFlags_WidthFixed,
        100.0f);
    ImGui::TableSetupColumn(
        "Rec. tier", ImGuiTableColumnFlags_WidthFixed,
        80.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const ObjectRow145& row : rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.object_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.page_id.c_str());
      ImGui::TableSetColumnIndex(2);
      if (row.has_uv)
        ImGui::Text("%.4g", row.uv_area);
      else
        ImGui::TextDisabled("no UV");
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%.4g", row.world_area_m2);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%.4g", row.target_density);
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%d", row.tier_px);
      ImGui::TableSetColumnIndex(6);
      if (row.effective_density >= 0.0)
        ImGui::Text("%.4g", row.effective_density);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(7);
      if (row.density_ratio >= 0.0)
        ImGui::Text("%.4g", row.density_ratio);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(8);
      if (row.required_uv_fraction >= 0.0)
        ImGui::Text("%.4g", row.required_uv_fraction);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(9);
      if (row.recommended_tier_px >= 0)
        ImGui::Text("%d", row.recommended_tier_px);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(10);
      if (row.status == "ok") {
        ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                           "ok");
      } else {
        ImGui::PushStyleColor(ImGuiCol_Text,
                              ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
        ImGui::TextWrapped("%s", row.status.c_str());
        ImGui::PopStyleColor();
      }
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Simulated bake preview job: status, progress
  // bar, ETA estimate or withheld, attempt, and
  // the objects blocking queueing, named.
  ImGui::TextUnformatted("Bake preview job");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(simulated_preview_only=true; real bake "
      "NOT_DONE, lighting solve NOT_DONE)");
  char progress_label[128];
  std::snprintf(progress_label, sizeof(progress_label),
                "%s %.1f%% attempt %d", job.status.c_str(),
                job.percent, job.attempt);
  ImGui::ProgressBar(
      static_cast<float>(job.progress_permille) / 1000.0f,
      ImVec2(460.0f, 0.0f), progress_label);
  ImGui::SameLine();
  if (job.eta_s >= 0.0)
    ImGui::Text("ETA estimate %.4g simulated s", job.eta_s);
  else
    ImGui::TextDisabled("ETA withheld");
  ImGui::TextDisabled("%s", job.status_line.c_str());
  if (!job.blocked_object_ids.empty()) {
    std::string blocked = "queue blocked by:";
    for (const std::string& id : job.blocked_object_ids)
      blocked += " " + id;
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", blocked.c_str());
    ImGui::PopStyleColor();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::TextDisabled("%s", state->last_status.c_str());
  }
  probe->footer = describe145(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::lightbake145
