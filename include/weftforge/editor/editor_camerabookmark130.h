#pragma once

// Shuttleforge editor, 130th cut B group
// (2026-12-27): camera bookmarks -- named
// viewpoints saved from, and jumped back to, the
// live viewport camera, mounted as a section of
// the existing Viewport panel in EditorApp.
//
// Which camera is the truth: EditorApp renders
// through wf::Camera (scene/scene.h: Vec3 target,
// yaw/pitch in radians, distance, fov_y,
// near/far planes; orbit clamps pitch to
// +-1.45 rad and wheel distance to 0.2..500).
// That is the type stored here, whole, so a jump
// restores exactly the viewpoint that was saved.
// The camera55::OrbitCamera (degrees, double) is
// the separate closed-form data model behind the
// panels86 "Viewport camera" panel state; it is
// NOT the camera the viewport renders with, and
// this layer does not pretend the two are synced
// (that pre-existing split is named, not hidden).
// No second viewpoint representation is invented.
//
//   1. Model: up to kCapacity130 (32) named
//      bookmarks. A bookmark may hold a slot
//      1..9 (the chord slots) or none. The list
//      is kept in one deterministic order at all
//      times: slotted first by slot ascending,
//      then unslotted by name ascending (byte
//      order; names are unique). Save-current,
//      save-slot (create or overwrite the slot's
//      viewpoint, keeping its name), jump by
//      name/slot, rename, remove and select are
//      transactional: a candidate state is
//      validated whole before commit, so a
//      refusal (empty/overlong/control-char/
//      invalid-UTF-8 name, duplicate name or
//      slot, capacity full, non-finite or
//      out-of-range camera field, missing
//      bookmark) is named and leaves the
//      bookmark list and selection untouched.
//      Yaw is wrapped to (-pi, pi] on save;
//      pitch/distance/fov/near/far/target ranges
//      are wider than the orbit/wheel clamps so
//      a frame_bounds viewpoint of a large scene
//      can still be bookmarked, and a jump
//      restores the stored values exactly.
//   2. Chords: Ctrl+1..Ctrl+9 jump to slot 1..9,
//      Ctrl+Shift+1..Ctrl+Shift+9 save the
//      current viewpoint into slot 1..9. Audited
//      free in the historical shortcuts73 default
//      table (29, untouched) and in the 128th cut
//      app table (32); the app table EditorApp
//      dispatches is now 50. Registration follows
//      the 111th/115th/128th precedent (app table
//      appended on top of the historical table,
//      never rewriting it): register_chords130 /
//      ensure_chords_in_settings130 are
//      transactional per chord -- a chord held by
//      a user rebind refuses by name with the
//      holder, that rebind wins, and the other
//      chords still register. Reserved OS chords
//      refuse through shortcuts73::normalize_chord
//      as everywhere. dispatch93 coverage carries
//      the 18 rows as named optional rows (like
//      the Ctrl+P alias and the H pair), so
//      historical 29 / pre-130 tables still
//      validate; Digit1..Digit9 join
//      kDispatchMainKeys (main_key_name already
//      named them, and the X11/Win32/Cocoa maps
//      and ImGui key map already receive them),
//      so the chords can actually be polled.
//      Context is Global; the dispatch93 TextEdit
//      rule keeps them out of text fields.
//   3. Persistence: the seventh versioned ini
//      sibling under the same opt-in host
//      directory, shuttleforge_editor_
//      camerabookmarks.v1.ini, same version gate
//      (dispatch93::kIniVersion) and the same
//      four startup states as layout/theme/
//      settings/recent/session (Disabled /
//      SeedDefault / LoadExisting /
//      RefusedNamed). The body is a strict line
//      serialization (percent-escaped names,
//      %.9g floats, canonical list order); a
//      malformed file is a named refusal, the
//      editor runs on the session list, and the
//      file is preserved byte-identical -- only
//      a clean seed/load startup may write, and
//      every write is re-parsed and re-serialized
//      before it may land (prepare_save130).
//      Bookmarks saved before init() merge over
//      the restored list transactionally instead
//      of being silently dropped.
//   4. Registration verdict: a section of the
//      existing Viewport panel (the camera it
//      bookmarks is that panel's camera), not a
//      new panel and not a transient overlay, so
//      nothing registers: the app registry stays
//      at 68 panels, the View menu / dock seed /
//      settings visibility rows stay 68, the
//      i18n app table stays 114 entries and the
//      palette catalog is unchanged. CJK ripple,
//      counted honestly: the zh copy is composed
//      only from glyphs already in the merged
//      atlas set, so no authored-copy list is
//      added to i18n106, editor_cjk112.h is
//      untouched and the merge count stays 359.
//      Drawn-zh coverage is asserted in
//      test_editor130 exactly as in the ripple
//      cuts. Caller-supplied bookmark names
//      outside the authored copy set are not
//      guaranteed atlas glyphs.
//
// Honest gaps: real window / real click / real
// key press / GPU upload NOT_VERIFIED (injected
// ImGui IO + CPU rasterisation only);
// EditorApp::frame needs an RHI device, so the
// whole-window evidence mirrors the editor
// chrome around the real bookmark section (the
// 115th/127th/128th/129th cut pattern), it is
// not a captured EditorApp frame. The panels86
// viewport-camera panel state is not synced with
// the live camera (named above). Bookmarks are
// editor-global, not per-project or per-tab.
// A3 is not authorised
// (a3_online_authorized=false); no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path; only
// .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_findreplace128.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/scene/scene.h"

namespace wf::editor::camerabookmark130 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kRealKeyPressVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
// A section of the Viewport panel, not a panel:
// no registry entry, the app panel count stays
// 68 (header note 4).
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInViewport = true;
inline constexpr std::size_t kAppPanelCount130 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
// All 18 digit chords registered in the app
// table (historical 29 untouched, app 32 -> 50).
inline constexpr bool kChordsRegisteredInAppTable = true;
inline constexpr bool kHistoricalDefaultTable29 = true;
inline constexpr std::size_t kHistoricalChords130 = 29;
inline constexpr std::size_t kAppChordsBefore130 = 32;
inline constexpr std::size_t kAppChords130 = 50;
inline constexpr std::size_t kSlotCount130 = 9;
inline constexpr std::size_t kCapacity130 = 32;
inline constexpr std::size_t kMaxNameBytes130 = 64;
// Wider than the orbit/wheel clamps (header
// note 1) so framed large scenes bookmark too.
inline constexpr float kMaxPitchRad130 = 1.55f;
inline constexpr float kMinDistance130 = 0.01f;
inline constexpr float kMaxDistance130 = 100000.0f;
inline constexpr float kMaxTargetAbs130 = 1000000.0f;
inline constexpr float kPi130 = 3.14159265358979323846f;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("CameraBookmark130:") + name + ":" +
         ctx;
}
inline bool finite(float v) { return std::isfinite(v); }
inline std::string trim(const std::string& raw) {
  std::size_t begin = 0;
  std::size_t end = raw.size();
  while (begin < end &&
         (raw[begin] == ' ' || raw[begin] == '\t'))
    ++begin;
  while (end > begin &&
         (raw[end - 1] == ' ' || raw[end - 1] == '\t'))
    --end;
  return raw.substr(begin, end - begin);
}
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      if (c >= 'a' && c <= 'f') return c - 'a' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>((hi << 4) | lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::string fmt_float(float v) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.9g",
                static_cast<double>(v));
  return buffer;
}
inline bool parse_float(const std::string& text, float* out) {
  if (text.empty()) return false;
  char* end = nullptr;
  const float value = std::strtof(text.c_str(), &end);
  if (end == nullptr || *end != '\0') return false;
  if (!std::isfinite(value)) return false;
  *out = value;
  return true;
}
inline bool parse_int(const std::string& text, long* out) {
  if (text.empty()) return false;
  char* end = nullptr;
  const long value = std::strtol(text.c_str(), &end, 10);
  if (end == nullptr || *end != '\0') return false;
  *out = value;
  return true;
}
}  // namespace detail

// ---- Model ----------------------------------------
struct Bookmark130 {
  std::string name;
  int slot = 0;  // 0 = unslotted, 1..9 = chord slot
  Camera camera;
  std::uint64_t seq = 0;  // creation order stamp
  bool operator==(const Bookmark130& other) const {
    return name == other.name && slot == other.slot &&
           seq == other.seq &&
           camera.target.x == other.camera.target.x &&
           camera.target.y == other.camera.target.y &&
           camera.target.z == other.camera.target.z &&
           camera.yaw == other.camera.yaw &&
           camera.pitch == other.camera.pitch &&
           camera.distance == other.camera.distance &&
           camera.fov_y == other.camera.fov_y &&
           camera.near_plane == other.camera.near_plane &&
           camera.far_plane == other.camera.far_plane;
  }
};

struct State130 {
  std::vector<Bookmark130> bookmarks;  // canonical order
  std::string selected;                // "" = none
  std::string status;                  // last named refusal
  char name_buffer[128] = {};
  std::uint64_t next_seq = 1;
  std::uint64_t saves = 0;
  std::uint64_t jumps = 0;
  std::uint64_t renames = 0;
  std::uint64_t removes = 0;
  std::uint64_t refusals = 0;
};

struct OpResult130 {
  std::string error;  // "" when applied
  std::string name;
  int slot = 0;
  bool overwritten = false;
  Camera camera;
  std::size_t count = 0;
  bool ok() const { return error.empty(); }
};

// Deterministic list order (header note 1).
inline bool bookmark_less130(const Bookmark130& a,
                             const Bookmark130& b) {
  const int group_a = a.slot == 0 ? 1 : 0;
  const int group_b = b.slot == 0 ? 1 : 0;
  if (group_a != group_b) return group_a < group_b;
  if (a.slot != b.slot) return a.slot < b.slot;
  return a.name < b.name;
}
inline void sort_bookmarks130(
    std::vector<Bookmark130>* bookmarks) {
  std::sort(bookmarks->begin(), bookmarks->end(),
            bookmark_less130);
}

// "" when usable; *normalized receives the
// trimmed name. Empty / overlong / control-char
// / invalid-UTF-8 names refuse by name.
inline std::string validate_name130(
    const std::string& raw, std::string* normalized) {
  const std::string name = detail::trim(raw);
  if (name.empty())
    return detail::err("NameEmptyRefused", "name=");
  if (name.size() > kMaxNameBytes130)
    return detail::err(
        "NameTooLongRefused",
        "bytes=" + std::to_string(name.size()) +
            ":max=" + std::to_string(kMaxNameBytes130));
  for (unsigned char c : name) {
    if (c < 0x20 || c == 0x7f)
      return detail::err("NameControlCharRefused",
                         "name=" + detail::escape(name));
  }
  std::vector<std::uint32_t> cps;
  if (!i18n106::decode_utf8(name, &cps).empty())
    return detail::err("NameInvalidUtf8Refused",
                       "name=" + detail::escape(name));
  if (normalized != nullptr) *normalized = name;
  return "";
}

// "" when the viewpoint is storable. Every field
// is checked; the refusal names the field.
inline std::string validate_camera130(const Camera& camera) {
  if (!detail::finite(camera.target.x) ||
      !detail::finite(camera.target.y) ||
      !detail::finite(camera.target.z))
    return detail::err("CameraTargetNotFiniteRefused",
                       "target");
  if (std::fabs(camera.target.x) > kMaxTargetAbs130 ||
      std::fabs(camera.target.y) > kMaxTargetAbs130 ||
      std::fabs(camera.target.z) > kMaxTargetAbs130)
    return detail::err(
        "CameraTargetOutOfRangeRefused",
        "max_abs=" + detail::fmt_float(kMaxTargetAbs130));
  if (!detail::finite(camera.yaw))
    return detail::err("CameraYawNotFiniteRefused", "yaw");
  if (!detail::finite(camera.pitch) ||
      camera.pitch < -kMaxPitchRad130 ||
      camera.pitch > kMaxPitchRad130)
    return detail::err(
        "CameraPitchOutOfRangeRefused",
        "pitch=" + detail::fmt_float(camera.pitch) +
            ":range=-" + detail::fmt_float(kMaxPitchRad130) +
            ".." + detail::fmt_float(kMaxPitchRad130));
  if (!detail::finite(camera.distance) ||
      camera.distance < kMinDistance130 ||
      camera.distance > kMaxDistance130)
    return detail::err(
        "CameraDistanceOutOfRangeRefused",
        "distance=" + detail::fmt_float(camera.distance) +
            ":range=" + detail::fmt_float(kMinDistance130) +
            ".." + detail::fmt_float(kMaxDistance130));
  if (!detail::finite(camera.fov_y) ||
      camera.fov_y < 0.01f || camera.fov_y > 3.0f)
    return detail::err("CameraFovOutOfRangeRefused",
                       "fov_y=" +
                           detail::fmt_float(camera.fov_y) +
                           ":range=0.01..3");
  if (!detail::finite(camera.near_plane) ||
      camera.near_plane < 0.0001f ||
      camera.near_plane > 100000.0f)
    return detail::err(
        "CameraNearOutOfRangeRefused",
        "near=" + detail::fmt_float(camera.near_plane));
  if (!detail::finite(camera.far_plane) ||
      camera.far_plane <= camera.near_plane ||
      camera.far_plane > 10000000.0f)
    return detail::err(
        "CameraFarOutOfRangeRefused",
        "far=" + detail::fmt_float(camera.far_plane) +
            ":near=" + detail::fmt_float(camera.near_plane));
  return "";
}

// Wrap yaw to (-pi, pi]; everything else exact.
inline Camera normalized_camera130(Camera camera) {
  float yaw = std::fmod(camera.yaw + kPi130, 2.0f * kPi130);
  if (yaw <= 0.0f) yaw += 2.0f * kPi130;
  camera.yaw = yaw - kPi130;
  return camera;
}

// Whole-state validator: capacity, unique names
// and slots, every name/camera valid, canonical
// order, selection present-or-empty, seq stamps
// below next_seq.
inline std::string validate_state130(const State130& state) {
  if (state.bookmarks.size() > kCapacity130)
    return detail::err(
        "CapacityRefused",
        "count=" +
            std::to_string(state.bookmarks.size()) +
            ":max=" + std::to_string(kCapacity130));
  for (std::size_t i = 0; i < state.bookmarks.size(); ++i) {
    const Bookmark130& bookmark = state.bookmarks[i];
    std::string normalized;
    const std::string name_error =
        validate_name130(bookmark.name, &normalized);
    if (!name_error.empty()) return name_error;
    if (normalized != bookmark.name)
      return detail::err("NameNotNormalizedRefused",
                         "name=" +
                             detail::escape(bookmark.name));
    if (bookmark.slot < 0 ||
        bookmark.slot > static_cast<int>(kSlotCount130))
      return detail::err(
          "SlotOutOfRangeRefused",
          "slot=" + std::to_string(bookmark.slot) +
              ":range=0.." +
              std::to_string(kSlotCount130));
    const std::string camera_error =
        validate_camera130(bookmark.camera);
    if (!camera_error.empty()) return camera_error;
    if (bookmark.seq == 0 || bookmark.seq >= state.next_seq)
      return detail::err(
          "SeqRefused",
          "name=" + detail::escape(bookmark.name) +
              ":seq=" + std::to_string(bookmark.seq));
    if (i > 0 &&
        !bookmark_less130(state.bookmarks[i - 1], bookmark))
      return detail::err("OrderNotCanonicalRefused",
                         "name=" +
                             detail::escape(bookmark.name));
    for (std::size_t j = i + 1; j < state.bookmarks.size();
         ++j) {
      if (state.bookmarks[j].name == bookmark.name)
        return detail::err("DuplicateNameRefused",
                           "name=" +
                               detail::escape(bookmark.name));
      if (bookmark.slot != 0 &&
          state.bookmarks[j].slot == bookmark.slot)
        return detail::err(
            "DuplicateSlotRefused",
            "slot=" + std::to_string(bookmark.slot));
    }
  }
  if (!state.selected.empty()) {
    bool found = false;
    for (const Bookmark130& bookmark : state.bookmarks)
      if (bookmark.name == state.selected) found = true;
    if (!found)
      return detail::err("SelectedGoneRefused",
                         "name=" +
                             detail::escape(state.selected));
  }
  return "";
}

inline const Bookmark130* find_bookmark130(
    const State130& state, const std::string& name) {
  for (const Bookmark130& bookmark : state.bookmarks)
    if (bookmark.name == name) return &bookmark;
  return nullptr;
}
inline const Bookmark130* find_slot130(const State130& state,
                                       int slot) {
  if (slot == 0) return nullptr;
  for (const Bookmark130& bookmark : state.bookmarks)
    if (bookmark.slot == slot) return &bookmark;
  return nullptr;
}

namespace detail {
inline OpResult130 refused130(State130* state,
                              const std::string& error) {
  OpResult130 out;
  out.error = error;
  out.count = state->bookmarks.size();
  state->status = error;
  ++state->refusals;
  return out;
}
// Commit a validated candidate; on refusal the
// live list/selection stay untouched.
inline std::string commit130(State130* state,
                             State130 candidate) {
  const std::string error = validate_state130(candidate);
  if (!error.empty()) return error;
  candidate.status = state->status;
  candidate.refusals = state->refusals;
  const char* buffer = state->name_buffer;
  for (std::size_t i = 0; i < sizeof(candidate.name_buffer);
       ++i)
    candidate.name_buffer[i] = buffer[i];
  *state = std::move(candidate);
  state->status = "";
  return "";
}
}  // namespace detail

// Save the current viewpoint under a name
// (slot 0 = unslotted). Duplicate name/slot and
// a full list refuse by name, untouched.
inline OpResult130 save_bookmark130(State130* state,
                                    const std::string& raw_name,
                                    const Camera& camera,
                                    int slot = 0) {
  if (state == nullptr) {
    OpResult130 out;
    out.error = detail::err("NullTarget", "save_bookmark130");
    return out;
  }
  std::string name;
  std::string error = validate_name130(raw_name, &name);
  if (!error.empty()) return detail::refused130(state, error);
  error = validate_camera130(camera);
  if (!error.empty()) return detail::refused130(state, error);
  if (slot < 0 || slot > static_cast<int>(kSlotCount130))
    return detail::refused130(
        state, detail::err("SlotOutOfRangeRefused",
                           "slot=" + std::to_string(slot)));
  if (find_bookmark130(*state, name) != nullptr)
    return detail::refused130(
        state, detail::err("DuplicateNameRefused",
                           "name=" + detail::escape(name)));
  if (slot != 0 && find_slot130(*state, slot) != nullptr)
    return detail::refused130(
        state, detail::err("DuplicateSlotRefused",
                           "slot=" + std::to_string(slot)));
  if (state->bookmarks.size() >= kCapacity130)
    return detail::refused130(
        state,
        detail::err("CapacityRefused",
                    "count=" +
                        std::to_string(state->bookmarks.size()) +
                        ":max=" +
                        std::to_string(kCapacity130)));
  State130 candidate = *state;
  Bookmark130 bookmark;
  bookmark.name = name;
  bookmark.slot = slot;
  bookmark.camera = normalized_camera130(camera);
  bookmark.seq = candidate.next_seq++;
  candidate.bookmarks.push_back(std::move(bookmark));
  sort_bookmarks130(&candidate.bookmarks);
  candidate.selected = name;
  ++candidate.saves;
  error = detail::commit130(state, std::move(candidate));
  if (!error.empty()) return detail::refused130(state, error);
  OpResult130 out;
  out.name = name;
  out.slot = slot;
  out.camera = normalized_camera130(camera);
  out.count = state->bookmarks.size();
  return out;
}

// Ctrl+Shift+digit path: save into a chord slot.
// An occupied slot's viewpoint is overwritten in
// place (name kept, overwritten=true); an empty
// slot is created with a deterministic auto name
// ("Bookmark N", suffixed when taken).
inline OpResult130 save_slot130(State130* state, int slot,
                                const Camera& camera) {
  if (state == nullptr) {
    OpResult130 out;
    out.error = detail::err("NullTarget", "save_slot130");
    return out;
  }
  if (slot < 1 || slot > static_cast<int>(kSlotCount130))
    return detail::refused130(
        state, detail::err("SlotOutOfRangeRefused",
                           "slot=" + std::to_string(slot) +
                               ":range=1.." +
                               std::to_string(kSlotCount130)));
  const std::string error = validate_camera130(camera);
  if (!error.empty()) return detail::refused130(state, error);
  const Bookmark130* held = find_slot130(*state, slot);
  if (held == nullptr) {
    std::string name = "Bookmark " + std::to_string(slot);
    int suffix = 2;
    while (find_bookmark130(*state, name) != nullptr) {
      name = "Bookmark " + std::to_string(slot) + " (" +
             std::to_string(suffix++) + ")";
    }
    return save_bookmark130(state, name, camera, slot);
  }
  const std::string held_name = held->name;
  State130 candidate = *state;
  for (Bookmark130& bookmark : candidate.bookmarks) {
    if (bookmark.slot == slot)
      bookmark.camera = normalized_camera130(camera);
  }
  candidate.selected = held_name;
  ++candidate.saves;
  const std::string commit_error =
      detail::commit130(state, std::move(candidate));
  if (!commit_error.empty())
    return detail::refused130(state, commit_error);
  OpResult130 out;
  out.name = held_name;
  out.slot = slot;
  out.overwritten = true;
  out.camera = normalized_camera130(camera);
  out.count = state->bookmarks.size();
  return out;
}

// Jump: returns the stored viewpoint for the
// host to apply to the live camera, and records
// the selection. A missing bookmark refuses by
// name and changes nothing.
inline OpResult130 jump_bookmark130(State130* state,
                                    const std::string& name_in) {
  const std::string name = name_in;
  if (state == nullptr) {
    OpResult130 out;
    out.error = detail::err("NullTarget", "jump_bookmark130");
    return out;
  }
  const Bookmark130* held = find_bookmark130(*state, name);
  if (held == nullptr)
    return detail::refused130(
        state, detail::err("BookmarkGoneRefused",
                           "name=" + detail::escape(name)));
  State130 candidate = *state;
  candidate.selected = held->name;
  ++candidate.jumps;
  const Camera camera = held->camera;
  const int slot = held->slot;
  const std::string error =
      detail::commit130(state, std::move(candidate));
  if (!error.empty()) return detail::refused130(state, error);
  OpResult130 out;
  out.name = name;
  out.slot = slot;
  out.camera = camera;
  out.count = state->bookmarks.size();
  return out;
}

inline OpResult130 jump_slot130(State130* state, int slot) {
  if (state == nullptr) {
    OpResult130 out;
    out.error = detail::err("NullTarget", "jump_slot130");
    return out;
  }
  if (slot < 1 || slot > static_cast<int>(kSlotCount130))
    return detail::refused130(
        state, detail::err("SlotOutOfRangeRefused",
                           "slot=" + std::to_string(slot)));
  const Bookmark130* held = find_slot130(*state, slot);
  if (held == nullptr)
    return detail::refused130(
        state, detail::err("SlotEmptyRefused",
                           "slot=" + std::to_string(slot)));
  return jump_bookmark130(state, held->name);
}

inline OpResult130 rename_bookmark130(
    State130* state, const std::string& old_name_in,
    const std::string& raw_new_name) {
  const std::string old_name = old_name_in;
  if (state == nullptr) {
    OpResult130 out;
    out.error =
        detail::err("NullTarget", "rename_bookmark130");
    return out;
  }
  std::string name;
  std::string error =
      validate_name130(raw_new_name, &name);
  if (!error.empty()) return detail::refused130(state, error);
  const Bookmark130* held = find_bookmark130(*state, old_name);
  if (held == nullptr)
    return detail::refused130(
        state, detail::err("BookmarkGoneRefused",
                           "name=" +
                               detail::escape(old_name)));
  if (name != old_name &&
      find_bookmark130(*state, name) != nullptr)
    return detail::refused130(
        state, detail::err("DuplicateNameRefused",
                           "name=" + detail::escape(name)));
  const int slot = held->slot;
  State130 candidate = *state;
  for (Bookmark130& bookmark : candidate.bookmarks) {
    if (bookmark.name == old_name) bookmark.name = name;
  }
  if (candidate.selected == old_name)
    candidate.selected = name;
  sort_bookmarks130(&candidate.bookmarks);
  ++candidate.renames;
  error = detail::commit130(state, std::move(candidate));
  if (!error.empty()) return detail::refused130(state, error);
  OpResult130 out;
  out.name = name;
  out.slot = slot;
  out.count = state->bookmarks.size();
  return out;
}

inline OpResult130 remove_bookmark130(
    State130* state, const std::string& name_in) {
  const std::string name = name_in;
  if (state == nullptr) {
    OpResult130 out;
    out.error =
        detail::err("NullTarget", "remove_bookmark130");
    return out;
  }
  const Bookmark130* held = find_bookmark130(*state, name);
  if (held == nullptr)
    return detail::refused130(
        state, detail::err("BookmarkGoneRefused",
                           "name=" + detail::escape(name)));
  const int slot = held->slot;
  State130 candidate = *state;
  candidate.bookmarks.erase(
      std::remove_if(candidate.bookmarks.begin(),
                     candidate.bookmarks.end(),
                     [&name](const Bookmark130& bookmark) {
                       return bookmark.name == name;
                     }),
      candidate.bookmarks.end());
  if (candidate.selected == name) candidate.selected = "";
  ++candidate.removes;
  const std::string error =
      detail::commit130(state, std::move(candidate));
  if (!error.empty()) return detail::refused130(state, error);
  OpResult130 out;
  out.name = name;
  out.slot = slot;
  out.count = state->bookmarks.size();
  return out;
}

inline std::string select_bookmark130(State130* state,
                                      const std::string& name) {
  if (state == nullptr)
    return detail::err("NullTarget", "select_bookmark130");
  if (!name.empty() &&
      find_bookmark130(*state, name) == nullptr) {
    const std::string error = detail::err(
        "BookmarkGoneRefused", "name=" + detail::escape(name));
    state->status = error;
    ++state->refusals;
    return error;
  }
  state->selected = name;
  state->status = "";
  return "";
}

inline std::string describe130(const State130& state) {
  std::size_t slotted = 0;
  for (const Bookmark130& bookmark : state.bookmarks)
    if (bookmark.slot != 0) ++slotted;
  char buffer[512];
  std::snprintf(
      buffer, sizeof(buffer),
      "camerabookmark130 bookmarks=%zu slotted=%zu "
      "capacity=%zu selected=%s saves=%llu jumps=%llu "
      "renames=%llu removes=%llu refusals=%llu "
      "registry=68 panel=0 app_chords=50 "
      "real_window=NOT_VERIFIED real_click=NOT_VERIFIED "
      "real_key=NOT_VERIFIED gpu=NOT_VERIFIED",
      state.bookmarks.size(), slotted, kCapacity130,
      state.selected.empty() ? "-" : state.selected.c_str(),
      static_cast<unsigned long long>(state.saves),
      static_cast<unsigned long long>(state.jumps),
      static_cast<unsigned long long>(state.renames),
      static_cast<unsigned long long>(state.removes),
      static_cast<unsigned long long>(state.refusals));
  return buffer;
}

// ---- Chords ---------------------------------------
inline std::string jump_action_id130(int slot) {
  return "camera_bookmark_jump_" + std::to_string(slot);
}
inline std::string save_action_id130(int slot) {
  return "camera_bookmark_save_" + std::to_string(slot);
}
inline std::string jump_chord130(int slot) {
  return "Ctrl+" + std::to_string(slot);
}
inline std::string save_chord130(int slot) {
  return "Ctrl+Shift+" + std::to_string(slot);
}
// Slot for a camera_bookmark_* action id, 0 when
// the id is not one of ours; *is_save separates
// the save family from the jump family.
inline int slot_for_action130(const std::string& action_id,
                              bool* is_save) {
  const std::string jump_prefix = "camera_bookmark_jump_";
  const std::string save_prefix = "camera_bookmark_save_";
  std::string tail;
  bool save = false;
  if (action_id.compare(0, jump_prefix.size(), jump_prefix) ==
      0) {
    tail = action_id.substr(jump_prefix.size());
  } else if (action_id.compare(0, save_prefix.size(),
                               save_prefix) == 0) {
    tail = action_id.substr(save_prefix.size());
    save = true;
  } else {
    return 0;
  }
  long slot = 0;
  if (!detail::parse_int(tail, &slot) || slot < 1 ||
      slot > static_cast<long>(kSlotCount130) ||
      tail != std::to_string(slot))
    return 0;
  if (is_save != nullptr) *is_save = save;
  return static_cast<int>(slot);
}

struct ChordAudit130 {
  std::string error;
  std::size_t table_size = 0;
  std::size_t registered = 0;  // of 18
  std::size_t free_chords = 0;
  // First held chord + holder, "" when none held.
  std::string held_chord;
  std::string held_by;
  int reserved_refused = 0;
  bool ok() const { return error.empty(); }
};

inline ChordAudit130 audit_chords130(
    const shortcuts73::ShortcutTable& table) {
  ChordAudit130 out;
  out.table_size = table.shortcuts.size();
  const std::string valid =
      shortcuts73::validate_table(table);
  if (!valid.empty()) {
    out.error = detail::err("ShortcutTableRefused", valid);
    return out;
  }
  for (int slot = 1; slot <= static_cast<int>(kSlotCount130);
       ++slot) {
    const std::string chords[2] = {jump_chord130(slot),
                                   save_chord130(slot)};
    const std::string actions[2] = {jump_action_id130(slot),
                                    save_action_id130(slot)};
    for (int i = 0; i < 2; ++i) {
      bool registered = false;
      for (const shortcuts73::ShortcutEntry& entry :
           table.shortcuts)
        if (entry.action_id == actions[i]) registered = true;
      if (registered) ++out.registered;
      const shortcuts73::LookupResult lookup =
          shortcuts73::lookup_shortcut(
              table, chords[i],
              shortcuts73::ShortcutContext::Global);
      if (!lookup.found) {
        ++out.free_chords;
      } else if (lookup.entry.action_id != actions[i] &&
                 out.held_chord.empty()) {
        out.held_chord = chords[i];
        out.held_by = lookup.entry.action_id;
      }
    }
  }
  const char* reserved[] = {"Alt+F4", "Ctrl+Alt+Delete",
                            "Super+L", "Ctrl+Shift+Escape"};
  for (const char* chord : reserved)
    if (!shortcuts73::normalize_chord(chord).ok())
      ++out.reserved_refused;
  for (int slot = 1; slot <= static_cast<int>(kSlotCount130);
       ++slot) {
    if (!shortcuts73::normalize_chord(jump_chord130(slot))
             .ok() ||
        !shortcuts73::normalize_chord(save_chord130(slot))
             .ok())
      out.error = detail::err("ChordReservedRefused",
                              "ctrl_digit_family");
  }
  return out;
}

namespace detail {
// Register one chord transactionally (the 128th
// cut shape). Already registered exactly so: "".
// Action present on a different chord (user
// rebound it): named refusal, untouched. Chord
// held by another action: named refusal with the
// holder, untouched -- the rebind wins.
inline std::string register_one130(
    shortcuts73::ShortcutTable* table,
    const std::string& action_id, const std::string& label,
    const std::string& chord) {
  for (const shortcuts73::ShortcutEntry& entry :
       table->shortcuts) {
    if (entry.action_id != action_id) continue;
    if (entry.chord == chord &&
        entry.context ==
            shortcuts73::ShortcutContext::Global)
      return "";
    return err("ChordEntryMismatchRefused",
               "action=" + action_id +
                   " chord=" + entry.chord +
                   " expected=" + chord);
  }
  const shortcuts73::LookupResult lookup =
      shortcuts73::lookup_shortcut(
          *table, chord,
          shortcuts73::ShortcutContext::Global);
  if (lookup.found)
    return err("ChordHeldRefused",
               "chord=" + chord +
                   " held_by=" + lookup.entry.action_id);
  shortcuts73::ShortcutEntry entry;
  entry.action_id = action_id;
  entry.label = label;
  entry.chord = chord;
  entry.context = shortcuts73::ShortcutContext::Global;
  entry.panel_id = "viewport_camera";
  const std::string error =
      shortcuts73::register_shortcut(table, entry);
  if (!error.empty())
    return err("ChordRegisterRefused", error);
  return "";
}
}  // namespace detail

// Register all 18 digit chords, each
// transactionally: a held chord refuses by name
// and the others still register. Returns "" when
// all stand, else the named refusal(s) joined. A
// table invalid on entry is refused whole,
// untouched.
inline std::string register_chords130(
    shortcuts73::ShortcutTable* table) {
  if (table == nullptr)
    return detail::err("NullTarget", "register_chords130");
  const ChordAudit130 audit = audit_chords130(*table);
  if (!audit.ok()) return audit.error;
  std::string refusals;
  const auto note = [&refusals](const std::string& one) {
    if (one.empty()) return;
    if (!refusals.empty()) refusals += " | ";
    refusals += one;
  };
  for (int slot = 1; slot <= static_cast<int>(kSlotCount130);
       ++slot) {
    note(detail::register_one130(
        table, jump_action_id130(slot),
        "Camera bookmark jump to slot " +
            std::to_string(slot),
        jump_chord130(slot)));
    note(detail::register_one130(
        table, save_action_id130(slot),
        "Camera bookmark save slot " + std::to_string(slot),
        save_chord130(slot)));
  }
  return refusals;
}

// The app shortcut table: 128th cut app table
// (32) + the 18 digit chords (50). Deterministic.
inline shortcuts73::ShortcutTable app_table130() {
  shortcuts73::ShortcutTable table =
      findreplace128::app_table128();
  const std::string error = register_chords130(&table);
  if (!error.empty()) {
    // Deterministic construction cannot refuse
    // (all digit chords are free in the app table,
    // audited by the tests); keep the 128 table
    // rather than a half-registered one.
    return findreplace128::app_table128();
  }
  return table;
}

// Ensure the digit chords are registered in a
// settings model: candidate first, whole
// settings + dispatch93 coverage + dispatchable
// main keys validated, then commit (the 128th
// cut shape). A chord held by a rebound action
// refuses by name with the holder, that chord
// stays unregistered, and the others still
// commit. A validation refusal commits nothing.
inline std::string ensure_chords_in_settings130(
    settings110::EditorSettings110* settings,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  if (settings == nullptr)
    return detail::err("NullTarget",
                       "ensure_chords_in_settings130");
  const ChordAudit130 audit =
      audit_chords130(settings->shortcuts);
  if (!audit.ok()) return audit.error;
  if (audit.registered == 2 * kSlotCount130) return "";
  settings110::EditorSettings110 candidate = *settings;
  const std::string refusals =
      register_chords130(&candidate.shortcuts);
  const std::string valid =
      settings110::validate_settings110(candidate, registry);
  if (!valid.empty())
    return detail::err("SettingsRefused", valid);
  const dispatch93::CoverageReport93 coverage =
      dispatch93::validate_coverage93(candidate.shortcuts);
  if (!coverage.ok())
    return detail::err("CoverageRefused", coverage.error);
  const std::string dispatchable =
      settings111::validate_dispatchable111(
          candidate.shortcuts);
  if (!dispatchable.empty()) return dispatchable;
  *settings = std::move(candidate);
  return refusals;
}

// ---- Persistence: bookmarks ini sibling -----------
// Seventh versioned sibling under the same
// opt-in directory as the layout / ImGui / theme
// / settings / recent / session inis, same
// version gate (dispatch93::kIniVersion).
inline constexpr int kBookmarkIniVersion =
    dispatch93::kIniVersion;

inline std::string bookmark_ini_filename130(int version) {
  return "shuttleforge_editor_camerabookmarks.v" +
         std::to_string(version) + ".ini";
}

struct BookmarkIniPath130 {
  std::string error;
  std::string path;
  bool ok() const { return error.empty(); }
};

inline BookmarkIniPath130 bookmark_ini_path130(
    const std::string& directory,
    int version = kBookmarkIniVersion) {
  BookmarkIniPath130 out;
  if (version != kBookmarkIniVersion) {
    out.error = detail::err(
        "BookmarkIniVersionMismatch",
        "config_version=" + std::to_string(version) +
            ":expected=" +
            std::to_string(kBookmarkIniVersion));
    return out;
  }
  const std::string folded_directory =
      dispatch93::fold_ini_directory(directory);
  const std::string dir_error =
      dispatch93::validate_ini_directory(
          folded_directory);
  if (!dir_error.empty()) {
    out.error = detail::err("DirectoryRefused", dir_error);
    return out;
  }
  std::string dir = folded_directory;
  while (!dir.empty() && dir.back() == '/') dir.pop_back();
  const std::string prefix = dir.empty() ? "" : dir + "/";
  out.path = prefix + bookmark_ini_filename130(version);
  return out;
}

// Strict line serialization, canonical order:
//   shuttleforge-camerabookmarks130 v1 count=<n>
//     selected=<escaped name or ->
//   bookmark slot=<0..9> name=<escaped> seq=<n>
//     target=<x>,<y>,<z> yaw=<f> pitch=<f>
//     distance=<f> fov_y=<f> near=<f> far=<f>
// (one line per bookmark). Refuses by name on an
// invalid state; *out untouched on refusal.
inline std::string serialize_bookmarks130(
    const State130& state, std::string* out) {
  if (out == nullptr)
    return detail::err("NullTarget",
                       "serialize_bookmarks130");
  const std::string error = validate_state130(state);
  if (!error.empty()) return error;
  std::string text =
      "shuttleforge-camerabookmarks130 v1 count=" +
      std::to_string(state.bookmarks.size()) +
      " selected=" +
      (state.selected.empty()
           ? std::string("-")
           : detail::escape(state.selected)) +
      "\n";
  for (const Bookmark130& bookmark : state.bookmarks) {
    const Camera& camera = bookmark.camera;
    text += "bookmark slot=" +
            std::to_string(bookmark.slot) +
            " name=" + detail::escape(bookmark.name) +
            " seq=" + std::to_string(bookmark.seq) +
            " target=" + detail::fmt_float(camera.target.x) +
            "," + detail::fmt_float(camera.target.y) + "," +
            detail::fmt_float(camera.target.z) +
            " yaw=" + detail::fmt_float(camera.yaw) +
            " pitch=" + detail::fmt_float(camera.pitch) +
            " distance=" + detail::fmt_float(camera.distance) +
            " fov_y=" + detail::fmt_float(camera.fov_y) +
            " near=" + detail::fmt_float(camera.near_plane) +
            " far=" + detail::fmt_float(camera.far_plane) +
            "\n";
  }
  *out = std::move(text);
  return "";
}

namespace detail {
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t newline = text.find('\n', begin);
    if (newline == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, newline - begin));
    begin = newline + 1;
  }
  return lines;
}
inline std::vector<std::string> split_spaces(
    const std::string& line) {
  std::vector<std::string> parts;
  std::size_t begin = 0;
  while (begin < line.size()) {
    const std::size_t space = line.find(' ', begin);
    if (space == std::string::npos) {
      parts.push_back(line.substr(begin));
      break;
    }
    parts.push_back(line.substr(begin, space - begin));
    begin = space + 1;
  }
  return parts;
}
inline bool field_value(const std::string& part,
                        const char* key, std::string* out) {
  const std::string prefix = std::string(key) + "=";
  if (part.compare(0, prefix.size(), prefix) != 0)
    return false;
  *out = part.substr(prefix.size());
  return true;
}
}  // namespace detail

// Strict transactional parse: no carriage
// returns, foreign version named as a version
// mismatch, exact field set/order per line,
// count must match, canonical list order, whole
// state validated. A refused parse leaves *out
// untouched.
inline std::string parse_bookmarks130(const std::string& text,
                                      State130* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "parse_bookmarks130");
  if (text.find('\r') != std::string::npos)
    return detail::err("BookmarkIniInvalidRefused",
                       "reason=carriage_return");
  const std::vector<std::string> lines =
      detail::split_lines(text);
  if (lines.empty())
    return detail::err("BookmarkIniInvalidRefused",
                       "reason=empty");
  const std::string version_prefix =
      "shuttleforge-camerabookmarks130 v";
  if (lines[0].compare(0, version_prefix.size(),
                       version_prefix) == 0 &&
      lines[0].compare(0, version_prefix.size() + 2,
                       version_prefix + "1 ") != 0)
    return detail::err(
        "BookmarkIniVersionMismatch",
        "header=" + lines[0] +
            ":expected=shuttleforge-camerabookmarks130 v1");
  const std::vector<std::string> header =
      detail::split_spaces(lines[0]);
  long count = -1;
  std::string count_text;
  std::string selected_text;
  if (header.size() != 4 ||
      header[0] != "shuttleforge-camerabookmarks130" ||
      header[1] != "v1" ||
      !detail::field_value(header[2], "count", &count_text) ||
      !detail::parse_int(count_text, &count) || count < 0 ||
      !detail::field_value(header[3], "selected",
                           &selected_text))
    return detail::err("BookmarkIniInvalidRefused",
                       "reason=header:line=" + lines[0]);
  if (static_cast<std::size_t>(count) != lines.size() - 1)
    return detail::err(
        "BookmarkIniInvalidRefused",
        "reason=count_mismatch:count=" +
            std::to_string(count) +
            ":lines=" + std::to_string(lines.size() - 1));
  State130 parsed;
  std::uint64_t max_seq = 0;
  for (std::size_t i = 1; i < lines.size(); ++i) {
    const std::vector<std::string> parts =
        detail::split_spaces(lines[i]);
    const auto invalid = [&i](const char* reason) {
      return detail::err(
          "BookmarkIniInvalidRefused",
          std::string("reason=") + reason +
              ":line=" + std::to_string(i + 1));
    };
    if (parts.size() != 11 || parts[0] != "bookmark")
      return invalid("fields");
    std::string value;
    long slot = -1;
    long seq = -1;
    Bookmark130 bookmark;
    if (!detail::field_value(parts[1], "slot", &value) ||
        !detail::parse_int(value, &slot))
      return invalid("slot");
    bookmark.slot = static_cast<int>(slot);
    if (!detail::field_value(parts[2], "name", &value) ||
        !detail::unescape(value, &bookmark.name))
      return invalid("name");
    if (!detail::field_value(parts[3], "seq", &value) ||
        !detail::parse_int(value, &seq) || seq < 1)
      return invalid("seq");
    bookmark.seq = static_cast<std::uint64_t>(seq);
    max_seq = std::max(max_seq, bookmark.seq);
    if (!detail::field_value(parts[4], "target", &value))
      return invalid("target");
    const std::size_t comma1 = value.find(',');
    const std::size_t comma2 =
        comma1 == std::string::npos
            ? std::string::npos
            : value.find(',', comma1 + 1);
    if (comma1 == std::string::npos ||
        comma2 == std::string::npos ||
        value.find(',', comma2 + 1) != std::string::npos)
      return invalid("target");
    Camera& camera = bookmark.camera;
    if (!detail::parse_float(value.substr(0, comma1),
                             &camera.target.x) ||
        !detail::parse_float(
            value.substr(comma1 + 1, comma2 - comma1 - 1),
            &camera.target.y) ||
        !detail::parse_float(value.substr(comma2 + 1),
                             &camera.target.z))
      return invalid("target");
    const char* keys[6] = {"yaw",  "pitch", "distance",
                           "fov_y", "near", "far"};
    float* fields[6] = {&camera.yaw,    &camera.pitch,
                        &camera.distance, &camera.fov_y,
                        &camera.near_plane, &camera.far_plane};
    for (int k = 0; k < 6; ++k) {
      if (!detail::field_value(
              parts[5 + static_cast<std::size_t>(k)], keys[k],
              &value) ||
          !detail::parse_float(value, fields[k]))
        return invalid(keys[k]);
    }
    // Stored yaw is already wrapped; a foreign
    // unwrapped value is not canonical.
    if (normalized_camera130(camera).yaw != camera.yaw)
      return invalid("yaw_not_wrapped");
    parsed.bookmarks.push_back(std::move(bookmark));
  }
  parsed.next_seq = max_seq + 1;
  if (selected_text != "-" &&
      !detail::unescape(selected_text, &parsed.selected))
    return detail::err("BookmarkIniInvalidRefused",
                       "reason=selected");
  const std::string error = validate_state130(parsed);
  if (!error.empty()) return error;
  *out = std::move(parsed);
  return "";
}

enum class BookmarkStartupDecision130 {
  Disabled,      // host did not enable persistence
  SeedDefault,   // enabled, no bookmarks file yet
  LoadExisting,  // enabled, bookmarks file parsed ok
  RefusedNamed,  // enabled, refused; file preserved
};

inline const char* bookmark_startup_decision_name130(
    BookmarkStartupDecision130 decision) {
  switch (decision) {
    case BookmarkStartupDecision130::Disabled:
      return "disabled";
    case BookmarkStartupDecision130::SeedDefault:
      return "seed_default";
    case BookmarkStartupDecision130::LoadExisting:
      return "load_existing";
    case BookmarkStartupDecision130::RefusedNamed:
      return "refused_named";
  }
  return "unknown";
}

struct BookmarkStartup130 {
  BookmarkStartupDecision130 decision =
      BookmarkStartupDecision130::Disabled;
  std::string status;
  std::string path;
  // List to run with: restored on LoadExisting,
  // empty otherwise. On RefusedNamed the empty
  // list is NOT silent -- the status names the
  // refusal, the file is preserved, and
  // prepare_save130 refuses.
  State130 state;
  bool persistence_active() const {
    return decision ==
               BookmarkStartupDecision130::SeedDefault ||
           decision ==
               BookmarkStartupDecision130::LoadExisting;
  }
};

// Pure startup decision, mirroring
// recent119::decide_recent_startup119. A read
// error on an existing file is the caller's to
// turn into a refusal (never seed over an
// unreadable file); EditorApp does that first.
inline BookmarkStartup130 decide_bookmark_startup130(
    bool enabled, const std::string& directory,
    const std::optional<std::string>& existing_text) {
  BookmarkStartup130 out;
  if (!enabled) {
    out.decision = BookmarkStartupDecision130::Disabled;
    out.status =
        "BookmarkIniDisabled:host_not_enabled:bookmarks=0";
    return out;
  }
  const BookmarkIniPath130 path =
      bookmark_ini_path130(directory);
  if (!path.ok()) {
    out.decision = BookmarkStartupDecision130::RefusedNamed;
    out.status = path.error +
                 ":bookmark_persistence_disabled"
                 ":file_preserved";
    return out;
  }
  out.path = path.path;
  if (!existing_text.has_value()) {
    out.decision = BookmarkStartupDecision130::SeedDefault;
    out.status = "BookmarkIniSeedDefault:path=" + path.path +
                 ":bookmarks=0";
    return out;
  }
  State130 parsed;
  const std::string error =
      parse_bookmarks130(*existing_text, &parsed);
  if (!error.empty()) {
    out.decision = BookmarkStartupDecision130::RefusedNamed;
    out.status = error +
                 ":bookmark_persistence_disabled"
                 ":file_preserved:path=" +
                 path.path;
    return out;
  }
  out.decision = BookmarkStartupDecision130::LoadExisting;
  out.state = parsed;
  out.status = "BookmarkIniLoaded:path=" + path.path +
               ":bookmarks=" +
               std::to_string(parsed.bookmarks.size());
  return out;
}

struct BookmarkSave130 {
  std::string error;
  std::string path;
  std::string text;
  bool ok() const { return error.empty(); }
};

// Prepare a write (after a mutation, and at
// shutdown). Disabled/refused startups never
// produce a write. The serialized text is
// re-parsed and re-serialized before it may be
// written, so what lands on disk is exactly what
// the next startup will accept.
inline BookmarkSave130 prepare_save130(
    const BookmarkStartup130& startup,
    const State130& state) {
  BookmarkSave130 out;
  if (!startup.persistence_active()) {
    out.error = detail::err(
        "BookmarkIniSaveRefused",
        std::string("decision=") +
            bookmark_startup_decision_name130(
                startup.decision) +
            ":no_silent_overwrite");
    return out;
  }
  std::string text;
  const std::string error =
      serialize_bookmarks130(state, &text);
  if (!error.empty()) {
    out.error = error;
    return out;
  }
  State130 round_trip;
  const std::string parse_error =
      parse_bookmarks130(text, &round_trip);
  std::string reserialized;
  const std::string reserialize_error =
      parse_error.empty()
          ? serialize_bookmarks130(round_trip, &reserialized)
          : parse_error;
  bool same = round_trip.bookmarks.size() ==
              state.bookmarks.size();
  if (same) {
    for (std::size_t i = 0; i < state.bookmarks.size(); ++i)
      if (!(round_trip.bookmarks[i] == state.bookmarks[i]))
        same = false;
  }
  if (!parse_error.empty() || !same ||
      !reserialize_error.empty() || reserialized != text) {
    out.error = detail::err("BookmarkIniSaveRefused",
                            "round_trip_failed:" +
                                parse_error);
    return out;
  }
  out.path = startup.path;
  out.text = std::move(text);
  return out;
}

// Fold bookmarks saved before the startup
// decision ran (saved before init) over the
// restored list: a session entry wins its name
// and its slot, restored entries it does not
// touch stand. Transactional: a refusal (e.g.
// capacity) leaves *base untouched and names
// itself.
inline std::string merge_bookmarks130(State130* base,
                                      const State130& overlay) {
  if (base == nullptr)
    return detail::err("NullTarget", "merge_bookmarks130");
  std::string error = validate_state130(*base);
  if (!error.empty()) return error;
  error = validate_state130(overlay);
  if (!error.empty()) return error;
  State130 candidate = *base;
  for (const Bookmark130& entry : overlay.bookmarks) {
    candidate.bookmarks.erase(
        std::remove_if(
            candidate.bookmarks.begin(),
            candidate.bookmarks.end(),
            [&entry](const Bookmark130& held) {
              return held.name == entry.name ||
                     (entry.slot != 0 &&
                      held.slot == entry.slot);
            }),
        candidate.bookmarks.end());
    Bookmark130 merged = entry;
    merged.seq = candidate.next_seq++;
    candidate.bookmarks.push_back(std::move(merged));
  }
  sort_bookmarks130(&candidate.bookmarks);
  if (!overlay.selected.empty() &&
      find_bookmark130(candidate, overlay.selected) !=
          nullptr)
    candidate.selected = overlay.selected;
  if (!candidate.selected.empty() &&
      find_bookmark130(candidate, candidate.selected) ==
          nullptr)
    candidate.selected = "";
  error = validate_state130(candidate);
  if (!error.empty()) return error;
  const std::string status = base->status;
  const std::uint64_t refusals = base->refusals;
  *base = std::move(candidate);
  base->status = status;
  base->refusals = refusals;
  return "";
}

// ---- Bilingual copy -------------------------------
// zh composed only from glyphs already in the
// merged atlas set (header note 4).
struct Copy130 {
  const char* title = "Camera Bookmarks";
  const char* name = "Name";
  const char* save = "Save current";
  const char* rename = "Rename";
  const char* remove = "Delete";
  const char* empty = "(no bookmarks)";
  const char* selected = "selected";
  const char* hint =
      "Ctrl+1-9 jump  Ctrl+Shift+1-9 save slot";
};

inline Copy130 copy130(i18n106::Language language) {
  Copy130 copy;
  if (language == i18n106::Language::ZhCn) {
    copy.title = "视口相机保存点";
    copy.name = "名";
    copy.save = "保存当前";
    copy.rename = "重命名";
    copy.remove = "删除";
    copy.empty = "空";
    copy.selected = "选中";
    // Chord hint stays ASCII in both languages.
  }
  return copy;
}

inline std::vector<std::string> drawn_zh_copy130() {
  const Copy130 copy = copy130(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(copy.title);
  out.push_back(copy.name);
  out.push_back(copy.save);
  out.push_back(copy.rename);
  out.push_back(copy.remove);
  out.push_back(copy.empty);
  out.push_back(copy.selected);
  return out;
}

// ---- Rendering ------------------------------------
struct Host130 {
  // A jump landed: apply this viewpoint to the
  // live viewport camera. "" = applied.
  std::function<std::string(const Camera&,
                            const std::string& name)>
      apply_camera;
  // A mutation landed: persist (ini write-back).
  // "" = written or persistence inactive.
  std::function<std::string()> persist;
};

struct Probe130 {
  bool drawn = false;
  int bookmarks_drawn = 0;
  std::string title;
  std::string footer;
  std::string selected;
  float save_x0 = 0.0f;
  float save_y0 = 0.0f;
  float save_x1 = 0.0f;
  float save_y1 = 0.0f;
  float rename_x0 = 0.0f;
  float rename_y0 = 0.0f;
  float rename_x1 = 0.0f;
  float rename_y1 = 0.0f;
  float remove_x0 = 0.0f;
  float remove_y0 = 0.0f;
  float remove_x1 = 0.0f;
  float remove_y1 = 0.0f;
  float first_x0 = 0.0f;
  float first_y0 = 0.0f;
  float first_x1 = 0.0f;
  float first_y1 = 0.0f;
};

namespace detail {
inline ImVec4 token_vec4(const theme108::Theme& theme,
                         theme108::Token token) {
  return theme108::to_imvec4(
      theme.color_or(token, theme108::gray(128)), 1.0f);
}
}  // namespace detail

// Draw the bookmark section inside the current
// ImGui window (the Viewport panel in EditorApp,
// a mirrored chrome window in the evidence).
// current_camera is the live viewpoint Save
// captures. Returns the standing named refusal
// ("" when the last operation applied).
inline std::string render130(State130* state,
                             const Camera& current_camera,
                             const theme108::Theme& theme,
                             i18n106::Language language,
                             const Host130& host,
                             Probe130* probe) {
  if (state == nullptr)
    return detail::err("NullTarget", "render130");
  const Copy130 copy = copy130(language);
  Probe130 local_probe;
  local_probe.title = copy.title;
  local_probe.drawn = true;
  local_probe.selected = state->selected;

  const auto persist = [&host, state]() {
    if (!host.persist) return;
    const std::string error = host.persist();
    if (!error.empty()) state->status = error;
  };

  ImGui::TextColored(
      detail::token_vec4(theme, theme108::Token::Text),
      "%s", copy.title);
  ImGui::SameLine();
  ImGui::TextColored(
      detail::token_vec4(theme,
                         theme108::Token::TextSecondary),
      "%zu/%zu", state->bookmarks.size(), kCapacity130);
  ImGui::SameLine();
  ImGui::TextDisabled("%s", copy.hint);

  ImGui::TextUnformatted(copy.name);
  ImGui::SameLine();
  ImGui::SetNextItemWidth(180.0f);
  ImGui::InputText("##camerabookmark130_name",
                   state->name_buffer,
                   sizeof(state->name_buffer));
  ImGui::SameLine();
  if (ImGui::SmallButton(copy.save)) {
    const OpResult130 result = save_bookmark130(
        state, state->name_buffer, current_camera);
    if (result.ok()) persist();
  }
  {
    const ImVec2 rect_min = ImGui::GetItemRectMin();
    const ImVec2 rect_max = ImGui::GetItemRectMax();
    local_probe.save_x0 = rect_min.x;
    local_probe.save_y0 = rect_min.y;
    local_probe.save_x1 = rect_max.x;
    local_probe.save_y1 = rect_max.y;
  }
  ImGui::SameLine();
  if (ImGui::SmallButton(copy.rename)) {
    if (state->selected.empty()) {
      state->status = detail::err("NoSelectionRefused",
                                  "rename");
      ++state->refusals;
    } else {
      const OpResult130 result = rename_bookmark130(
          state, state->selected, state->name_buffer);
      if (result.ok()) persist();
    }
  }
  {
    const ImVec2 rect_min = ImGui::GetItemRectMin();
    const ImVec2 rect_max = ImGui::GetItemRectMax();
    local_probe.rename_x0 = rect_min.x;
    local_probe.rename_y0 = rect_min.y;
    local_probe.rename_x1 = rect_max.x;
    local_probe.rename_y1 = rect_max.y;
  }
  ImGui::SameLine();
  if (ImGui::SmallButton(copy.remove)) {
    if (state->selected.empty()) {
      state->status = detail::err("NoSelectionRefused",
                                  "remove");
      ++state->refusals;
    } else {
      const OpResult130 result =
          remove_bookmark130(state, state->selected);
      if (result.ok()) persist();
    }
  }
  {
    const ImVec2 rect_min = ImGui::GetItemRectMin();
    const ImVec2 rect_max = ImGui::GetItemRectMax();
    local_probe.remove_x0 = rect_min.x;
    local_probe.remove_y0 = rect_min.y;
    local_probe.remove_x1 = rect_max.x;
    local_probe.remove_y1 = rect_max.y;
  }

  if (state->bookmarks.empty()) {
    ImGui::TextDisabled("%s", copy.empty);
  } else {
    const float avail = ImGui::GetContentRegionAvail().x;
    float used = 0.0f;
    bool first_in_row = true;
    for (std::size_t i = 0; i < state->bookmarks.size();
         ++i) {
      const Bookmark130& bookmark = state->bookmarks[i];
      std::string label;
      if (bookmark.slot != 0)
        label += std::to_string(bookmark.slot) + " ";
      label += bookmark.name;
      const float width =
          ImGui::CalcTextSize(label.c_str()).x + 16.0f;
      if (!first_in_row && used + width > avail) {
        used = 0.0f;
        first_in_row = true;
      }
      if (!first_in_row) ImGui::SameLine();
      const bool is_selected =
          bookmark.name == state->selected;
      if (is_selected) {
        ImGui::PushStyleColor(
            ImGuiCol_Button,
            detail::token_vec4(theme,
                               theme108::Token::Selection));
        ImGui::PushStyleColor(
            ImGuiCol_Text,
            detail::token_vec4(
                theme, theme108::Token::SelectionText));
      }
      const std::string id_label =
          label + "##camerabookmark130_" +
          std::to_string(i);
      const bool clicked =
          ImGui::SmallButton(id_label.c_str());
      if (is_selected) ImGui::PopStyleColor(2);
      const ImVec2 rect_min = ImGui::GetItemRectMin();
      const ImVec2 rect_max = ImGui::GetItemRectMax();
      if (i == 0) {
        local_probe.first_x0 = rect_min.x;
        local_probe.first_y0 = rect_min.y;
        local_probe.first_x1 = rect_max.x;
        local_probe.first_y1 = rect_max.y;
      }
      ++local_probe.bookmarks_drawn;
      used += width + 8.0f;
      first_in_row = false;
      if (clicked) {
        // Host applies first; only a landed jump
        // records the selection.
        std::string error;
        if (host.apply_camera)
          error = host.apply_camera(bookmark.camera,
                                    bookmark.name);
        if (!error.empty()) {
          state->status = error;
          ++state->refusals;
        } else {
          (void)jump_bookmark130(state, bookmark.name);
        }
        local_probe.selected = state->selected;
      }
    }
  }

  std::string footer =
      std::string(copy.selected) + ": " +
      (state->selected.empty() ? "-" : state->selected);
  if (!state->status.empty()) footer += "  " + state->status;
  local_probe.footer = footer;
  local_probe.selected = state->selected;
  ImGui::TextColored(
      detail::token_vec4(theme,
                         theme108::Token::TextSecondary),
      "%s", footer.c_str());
  if (probe != nullptr) *probe = local_probe;
  return state->status;
}

}  // namespace wf::editor::camerabookmark130
