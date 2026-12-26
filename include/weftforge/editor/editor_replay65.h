#pragma once

// Shuttleforge editor step 15 (sixty-fifth cut,
// 2026-12-26): replay / photo-mode panel, data
// layer. A replay timeline (duration, tick rate,
// trim range, playback speed, looping) carries
// named bookmarks; photo settings carry exposure
// compensation, aperture, shutter speed, ISO, focal
// length, focus distance, scene light, composition
// grid and capture resolution / aspect. Every field
// is range-checked and cross-field contradictions
// are refused by name: a bookmark outside the
// timeline, an inverted trim range, slow motion on
// a low tick rate, an exposure triangle that cannot
// match the authored scene light, a resolution that
// does not match its aspect ratio, a composition
// grid with no opacity (or opacity with no grid),
// and a focus distance inside the lens' minimum.
// Edits are transactional: a refused edit leaves
// the panel untouched. preview_at deterministically
// maps a timeline position to a frame index,
// progress and nearest bookmark for authoring only.
//
// Caliber, in plain fields: executed=false and
// captured=false everywhere. Nothing here plays a
// replay, moves a camera, captures an image, or
// writes files; play and capture are refused by
// name. Header-only; real-window panel rendering,
// real replay execution and real photo capture
// NOT_VERIFIED.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace wf::editor::replay65 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealReplayVerified = false;
inline constexpr bool kRealCaptureVerified = false;
inline constexpr std::size_t kMaxBookmarks = 1024;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxLabelBytes = 128;
inline constexpr double kMaxDurationSeconds = 86400.0;
inline constexpr std::uint32_t kMinTickRateHz = 1;
inline constexpr std::uint32_t kMaxTickRateHz = 1000;
inline constexpr float kMinPlaybackSpeed = 0.05f;
inline constexpr float kMaxPlaybackSpeed = 16.0f;
// Slow motion below half speed needs enough source
// frames to stay smooth; authoring gate only.
inline constexpr std::uint32_t kSlowMotionMinTickRateHz = 60;
inline constexpr float kMinExposureEv = -5.0f;
inline constexpr float kMaxExposureEv = 5.0f;
inline constexpr float kMinApertureF = 0.95f;
inline constexpr float kMaxApertureF = 32.0f;
inline constexpr double kMinShutterSeconds = 1.0 / 16000.0;
inline constexpr double kMaxShutterSeconds = 60.0;
inline constexpr std::uint32_t kMinIso = 25;
inline constexpr std::uint32_t kMaxIso = 409600;
inline constexpr float kMinFocalLengthMm = 8.0f;
inline constexpr float kMaxFocalLengthMm = 1200.0f;
inline constexpr float kMaxFocusDistanceM = 10000.0f;
inline constexpr std::uint32_t kMinResolutionPx = 16;
inline constexpr std::uint32_t kMaxResolutionPx = 16384;

enum class SceneLight { Daylight, Dusk, Night, Indoor };

inline const char* scene_light_name(SceneLight light) {
  switch (light) {
    case SceneLight::Daylight: return "daylight";
    case SceneLight::Dusk: return "dusk";
    case SceneLight::Night: return "night";
    case SceneLight::Indoor: return "indoor";
  }
  return "unknown";
}

// Target exposure-value band (EV at ISO 100) each
// authored scene light implies. The exposure
// triangle must land inside the band, widened by
// the authored exposure compensation.
inline void ev_band(SceneLight light, float* lo, float* hi) {
  switch (light) {
    case SceneLight::Daylight: *lo = 11.0f; *hi = 17.0f; return;
    case SceneLight::Dusk: *lo = 5.0f; *hi = 12.0f; return;
    case SceneLight::Night: *lo = -3.0f; *hi = 6.0f; return;
    case SceneLight::Indoor: *lo = 3.0f; *hi = 11.0f; return;
  }
  *lo = 0.0f;
  *hi = 0.0f;
}

enum class CompositionGrid {
  None,
  RuleOfThirds,
  GoldenRatio,
  Center,
  Diagonal,
};

inline const char* composition_grid_name(CompositionGrid grid) {
  switch (grid) {
    case CompositionGrid::None: return "none";
    case CompositionGrid::RuleOfThirds: return "rule_of_thirds";
    case CompositionGrid::GoldenRatio: return "golden_ratio";
    case CompositionGrid::Center: return "center";
    case CompositionGrid::Diagonal: return "diagonal";
  }
  return "unknown";
}

enum class AspectRatio { Square, FourThree, ThreeTwo, SixteenNine, Portrait };

inline const char* aspect_ratio_name(AspectRatio aspect) {
  switch (aspect) {
    case AspectRatio::Square: return "1:1";
    case AspectRatio::FourThree: return "4:3";
    case AspectRatio::ThreeTwo: return "3:2";
    case AspectRatio::SixteenNine: return "16:9";
    case AspectRatio::Portrait: return "9:16";
  }
  return "unknown";
}

inline double aspect_ratio_value(AspectRatio aspect) {
  switch (aspect) {
    case AspectRatio::Square: return 1.0;
    case AspectRatio::FourThree: return 4.0 / 3.0;
    case AspectRatio::ThreeTwo: return 3.0 / 2.0;
    case AspectRatio::SixteenNine: return 16.0 / 9.0;
    case AspectRatio::Portrait: return 9.0 / 16.0;
  }
  return 0.0;
}

struct ReplaySettings {
  double duration_seconds = 120.0;
  std::uint32_t tick_rate_hz = 60;
  // Trim range within [0, duration]; end must be
  // after start.
  double trim_start_seconds = 0.0;
  double trim_end_seconds = 120.0;
  float playback_speed = 1.0f;
  bool loop = false;
  bool operator==(const ReplaySettings& o) const {
    return duration_seconds == o.duration_seconds &&
           tick_rate_hz == o.tick_rate_hz &&
           trim_start_seconds == o.trim_start_seconds &&
           trim_end_seconds == o.trim_end_seconds &&
           playback_speed == o.playback_speed && loop == o.loop;
  }
};

struct Bookmark {
  std::string id;
  double time_seconds = 0.0;
  std::string label;
  bool operator==(const Bookmark& o) const {
    return id == o.id && time_seconds == o.time_seconds &&
           label == o.label;
  }
};

struct PhotoSettings {
  // Exposure compensation, EV in [-5, 5].
  float exposure_ev = 0.0f;
  float aperture_f = 8.0f;
  double shutter_seconds = 1.0 / 250.0;
  std::uint32_t iso = 100;
  float focal_length_mm = 50.0f;
  float focus_distance_m = 10.0f;
  SceneLight scene_light = SceneLight::Daylight;
  CompositionGrid grid = CompositionGrid::RuleOfThirds;
  // Grid overlay opacity in [0, 1]; must be 0 when
  // grid is None and above 0 otherwise.
  float grid_opacity = 0.5f;
  AspectRatio aspect = AspectRatio::SixteenNine;
  std::uint32_t resolution_width_px = 3840;
  std::uint32_t resolution_height_px = 2160;
  bool operator==(const PhotoSettings& o) const {
    return exposure_ev == o.exposure_ev &&
           aperture_f == o.aperture_f &&
           shutter_seconds == o.shutter_seconds && iso == o.iso &&
           focal_length_mm == o.focal_length_mm &&
           focus_distance_m == o.focus_distance_m &&
           scene_light == o.scene_light && grid == o.grid &&
           grid_opacity == o.grid_opacity && aspect == o.aspect &&
           resolution_width_px == o.resolution_width_px &&
           resolution_height_px == o.resolution_height_px;
  }
};

struct ReplayPanel {
  ReplaySettings replay;
  std::vector<Bookmark> bookmarks;
  PhotoSettings photo;
  // Plain caliber: authoring data only; no replay
  // has played and no photo has been captured.
  bool executed = false;
  bool captured = false;
  const Bookmark* find_bookmark(const std::string& id) const {
    for (const Bookmark& entry : bookmarks)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const ReplayPanel& o) const {
    return replay == o.replay && bookmarks == o.bookmarks &&
           photo == o.photo && executed == o.executed &&
           captured == o.captured;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool valid_label(const std::string& label) {
  if (label.empty() || label.size() > kMaxLabelBytes)
    return false;
  for (unsigned char c : label)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::string fmt(double value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g", value);
  return buf;
}
}  // namespace detail

// Exposure value of the authored triangle at ISO
// 100: log2(N^2 / t) - log2(iso / 100), shifted by
// the exposure compensation. Arithmetic only.
inline float exposure_value(const PhotoSettings& photo) {
  if (!(photo.aperture_f > 0.0f) ||
      !(photo.shutter_seconds > 0.0) || photo.iso == 0 ||
      !std::isfinite(photo.aperture_f) ||
      !std::isfinite(photo.shutter_seconds) ||
      !std::isfinite(photo.exposure_ev))
    return 0.0f;
  const double ev =
      std::log2(static_cast<double>(photo.aperture_f) *
                photo.aperture_f / photo.shutter_seconds) -
      std::log2(static_cast<double>(photo.iso) / 100.0) -
      photo.exposure_ev;
  return static_cast<float>(ev);
}

// Minimum focus distance authoring rule: a tenth of
// a metre per 10 mm of focal length.
inline float min_focus_distance_m(const PhotoSettings& photo) {
  return photo.focal_length_mm / 100.0f;
}

inline std::string validate_replay(const ReplaySettings& replay) {
  if (!std::isfinite(replay.duration_seconds) ||
      replay.duration_seconds <= 0.0 ||
      replay.duration_seconds > kMaxDurationSeconds)
    return "ReplayFieldOutOfRange:duration_seconds=" +
           detail::fmt(replay.duration_seconds) + ":range=0.." +
           detail::fmt(kMaxDurationSeconds) +
           ":exclusive_low=true";
  if (replay.tick_rate_hz < kMinTickRateHz ||
      replay.tick_rate_hz > kMaxTickRateHz)
    return "ReplayFieldOutOfRange:tick_rate_hz=" +
           std::to_string(replay.tick_rate_hz) + ":range=" +
           std::to_string(kMinTickRateHz) + ".." +
           std::to_string(kMaxTickRateHz);
  if (!std::isfinite(replay.trim_start_seconds) ||
      replay.trim_start_seconds < 0.0 ||
      replay.trim_start_seconds > replay.duration_seconds)
    return "ReplayTrimOutOfRange:trim_start_seconds=" +
           detail::fmt(replay.trim_start_seconds) +
           ":duration_seconds=" +
           detail::fmt(replay.duration_seconds);
  if (!std::isfinite(replay.trim_end_seconds) ||
      replay.trim_end_seconds < 0.0 ||
      replay.trim_end_seconds > replay.duration_seconds)
    return "ReplayTrimOutOfRange:trim_end_seconds=" +
           detail::fmt(replay.trim_end_seconds) +
           ":duration_seconds=" +
           detail::fmt(replay.duration_seconds);
  if (replay.trim_end_seconds <= replay.trim_start_seconds)
    return "ReplayTrimInverted:trim_start_seconds=" +
           detail::fmt(replay.trim_start_seconds) +
           ":trim_end_seconds=" +
           detail::fmt(replay.trim_end_seconds);
  if (!std::isfinite(replay.playback_speed) ||
      replay.playback_speed < kMinPlaybackSpeed ||
      replay.playback_speed > kMaxPlaybackSpeed)
    return "ReplayFieldOutOfRange:playback_speed=" +
           detail::fmt(replay.playback_speed) + ":range=" +
           detail::fmt(kMinPlaybackSpeed) + ".." +
           detail::fmt(kMaxPlaybackSpeed);
  if (replay.playback_speed < 0.5f &&
      replay.tick_rate_hz < kSlowMotionMinTickRateHz)
    return "ReplaySlowMotionTickRateTooLow:playback_speed=" +
           detail::fmt(replay.playback_speed) +
           ":tick_rate_hz=" +
           std::to_string(replay.tick_rate_hz) + ":min=" +
           std::to_string(kSlowMotionMinTickRateHz);
  return "";
}

inline std::string validate_bookmark(const Bookmark& bookmark,
                                     const ReplaySettings& replay) {
  if (!detail::valid_id(bookmark.id))
    return "ReplayBookmarkIdInvalid:id=" + bookmark.id;
  const std::string where = "bookmark_id=" + bookmark.id;
  if (!detail::valid_label(bookmark.label))
    return "ReplayBookmarkLabelInvalid:" + where +
           ":label_bytes=" + std::to_string(bookmark.label.size()) +
           ":max=" + std::to_string(kMaxLabelBytes);
  if (!std::isfinite(bookmark.time_seconds) ||
      bookmark.time_seconds < 0.0 ||
      bookmark.time_seconds > replay.duration_seconds)
    return "ReplayBookmarkTimeOutOfRange:" + where +
           ":time_seconds=" + detail::fmt(bookmark.time_seconds) +
           ":duration_seconds=" +
           detail::fmt(replay.duration_seconds);
  return "";
}

inline std::string validate_photo(const PhotoSettings& photo) {
  const auto range_f = [](const char* name, float value, float lo,
                          float hi) {
    if (std::isfinite(value) && value >= lo && value <= hi)
      return std::string();
    return std::string("PhotoFieldOutOfRange:") + name + "=" +
           detail::fmt(value) + ":range=" + detail::fmt(lo) +
           ".." + detail::fmt(hi);
  };
  std::string err;
  if (!(err = range_f("exposure_ev", photo.exposure_ev,
                      kMinExposureEv, kMaxExposureEv))
           .empty())
    return err;
  if (!(err = range_f("aperture_f", photo.aperture_f,
                      kMinApertureF, kMaxApertureF))
           .empty())
    return err;
  if (!std::isfinite(photo.shutter_seconds) ||
      photo.shutter_seconds < kMinShutterSeconds ||
      photo.shutter_seconds > kMaxShutterSeconds)
    return "PhotoFieldOutOfRange:shutter_seconds=" +
           detail::fmt(photo.shutter_seconds) + ":range=" +
           detail::fmt(kMinShutterSeconds) + ".." +
           detail::fmt(kMaxShutterSeconds);
  if (photo.iso < kMinIso || photo.iso > kMaxIso)
    return "PhotoFieldOutOfRange:iso=" +
           std::to_string(photo.iso) + ":range=" +
           std::to_string(kMinIso) + ".." +
           std::to_string(kMaxIso);
  if (!(err = range_f("focal_length_mm", photo.focal_length_mm,
                      kMinFocalLengthMm, kMaxFocalLengthMm))
           .empty())
    return err;
  if (!(err = range_f("focus_distance_m", photo.focus_distance_m,
                      0.0f, kMaxFocusDistanceM))
           .empty())
    return err;
  if (!(err = range_f("grid_opacity", photo.grid_opacity, 0.0f,
                      1.0f))
           .empty())
    return err;
  if (photo.resolution_width_px < kMinResolutionPx ||
      photo.resolution_width_px > kMaxResolutionPx)
    return "PhotoFieldOutOfRange:resolution_width_px=" +
           std::to_string(photo.resolution_width_px) +
           ":range=" + std::to_string(kMinResolutionPx) + ".." +
           std::to_string(kMaxResolutionPx);
  if (photo.resolution_height_px < kMinResolutionPx ||
      photo.resolution_height_px > kMaxResolutionPx)
    return "PhotoFieldOutOfRange:resolution_height_px=" +
           std::to_string(photo.resolution_height_px) +
           ":range=" + std::to_string(kMinResolutionPx) + ".." +
           std::to_string(kMaxResolutionPx);
  // Cross-field contradictions, refused by name.
  float ev_lo = 0.0f, ev_hi = 0.0f;
  ev_band(photo.scene_light, &ev_lo, &ev_hi);
  const float ev = exposure_value(photo);
  if (ev < ev_lo || ev > ev_hi)
    return "PhotoExposureLightMismatch:scene_light=" +
           std::string(scene_light_name(photo.scene_light)) +
           ":exposure_value=" + detail::fmt(ev) +
           ":ev_band=" + detail::fmt(ev_lo) + ".." +
           detail::fmt(ev_hi) + ":aperture_f=" +
           detail::fmt(photo.aperture_f) + ":shutter_seconds=" +
           detail::fmt(photo.shutter_seconds) + ":iso=" +
           std::to_string(photo.iso);
  const double actual =
      static_cast<double>(photo.resolution_width_px) /
      photo.resolution_height_px;
  const double expected = aspect_ratio_value(photo.aspect);
  if (std::fabs(actual - expected) > 0.01)
    return "PhotoAspectResolutionMismatch:aspect=" +
           std::string(aspect_ratio_name(photo.aspect)) +
           ":resolution=" +
           std::to_string(photo.resolution_width_px) + "x" +
           std::to_string(photo.resolution_height_px) +
           ":actual_ratio=" + detail::fmt(actual);
  if (photo.grid == CompositionGrid::None &&
      photo.grid_opacity > 0.0f)
    return "PhotoGridOpacityContradiction:grid=none"
           ":grid_opacity=" +
           detail::fmt(photo.grid_opacity) + ":expected=0";
  if (photo.grid != CompositionGrid::None &&
      photo.grid_opacity <= 0.0f)
    return "PhotoGridOpacityContradiction:grid=" +
           std::string(composition_grid_name(photo.grid)) +
           ":grid_opacity=" + detail::fmt(photo.grid_opacity) +
           ":expected=>0";
  if (photo.focus_distance_m < min_focus_distance_m(photo))
    return "PhotoFocusInsideMinimum:focal_length_mm=" +
           detail::fmt(photo.focal_length_mm) +
           ":focus_distance_m=" +
           detail::fmt(photo.focus_distance_m) +
           ":min_focus_distance_m=" +
           detail::fmt(min_focus_distance_m(photo));
  return "";
}

inline std::string validate_panel(const ReplayPanel& panel) {
  if (panel.executed)
    return "ReplayExecutedInDataLayer:executed=true:"
           "expected=false";
  if (panel.captured)
    return "PhotoCapturedInDataLayer:captured=true:"
           "expected=false";
  std::string err = validate_replay(panel.replay);
  if (!err.empty()) return err;
  err = validate_photo(panel.photo);
  if (!err.empty()) return err;
  if (panel.bookmarks.size() > kMaxBookmarks)
    return "ReplayBookmarkCountInvalid:count=" +
           std::to_string(panel.bookmarks.size()) + ":max=" +
           std::to_string(kMaxBookmarks);
  for (std::size_t i = 0; i < panel.bookmarks.size(); ++i) {
    err = validate_bookmark(panel.bookmarks[i], panel.replay);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.bookmarks.size(); ++j) {
      if (panel.bookmarks[j].id == panel.bookmarks[i].id)
        return "ReplayBookmarkIdDuplicate:id=" +
               panel.bookmarks[i].id;
      if (panel.bookmarks[j].time_seconds ==
          panel.bookmarks[i].time_seconds)
        return "ReplayBookmarkTimeDuplicate:bookmark_id=" +
               panel.bookmarks[i].id + ":other_id=" +
               panel.bookmarks[j].id + ":time_seconds=" +
               detail::fmt(panel.bookmarks[i].time_seconds);
    }
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_replay(ReplayPanel* panel,
                              const ReplaySettings& replay) {
  ReplayPanel next = *panel;
  next.replay = replay;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_photo(ReplayPanel* panel,
                             const PhotoSettings& photo) {
  ReplayPanel next = *panel;
  next.photo = photo;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_bookmark(ReplayPanel* panel,
                                const Bookmark& bookmark) {
  ReplayPanel next = *panel;
  next.bookmarks.push_back(bookmark);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_bookmark(ReplayPanel* panel,
                                   const Bookmark& bookmark) {
  ReplayPanel next = *panel;
  bool found = false;
  for (Bookmark& entry : next.bookmarks)
    if (entry.id == bookmark.id) {
      entry = bookmark;
      found = true;
    }
  if (!found) return "ReplayBookmarkUnknown:id=" + bookmark.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_bookmark(ReplayPanel* panel,
                                   const std::string& id) {
  if (panel->find_bookmark(id) == nullptr)
    return "ReplayBookmarkUnknown:id=" + id;
  ReplayPanel next = *panel;
  std::vector<Bookmark> kept;
  for (const Bookmark& entry : next.bookmarks)
    if (entry.id != id) kept.push_back(entry);
  next.bookmarks = kept;
  *panel = next;
  return "";
}

struct TimelinePreview {
  std::string error;
  double time_seconds = 0.0;
  std::uint64_t frame_index = 0;
  std::uint64_t total_frames = 0;
  // Position inside the trim range, in [0, 1];
  // positions outside the trim are refused by name.
  double trim_progress = 0.0;
  // Wall-clock seconds to reach this point from the
  // trim start at the authored playback speed.
  double wall_seconds_from_trim_start = 0.0;
  std::string nearest_bookmark_id;
  double nearest_bookmark_distance_seconds = 0.0;
  // Preview only: nothing has played or been captured.
  bool executed = false;
  bool captured = false;
  bool ok() const { return error.empty(); }
};

// Deterministic timeline preview: frame index is
// floor(time * tick_rate), total frames cover the
// whole duration, nearest bookmark ties break to the
// earlier authored bookmark.
inline TimelinePreview preview_at(const ReplayPanel& panel,
                                  double time_seconds) {
  TimelinePreview preview;
  preview.time_seconds = time_seconds;
  const std::string err = validate_panel(panel);
  if (!err.empty()) {
    preview.error = err;
    return preview;
  }
  if (!std::isfinite(time_seconds) || time_seconds < 0.0 ||
      time_seconds > panel.replay.duration_seconds) {
    preview.error = "ReplayPreviewTimeOutOfRange:time_seconds=" +
                    detail::fmt(time_seconds) +
                    ":duration_seconds=" +
                    detail::fmt(panel.replay.duration_seconds);
    return preview;
  }
  if (time_seconds < panel.replay.trim_start_seconds ||
      time_seconds > panel.replay.trim_end_seconds) {
    preview.error = "ReplayPreviewOutsideTrim:time_seconds=" +
                    detail::fmt(time_seconds) + ":trim=" +
                    detail::fmt(panel.replay.trim_start_seconds) +
                    ".." +
                    detail::fmt(panel.replay.trim_end_seconds);
    return preview;
  }
  preview.frame_index = static_cast<std::uint64_t>(
      std::floor(time_seconds * panel.replay.tick_rate_hz));
  preview.total_frames = static_cast<std::uint64_t>(std::floor(
      panel.replay.duration_seconds * panel.replay.tick_rate_hz));
  const double trim_span = panel.replay.trim_end_seconds -
                           panel.replay.trim_start_seconds;
  preview.trim_progress =
      (time_seconds - panel.replay.trim_start_seconds) /
      trim_span;
  preview.wall_seconds_from_trim_start =
      (time_seconds - panel.replay.trim_start_seconds) /
      panel.replay.playback_speed;
  bool have_nearest = false;
  for (const Bookmark& bookmark : panel.bookmarks) {
    const double distance =
        std::fabs(bookmark.time_seconds - time_seconds);
    if (!have_nearest ||
        distance < preview.nearest_bookmark_distance_seconds) {
      have_nearest = true;
      preview.nearest_bookmark_id = bookmark.id;
      preview.nearest_bookmark_distance_seconds = distance;
    }
  }
  return preview;
}

// Playing a replay / capturing a photo is outside
// the data layer and is refused by name.
inline std::string play(const ReplayPanel& panel) {
  return "ReplayPlayRefused:executed=" +
         std::string(panel.executed ? "true" : "false") +
         ":bookmarks=" + std::to_string(panel.bookmarks.size()) +
         ":real_replay=NOT_VERIFIED";
}
inline std::string capture(const ReplayPanel& panel) {
  return "PhotoCaptureRefused:captured=" +
         std::string(panel.captured ? "true" : "false") +
         ":resolution=" +
         std::to_string(panel.photo.resolution_width_px) + "x" +
         std::to_string(panel.photo.resolution_height_px) +
         ":real_capture=NOT_VERIFIED";
}

inline std::string describe_panel(const ReplayPanel& panel) {
  return "ReplayPanel duration_seconds=" +
         detail::fmt(panel.replay.duration_seconds) +
         " tick_rate_hz=" +
         std::to_string(panel.replay.tick_rate_hz) +
         " playback_speed=" +
         detail::fmt(panel.replay.playback_speed) +
         " bookmarks=" + std::to_string(panel.bookmarks.size()) +
         " scene_light=" +
         scene_light_name(panel.photo.scene_light) +
         " exposure_value=" +
         detail::fmt(exposure_value(panel.photo)) +
         " grid=" + composition_grid_name(panel.photo.grid) +
         " aspect=" + aspect_ratio_name(panel.photo.aspect) +
         " executed=false captured=false"
         " real_window=NOT_VERIFIED"
         " real_replay=NOT_VERIFIED"
         " real_capture=NOT_VERIFIED";
}

}  // namespace wf::editor::replay65
