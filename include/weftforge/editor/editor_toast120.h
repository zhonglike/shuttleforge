#pragma once

// Shuttleforge editor, 120th cut B group
// (2026-12-27): editor notification / toast
// system. Until this cut the only feedback
// channel was the status bar line: a save
// success, a refused action or a startup
// refusal overwrote one shared string and was
// gone on the next status write. This cut adds
// a real toast layer:
//
//   1. Data layer (this header): a bounded
//      queue of toasts with four levels
//      (info / success / warning / error),
//      caller-supplied monotonic time (the data
//      layer never reads a clock, so tests and
//      headless runs are deterministic),
//      timeout expiry (ttl 0 = sticky, the
//      error-with-action shape), an optional
//      action button (action_id + label, both
//      or neither), explicit close, capacity
//      eviction counted (oldest lowest-severity
//      first, errors evicted last, the
//      just-pushed toast never evicts itself),
//      and de-duplication: a push whose
//      dedup_key matches a live toast merges
//      into it (repeat_count grows, title /
//      message / action refresh, the expiry
//      clock restarts, the card moves to the
//      newest end) instead of stacking copies
//      of the same error. Every counter the
//      queue keeps (pushed / merged / evicted /
//      expired / dismissed / action runs /
//      action refusals) is explicit and
//      reported by describe120; nothing is
//      silently dropped.
//   2. Action dispatch is transactional:
//      invoke_action120 hands a copy of the
//      toast to the host callback; a named
//      callback refusal keeps the toast standing
//      (attempt counted, refusal named), a
//      success dismisses it. Unknown id, a
//      toast without an action and a null
//      callback are named refusals with the
//      queue untouched. The callback may itself
//      push toasts (a failed retry re-pushes
//      the same dedup key and merges); the
//      invoke re-finds its toast by id after
//      the callback instead of holding a stale
//      index.
//   3. Overlay rendering: a bottom-right stack
//      of cards over the editor chrome, themed
//      from the 108 token layer (panel_alt card,
//      border_strong edge, text / text_secondary
//      copy, level bar from accent /
//      text_secondary / warning / error -- the
//      theme's only chromatic tokens stay
//      warning and error, success is the
//      monochrome accent plus its label, no new
//      colour is invented). Each card carries
//      the level label, title, wrapped message,
//      an "xN" repeat badge when merged, a
//      remaining-time bar for timed toasts, the
//      action button when present and a close
//      button. Rendering reports close / action
//      click requests through the probe; the
//      host performs them (dismiss /
//      invoke_action120) so the render pass
//      itself never mutates the queue. Expiry
//      is the caller's tick120 before render.
//   4. Registration verdict: a toast stack is
//      an overlay, not a panel -- it has no
//      dock slot, no View-menu toggle and no
//      visibility state (the command palette
//      overlay of cuts 114/115 set the same
//      precedent). It is therefore NOT
//      registered; the app registry stays at
//      68 panels, the View menu / dock seed /
//      settings visibility rows stay 68, the
//      i18n app table stays 114 entries and the
//      palette catalog stays 113 commands. The
//      only ripple is the authored zh copy:
//      level labels, close / retry / event
//      titles live in copy120 below, are listed
//      in i18n106::authored_toast_zh_copy106
//      and merged into the CJK atlas by
//      editor_cjk112.h, with drawn-zh coverage
//      asserted in test_editor120.
//   5. EditorApp wiring (editor_app.cpp): real
//      events push toasts -- project save
//      success / failure (failure carries a
//      retry-save action), project open success
//      / failure (failure carries an
//      open-recent-projects action), an
//      interrupted-save warning, theme and
//      language switches, and any status-bar
//      error change (de-duplicated by message,
//      so the specific save/open error toasts
//      merge with the generic watcher instead
//      of doubling). The frame clock accumulates
//      delta_seconds, ticks expiry and draws
//      the overlay above the status bar, under
//      the command palette.
//
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame itself
// needs an RHI device, so the whole-window
// evidence mirrors the editor chrome around the
// real overlay body (the 111th/115th/117th/
// 118th/119th cut pattern), it is not a captured
// EditorApp frame. Caller-supplied zh text
// outside the authored copy120 set is not
// guaranteed atlas glyphs (the same limit the
// status bar already has); EditorApp's own
// event titles/details are authored copy.
// Toasts are session state, not persisted.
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
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
// BringWindowToDisplayFront: an overlay window
// that is not begun every frame (or is begun in
// a frame without the chrome) sinks behind the
// dock windows in ImGui's display order and
// renders/hit-tests underneath them; the stack
// is brought to the front explicitly each
// render instead of stealing keyboard focus
// (SetNextWindowFocus would fight the command
// palette's search field). Vendored ImGui is
// pinned, editor_app.cpp already includes the
// internal header for DockBuilder.
#include "imgui_internal.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"

namespace wf::editor::toast120 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
// Overlay, not a panel: no registry entry, the
// app panel count stays 68 (see header note 4).
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr std::size_t kAppPanelCount120 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Toast120:") + name + ":" + ctx;
}
inline bool finite(double value) {
  return std::isfinite(value);
}
}  // namespace detail

// ---- Levels ---------------------------------------
enum class Level120 { Info, Success, Warning, Error };

inline bool level_valid120(Level120 level) {
  return level == Level120::Info ||
         level == Level120::Success ||
         level == Level120::Warning ||
         level == Level120::Error;
}

inline const char* level_name120(Level120 level) {
  switch (level) {
    case Level120::Info: return "info";
    case Level120::Success: return "success";
    case Level120::Warning: return "warning";
    case Level120::Error: return "error";
  }
  return "unknown";
}

// Eviction order key: lower evicts first. Errors
// are the last to leave a full queue.
inline int level_severity120(Level120 level) {
  switch (level) {
    case Level120::Info: return 0;
    case Level120::Success: return 1;
    case Level120::Warning: return 2;
    case Level120::Error: return 3;
  }
  return 0;
}

// Level bar / label token. The 108 theme keeps
// warning and error as its only chromatic
// tokens; info and success stay monochrome.
inline theme108::Token level_token120(Level120 level) {
  switch (level) {
    case Level120::Info:
      return theme108::Token::TextSecondary;
    case Level120::Success:
      return theme108::Token::Accent;
    case Level120::Warning:
      return theme108::Token::Warning;
    case Level120::Error:
      return theme108::Token::Error;
  }
  return theme108::Token::TextSecondary;
}

// ---- Copy (en / zh, authored) ---------------------
// Every zh string this layer or EditorApp's
// toast events draw. Keep in lockstep with
// i18n106::authored_toast_zh_copy106;
// test_editor120 asserts atlas coverage of
// drawn_zh_copy120().
struct Copy120 {
  std::string info = "Info";
  std::string success = "Success";
  std::string warning = "Warning";
  std::string error = "Error";
  std::string close = "Close";
  std::string retry = "Retry";
  std::string open_recent = "Open recent projects";
  std::string project_saved = "Project saved";
  std::string project_saved_detail =
      "Scene and manifest written to disk.";
  std::string save_failed = "Save failed";
  std::string project_opened = "Project opened";
  std::string open_failed = "Open failed";
  std::string interrupted_save =
      "Interrupted save file ignored";
  std::string theme_changed = "Theme changed";
  std::string language_changed = "Language changed";
  std::string notifications = "Notifications";
  std::string level_label(Level120 level) const {
    switch (level) {
      case Level120::Info: return info;
      case Level120::Success: return success;
      case Level120::Warning: return warning;
      case Level120::Error: return error;
    }
    return info;
  }
};

inline Copy120 copy120(i18n106::Language language) {
  Copy120 copy;
  if (language != i18n106::Language::ZhCn) return copy;
  copy.info = "信息";
  copy.success = "成功";
  copy.warning = "警告";
  copy.error = "错误";
  copy.close = "关闭";
  copy.retry = "重试";
  copy.open_recent = "打开最近项目";
  copy.project_saved = "项目已保存";
  copy.project_saved_detail = "场景与清单已写入磁盘。";
  copy.save_failed = "保存失败";
  copy.project_opened = "项目已打开";
  copy.open_failed = "打开失败";
  copy.interrupted_save = "已忽略中断的保存文件";
  copy.theme_changed = "主题已切换";
  copy.language_changed = "语言已切换";
  copy.notifications = "通知";
  return copy;
}

inline std::vector<std::string> drawn_zh_copy120() {
  const Copy120 copy = copy120(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(copy.info);
  out.push_back(copy.success);
  out.push_back(copy.warning);
  out.push_back(copy.error);
  out.push_back(copy.close);
  out.push_back(copy.retry);
  out.push_back(copy.open_recent);
  out.push_back(copy.project_saved);
  out.push_back(copy.project_saved_detail);
  out.push_back(copy.save_failed);
  out.push_back(copy.project_opened);
  out.push_back(copy.open_failed);
  out.push_back(copy.interrupted_save);
  out.push_back(copy.theme_changed);
  out.push_back(copy.language_changed);
  out.push_back(copy.notifications);
  return out;
}

// ---- Queue model ----------------------------------
inline constexpr std::size_t kDefaultCapacity120 = 5;
inline constexpr std::size_t kMaxCapacity120 = 16;
inline constexpr double kDefaultTtlSeconds120 = 6.0;
inline constexpr double kMaxTtlSeconds120 = 3600.0;
inline constexpr std::size_t kMaxTitleBytes120 = 160;
inline constexpr std::size_t kMaxMessageBytes120 = 512;
inline constexpr std::size_t kMaxKeyBytes120 = 128;

struct Toast120 {
  std::uint64_t id = 0;
  Level120 level = Level120::Info;
  std::string title;
  std::string message;
  // Non-empty: pushes with the same key merge
  // into this toast instead of stacking.
  std::string dedup_key;
  double created_s = 0.0;
  double ttl_s = kDefaultTtlSeconds120;  // 0 = sticky
  std::size_t repeat_count = 1;
  // Both set or both empty (validated on push).
  std::string action_id;
  std::string action_label;
  std::size_t action_attempts = 0;
  bool operator==(const Toast120& other) const {
    return id == other.id && level == other.level &&
           title == other.title &&
           message == other.message &&
           dedup_key == other.dedup_key &&
           created_s == other.created_s &&
           ttl_s == other.ttl_s &&
           repeat_count == other.repeat_count &&
           action_id == other.action_id &&
           action_label == other.action_label &&
           action_attempts == other.action_attempts;
  }
  bool sticky() const { return ttl_s <= 0.0; }
  bool has_action() const { return !action_id.empty(); }
  double expires_s() const { return created_s + ttl_s; }
};

struct ToastQueue120 {
  std::size_t capacity = kDefaultCapacity120;
  // Oldest first, newest last (the overlay
  // stacks in this order, newest nearest the
  // bottom-right corner).
  std::vector<Toast120> toasts;
  std::uint64_t next_id = 1;
  // Monotonic-time guard: the largest `now` any
  // operation has accepted. A smaller `now` is a
  // named clock-regression refusal, never a
  // silent expiry storm.
  double last_now_s = 0.0;
  bool clock_started = false;
  // Lifetime counters; every departure is one
  // of expired / dismissed / evicted / action.
  std::size_t pushed_total = 0;
  std::size_t merged_total = 0;
  std::size_t evicted_total = 0;
  std::size_t expired_total = 0;
  std::size_t dismissed_total = 0;
  std::size_t action_run_total = 0;
  std::size_t action_refused_total = 0;
  bool operator==(const ToastQueue120& other) const {
    return capacity == other.capacity &&
           toasts == other.toasts &&
           next_id == other.next_id &&
           last_now_s == other.last_now_s &&
           clock_started == other.clock_started &&
           pushed_total == other.pushed_total &&
           merged_total == other.merged_total &&
           evicted_total == other.evicted_total &&
           expired_total == other.expired_total &&
           dismissed_total == other.dismissed_total &&
           action_run_total == other.action_run_total &&
           action_refused_total ==
               other.action_refused_total;
  }
  const Toast120* find(std::uint64_t id) const {
    for (const Toast120& toast : toasts)
      if (toast.id == id) return &toast;
    return nullptr;
  }
  std::size_t count_level(Level120 level) const {
    std::size_t count = 0;
    for (const Toast120& toast : toasts)
      if (toast.level == level) ++count;
    return count;
  }
};

inline std::string validate_toast120(const Toast120& toast) {
  if (!level_valid120(toast.level))
    return detail::err("InvalidLevelRefused",
                       "level=" +
                           std::to_string(static_cast<int>(
                               toast.level)));
  if (toast.title.empty() && toast.message.empty())
    return detail::err("EmptyToastRefused",
                       "title_and_message_empty");
  if (toast.title.size() > kMaxTitleBytes120)
    return detail::err("TitleTooLongRefused",
                       "bytes=" +
                           std::to_string(toast.title.size()));
  if (toast.message.size() > kMaxMessageBytes120)
    return detail::err(
        "MessageTooLongRefused",
        "bytes=" + std::to_string(toast.message.size()));
  if (toast.dedup_key.size() > kMaxKeyBytes120)
    return detail::err(
        "DedupKeyTooLongRefused",
        "bytes=" + std::to_string(toast.dedup_key.size()));
  if (toast.action_id.size() > kMaxKeyBytes120 ||
      toast.action_label.size() > kMaxTitleBytes120)
    return detail::err("ActionTooLongRefused",
                       "action_id=" + toast.action_id);
  if (toast.action_id.empty() != toast.action_label.empty())
    return detail::err(
        "ActionShapeRefused",
        "action_id_and_label_both_or_neither");
  if (!detail::finite(toast.created_s) ||
      toast.created_s < 0.0)
    return detail::err("InvalidTimeRefused",
                       "created_s_not_finite_nonnegative");
  if (!detail::finite(toast.ttl_s) || toast.ttl_s < 0.0 ||
      toast.ttl_s > kMaxTtlSeconds120)
    return detail::err("InvalidTtlRefused",
                       "ttl_s_out_of_range_0_to_3600");
  if (toast.repeat_count == 0)
    return detail::err("InvalidRepeatRefused",
                       "repeat_count=0");
  return "";
}

inline std::string validate_queue120(
    const ToastQueue120& queue) {
  if (queue.capacity == 0 ||
      queue.capacity > kMaxCapacity120)
    return detail::err("InvalidCapacityRefused",
                       "capacity=" +
                           std::to_string(queue.capacity));
  if (queue.toasts.size() > queue.capacity)
    return detail::err("OverCapacityRefused",
                       "toasts=" +
                           std::to_string(queue.toasts.size()) +
                           " capacity=" +
                           std::to_string(queue.capacity));
  if (queue.next_id == 0)
    return detail::err("InvalidNextIdRefused", "next_id=0");
  for (std::size_t i = 0; i < queue.toasts.size(); ++i) {
    const std::string error =
        validate_toast120(queue.toasts[i]);
    if (!error.empty()) return error;
    if (queue.toasts[i].id == 0 ||
        queue.toasts[i].id >= queue.next_id)
      return detail::err("InvalidIdRefused",
                         "id=" + std::to_string(
                                     queue.toasts[i].id));
    for (std::size_t j = i + 1; j < queue.toasts.size();
         ++j) {
      if (queue.toasts[i].id == queue.toasts[j].id)
        return detail::err(
            "DuplicateIdRefused",
            "id=" + std::to_string(queue.toasts[i].id));
      if (!queue.toasts[i].dedup_key.empty() &&
          queue.toasts[i].dedup_key ==
              queue.toasts[j].dedup_key)
        return detail::err("DuplicateDedupKeyRefused",
                           "key=" +
                               queue.toasts[i].dedup_key);
    }
  }
  return "";
}

namespace detail {
inline std::string check_clock120(ToastQueue120* queue,
                                  double now_s,
                                  const char* what) {
  if (!finite(now_s) || now_s < 0.0)
    return err("InvalidTimeRefused",
               std::string(what) + ":now_not_finite_nonnegative");
  if (queue->clock_started && now_s < queue->last_now_s)
    return err("ClockRegressionRefused",
               std::string(what) + ":now_before_last_accepted");
  return "";
}
inline void accept_clock120(ToastQueue120* queue,
                            double now_s) {
  queue->last_now_s = now_s;
  queue->clock_started = true;
}
}  // namespace detail

struct PushSpec120 {
  Level120 level = Level120::Info;
  std::string title;
  std::string message;
  std::string dedup_key;
  double ttl_s = kDefaultTtlSeconds120;  // 0 = sticky
  std::string action_id;
  std::string action_label;
};

struct PushResult120 {
  std::string error;  // "" when accepted
  std::uint64_t id = 0;
  bool merged = false;
  std::size_t repeat_count = 0;
  std::size_t evicted = 0;  // this push evicted N
  std::uint64_t evicted_id = 0;
  bool ok() const { return error.empty(); }
};

// Push (or merge) one toast at time `now_s`.
// Transactional: a named refusal leaves the
// queue byte-identical. A dedup merge never
// evicts (the queue does not grow); a fresh
// push into a full queue evicts the oldest
// lowest-severity toast (errors last) and
// counts it.
inline PushResult120 push_toast120(ToastQueue120* queue,
                                   const PushSpec120& spec,
                                   double now_s) {
  PushResult120 out;
  if (queue == nullptr) {
    out.error = detail::err("NullTarget", "push_toast120");
    return out;
  }
  out.error = validate_queue120(*queue);
  if (!out.error.empty()) return out;
  Toast120 candidate;
  candidate.id = queue->next_id;
  candidate.level = spec.level;
  candidate.title = spec.title;
  candidate.message = spec.message;
  candidate.dedup_key = spec.dedup_key;
  candidate.created_s = now_s;
  candidate.ttl_s = spec.ttl_s;
  candidate.action_id = spec.action_id;
  candidate.action_label = spec.action_label;
  out.error = validate_toast120(candidate);
  if (!out.error.empty()) return out;
  out.error =
      detail::check_clock120(queue, now_s, "push_toast120");
  if (!out.error.empty()) return out;

  ToastQueue120 next = *queue;
  detail::accept_clock120(&next, now_s);
  if (!spec.dedup_key.empty()) {
    for (std::size_t i = 0; i < next.toasts.size(); ++i) {
      if (next.toasts[i].dedup_key != spec.dedup_key)
        continue;
      Toast120 merged = next.toasts[i];
      merged.level = spec.level;
      merged.title = spec.title;
      merged.message = spec.message;
      merged.created_s = now_s;
      merged.ttl_s = spec.ttl_s;
      merged.action_id = spec.action_id;
      merged.action_label = spec.action_label;
      merged.repeat_count += 1;
      next.toasts.erase(next.toasts.begin() +
                        static_cast<std::ptrdiff_t>(i));
      next.toasts.push_back(std::move(merged));
      next.merged_total += 1;
      out.id = next.toasts.back().id;
      out.merged = true;
      out.repeat_count = next.toasts.back().repeat_count;
      *queue = std::move(next);
      return out;
    }
  }
  if (next.toasts.size() >= next.capacity) {
    std::size_t victim = 0;
    for (std::size_t i = 1; i < next.toasts.size(); ++i) {
      if (level_severity120(next.toasts[i].level) <
          level_severity120(next.toasts[victim].level))
        victim = i;
    }
    out.evicted = 1;
    out.evicted_id = next.toasts[victim].id;
    next.toasts.erase(next.toasts.begin() +
                      static_cast<std::ptrdiff_t>(victim));
    next.evicted_total += 1;
  }
  next.next_id += 1;
  next.pushed_total += 1;
  out.id = candidate.id;
  out.repeat_count = 1;
  next.toasts.push_back(std::move(candidate));
  *queue = std::move(next);
  return out;
}

struct TickResult120 {
  std::string error;
  std::vector<std::uint64_t> expired_ids;
  bool ok() const { return error.empty(); }
};

// Expire timed toasts whose deadline has been
// reached (now >= created + ttl). Sticky toasts
// never expire. Clock regression refuses by
// name with the queue untouched.
inline TickResult120 tick120(ToastQueue120* queue,
                             double now_s) {
  TickResult120 out;
  if (queue == nullptr) {
    out.error = detail::err("NullTarget", "tick120");
    return out;
  }
  out.error = validate_queue120(*queue);
  if (!out.error.empty()) return out;
  out.error = detail::check_clock120(queue, now_s, "tick120");
  if (!out.error.empty()) return out;
  ToastQueue120 next = *queue;
  detail::accept_clock120(&next, now_s);
  std::vector<Toast120> kept;
  for (const Toast120& toast : next.toasts) {
    if (!toast.sticky() && now_s >= toast.expires_s()) {
      out.expired_ids.push_back(toast.id);
    } else {
      kept.push_back(toast);
    }
  }
  next.expired_total += out.expired_ids.size();
  next.toasts = std::move(kept);
  *queue = std::move(next);
  return out;
}

// Close one toast by id. Unknown id is a named
// refusal, queue untouched.
inline std::string dismiss120(ToastQueue120* queue,
                              std::uint64_t id) {
  if (queue == nullptr)
    return detail::err("NullTarget", "dismiss120");
  const std::string valid = validate_queue120(*queue);
  if (!valid.empty()) return valid;
  for (std::size_t i = 0; i < queue->toasts.size(); ++i) {
    if (queue->toasts[i].id != id) continue;
    queue->toasts.erase(queue->toasts.begin() +
                        static_cast<std::ptrdiff_t>(i));
    queue->dismissed_total += 1;
    return "";
  }
  return detail::err("UnknownToastRefused",
                     "dismiss120 id=" + std::to_string(id));
}

inline std::string clear120(ToastQueue120* queue) {
  if (queue == nullptr)
    return detail::err("NullTarget", "clear120");
  const std::string valid = validate_queue120(*queue);
  if (!valid.empty()) return valid;
  queue->dismissed_total += queue->toasts.size();
  queue->toasts.clear();
  return "";
}

struct ActionResult120 {
  std::string error;  // "" when the action ran
  std::uint64_t id = 0;
  std::string action_id;
  // The callback itself removed the toast (or a
  // merge moved it and it then expired inside
  // the callback): success, nothing left to
  // dismiss here.
  bool already_gone = false;
  bool ok() const { return error.empty(); }
};

// Transactional action dispatch. The callback
// receives a copy of the toast and returns ""
// on success or a named refusal. Refusal: the
// toast stays, the attempt is counted and the
// refusal is returned verbatim. Success: the
// toast is dismissed (not counted as a manual
// dismiss; action_run_total carries it).
inline ActionResult120 invoke_action120(
    ToastQueue120* queue, std::uint64_t id,
    const std::function<std::string(const Toast120&)>&
        callback) {
  ActionResult120 out;
  out.id = id;
  if (queue == nullptr) {
    out.error = detail::err("NullTarget", "invoke_action120");
    return out;
  }
  out.error = validate_queue120(*queue);
  if (!out.error.empty()) return out;
  const Toast120* found = queue->find(id);
  if (found == nullptr) {
    out.error = detail::err("UnknownToastRefused",
                            "invoke_action120 id=" +
                                std::to_string(id));
    return out;
  }
  if (!found->has_action()) {
    out.error = detail::err("NoActionRefused",
                            "invoke_action120 id=" +
                                std::to_string(id));
    return out;
  }
  if (!callback) {
    out.error = detail::err("NullCallbackRefused",
                            "invoke_action120 id=" +
                                std::to_string(id));
    return out;
  }
  const Toast120 snapshot = *found;
  out.action_id = snapshot.action_id;
  const std::string refusal = callback(snapshot);
  // The callback may have pushed / merged /
  // dismissed; re-find by id, never by index.
  for (std::size_t i = 0; i < queue->toasts.size(); ++i) {
    if (queue->toasts[i].id != id) continue;
    queue->toasts[i].action_attempts += 1;
    if (!refusal.empty()) {
      queue->action_refused_total += 1;
      out.error = refusal;
      return out;
    }
    queue->toasts.erase(queue->toasts.begin() +
                        static_cast<std::ptrdiff_t>(i));
    queue->action_run_total += 1;
    return out;
  }
  if (!refusal.empty()) {
    queue->action_refused_total += 1;
    out.error = refusal;
    return out;
  }
  queue->action_run_total += 1;
  out.already_gone = true;
  return out;
}

inline std::string describe120(
    const ToastQueue120& queue,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  return "Toast120 panels=" +
         std::to_string(registry.panels.size()) +
         " registered=false overlay=true"
         " toasts=" +
         std::to_string(queue.toasts.size()) +
         " capacity=" + std::to_string(queue.capacity) +
         " info=" +
         std::to_string(queue.count_level(Level120::Info)) +
         " success=" +
         std::to_string(
             queue.count_level(Level120::Success)) +
         " warning=" +
         std::to_string(
             queue.count_level(Level120::Warning)) +
         " error=" +
         std::to_string(queue.count_level(Level120::Error)) +
         " pushed=" + std::to_string(queue.pushed_total) +
         " merged=" + std::to_string(queue.merged_total) +
         " evicted=" + std::to_string(queue.evicted_total) +
         " expired=" + std::to_string(queue.expired_total) +
         " dismissed=" +
         std::to_string(queue.dismissed_total) +
         " action_run=" +
         std::to_string(queue.action_run_total) +
         " action_refused=" +
         std::to_string(queue.action_refused_total) +
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " a3_online_authorized=false";
}

// ---- Overlay rendering ----------------------------
struct CardRect120 {
  std::uint64_t id = 0;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
  float close_x0 = 0.0f;
  float close_y0 = 0.0f;
  float close_x1 = 0.0f;
  float close_y1 = 0.0f;
  float action_x0 = 0.0f;
  float action_y0 = 0.0f;
  float action_x1 = 0.0f;
  float action_y1 = 0.0f;
  bool has_action_rect = false;
};

struct OverlayProbe120 {
  std::string error;
  int drawn = 0;
  int info_drawn = 0;
  int success_drawn = 0;
  int warning_drawn = 0;
  int error_drawn = 0;
  int repeat_badges = 0;
  int progress_bars = 0;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
  std::vector<CardRect120> cards;
  // Click requests for the host to perform;
  // rendering itself never mutates the queue.
  std::uint64_t clicked_close_id = 0;
  std::uint64_t clicked_action_id = 0;
  std::string clicked_action;
  bool ok() const { return error.empty(); }
};

inline constexpr float kCardWidth120 = 360.0f;
inline constexpr float kCardGap120 = 8.0f;
inline constexpr float kOverlayMargin120 = 16.0f;
// Bottom offset above the 24px status bar.
inline constexpr float kOverlayBottom120 = 40.0f;

namespace detail {
inline ImVec4 token_color120(const theme108::Theme& theme,
                             theme108::Token token,
                             theme108::Color fallback) {
  return theme108::to_imvec4(
      theme.color_or(token, fallback));
}
inline float card_height120(const Toast120& toast,
                            float text_width) {
  const float line = ImGui::GetTextLineHeight();
  float height = 12.0f + line;  // top pad + title row
  if (!toast.message.empty()) {
    const ImVec2 size = ImGui::CalcTextSize(
        toast.message.c_str(), nullptr, false, text_width);
    height += 4.0f + size.y;
  }
  height += 8.0f + ImGui::GetFrameHeight();  // buttons
  height += 12.0f;                           // bottom pad
  if (!toast.sticky()) height += 3.0f;       // time bar
  return height;
}
}  // namespace detail

// Draw the bottom-right toast stack inside an
// already-begun ImGui frame. The caller ticks
// expiry first (tick120) and performs any
// close / action click the probe reports.
// `bottom_offset` lifts the stack above the
// status bar. An empty queue draws no card and
// is not an error, but still Begins a 1x1
// transparent window: ImGui sinks windows that
// are not begun for a frame to the back of the
// display order, and a toast arriving after an
// empty spell would otherwise render (and hit
// -test) underneath the dock windows.
inline std::string render_overlay120(
    const ToastQueue120& queue,
    const theme108::Theme& theme,
    i18n106::Language language, double now_s,
    OverlayProbe120* probe,
    float bottom_offset = kOverlayBottom120) {
  OverlayProbe120 local;
  OverlayProbe120& out = probe != nullptr ? *probe : local;
  out = OverlayProbe120();
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_overlay120");
    return out.error;
  }
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  // Idle 1x1 window (see header note): begun on
  // every path with a live context -- empty
  // queue and named refusals alike -- so the
  // overlay keeps its display order.
  const auto begin_idle = [&display]() {
    // 32x32: at/below the default WindowMinSize
    // a forced 1x1 size is clamped and the
    // window state stops tracking the request.
    ImGui::SetNextWindowPos(
        ImVec2(display.x - 32.0f, display.y - 32.0f),
        ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(32.0f, 32.0f),
                             ImGuiCond_Always);
    const ImGuiWindowFlags idle_flags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoNav |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoInputs;
    ImGui::Begin("###toast_overlay120", nullptr, idle_flags);
    ImGui::End();
  };
  out.error = validate_queue120(queue);
  if (!out.error.empty()) {
    begin_idle();
    return out.error;
  }
  out.error = theme108::validate_theme(theme);
  if (!out.error.empty()) {
    begin_idle();
    return out.error;
  }
  if (!detail::finite(now_s) || now_s < 0.0) {
    out.error = detail::err("InvalidTimeRefused",
                            "render_overlay120");
    begin_idle();
    return out.error;
  }
  if (queue.toasts.empty()) {
    begin_idle();
    return "";
  }

  const Copy120 copy = copy120(language);
  const float width =
      std::min(kCardWidth120,
               std::max(200.0f, display.x - 32.0f));
  const float text_width = width - 12.0f - 12.0f - 4.0f;
  float total_height = 0.0f;
  for (const Toast120& toast : queue.toasts)
    total_height +=
        detail::card_height120(toast, text_width) +
        kCardGap120;
  total_height -= kCardGap120;
  const float x = display.x - width - kOverlayMargin120;
  const float y = display.y - bottom_offset - total_height;
  out.x0 = x;
  out.y0 = y;
  out.x1 = x + width;
  out.y1 = y + total_height;

  const ImVec4 card_bg = detail::token_color120(
      theme, theme108::Token::PanelAlt,
      theme108::gray(28));
  const ImVec4 card_edge = detail::token_color120(
      theme, theme108::Token::BorderStrong,
      theme108::gray(74));
  const ImVec4 text_color = detail::token_color120(
      theme, theme108::Token::Text, theme108::gray(242));
  const ImVec4 secondary = detail::token_color120(
      theme, theme108::Token::TextSecondary,
      theme108::gray(184));

  ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(width, total_height),
                           ImGuiCond_Always);
  ImGui::PushStyleColor(ImGuiCol_WindowBg,
                        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
  ImGui::PushStyleColor(ImGuiCol_Border,
                        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                      ImVec2(0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  const ImGuiWindowFlags flags =
      ImGuiWindowFlags_NoTitleBar |
      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
      ImGuiWindowFlags_NoScrollbar |
      ImGuiWindowFlags_NoSavedSettings |
      ImGuiWindowFlags_NoFocusOnAppearing |
      ImGuiWindowFlags_NoNav |
      ImGuiWindowFlags_NoBackground;
  if (ImGui::Begin("###toast_overlay120", nullptr, flags)) {
    if (ImGuiWindow* window =
            ImGui::FindWindowByName("###toast_overlay120");
        window != nullptr)
      ImGui::BringWindowToDisplayFront(window);
    // Probe reports the window's actual rect, not
    // just the requested one.
    const ImVec2 actual_pos = ImGui::GetWindowPos();
    const ImVec2 actual_size = ImGui::GetWindowSize();
    out.x0 = actual_pos.x;
    out.y0 = actual_pos.y;
    out.x1 = actual_pos.x + actual_size.x;
    out.y1 = actual_pos.y + actual_size.y;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    float card_y = y;
    for (const Toast120& toast : queue.toasts) {
      const float height =
          detail::card_height120(toast, text_width);
      const ImVec4 level_color = detail::token_color120(
          theme, level_token120(toast.level),
          theme108::gray(184));
      draw->AddRectFilled(ImVec2(x, card_y),
                          ImVec2(x + width, card_y + height),
                          ImGui::ColorConvertFloat4ToU32(
                              card_bg),
                          6.0f);
      draw->AddRect(ImVec2(x, card_y),
                    ImVec2(x + width, card_y + height),
                    ImGui::ColorConvertFloat4ToU32(card_edge),
                    6.0f);
      draw->AddRectFilled(
          ImVec2(x, card_y), ImVec2(x + 4.0f, card_y + height),
          ImGui::ColorConvertFloat4ToU32(level_color), 2.0f);
      if (!toast.sticky()) {
        const double remaining =
            toast.expires_s() - now_s;
        const double fraction =
            toast.ttl_s > 0.0
                ? std::clamp(remaining / toast.ttl_s, 0.0,
                             1.0)
                : 0.0;
        const float bar_y = card_y + height - 3.0f;
        draw->AddRectFilled(
            ImVec2(x + 4.0f, bar_y),
            ImVec2(x + 4.0f +
                       static_cast<float>(fraction) *
                           (width - 4.0f),
                   card_y + height),
            ImGui::ColorConvertFloat4ToU32(level_color));
        ++out.progress_bars;
      }

      CardRect120 rect;
      rect.id = toast.id;
      rect.x0 = x;
      rect.y0 = card_y;
      rect.x1 = x + width;
      rect.y1 = card_y + height;

      ImGui::PushID(static_cast<int>(toast.id));
      ImGui::SetCursorScreenPos(
          ImVec2(x + 16.0f, card_y + 12.0f));
      ImGui::PushStyleColor(ImGuiCol_Text, level_color);
      ImGui::Text("%s", copy.level_label(toast.level).c_str());
      ImGui::PopStyleColor();
      if (!toast.title.empty()) {
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, text_color);
        ImGui::Text("%s", toast.title.c_str());
        ImGui::PopStyleColor();
      }
      if (toast.repeat_count > 1) {
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, secondary);
        ImGui::Text("x%zu", toast.repeat_count);
        ImGui::PopStyleColor();
        ++out.repeat_badges;
      }
      if (!toast.message.empty()) {
        ImGui::SetCursorScreenPos(ImVec2(
            x + 16.0f,
            card_y + 12.0f + ImGui::GetTextLineHeight() +
                4.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, secondary);
        ImGui::PushTextWrapPos(x + width - 12.0f);
        ImGui::TextWrapped("%s", toast.message.c_str());
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
      }
      const float button_y =
          card_y + height - 12.0f -
          ImGui::GetFrameHeight() -
          (toast.sticky() ? 0.0f : 3.0f);
      ImGui::SetCursorScreenPos(
          ImVec2(x + 16.0f, button_y));
      if (toast.has_action()) {
        if (ImGui::Button(toast.action_label.c_str())) {
          out.clicked_action_id = toast.id;
          out.clicked_action = toast.action_id;
        }
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        rect.action_x0 = min.x;
        rect.action_y0 = min.y;
        rect.action_x1 = max.x;
        rect.action_y1 = max.y;
        rect.has_action_rect = true;
        ImGui::SameLine();
      }
      if (ImGui::Button(copy.close.c_str()))
        out.clicked_close_id = toast.id;
      const ImVec2 close_min = ImGui::GetItemRectMin();
      const ImVec2 close_max = ImGui::GetItemRectMax();
      rect.close_x0 = close_min.x;
      rect.close_y0 = close_min.y;
      rect.close_x1 = close_max.x;
      rect.close_y1 = close_max.y;
      ImGui::PopID();

      out.cards.push_back(rect);
      ++out.drawn;
      switch (toast.level) {
        case Level120::Info: ++out.info_drawn; break;
        case Level120::Success: ++out.success_drawn; break;
        case Level120::Warning: ++out.warning_drawn; break;
        case Level120::Error: ++out.error_drawn; break;
      }
      card_y += height + kCardGap120;
    }
  }
  ImGui::End();
  ImGui::PopStyleVar(2);
  ImGui::PopStyleColor(2);
  return "";
}

// ---- Whole-window evidence frame ------------------
// One whole-editor-window frame inside an
// already-begun ImGui frame, mirroring the editor
// chrome for evidence; it is not EditorApp::frame
// (which needs an RHI device). The toast overlay
// body is the real render_overlay120 over the
// caller's queue (ticked at `now_s` here, the
// same order EditorApp::frame uses). Real
// window / real click / GPU NOT_VERIFIED.
struct WholeWindowProbe120 {
  std::string error;
  int menu_labels = 0;
  int panel_titles = 0;
  std::size_t view_menu_items = 0;
  std::size_t dock_seed_entries = 0;
  std::size_t expired_this_frame = 0;
  OverlayProbe120 overlay;
  bool ok() const { return error.empty(); }
};

inline std::string render_whole_window120(
    ToastQueue120* queue,
    const settings110::EditorSettings110& settings,
    const settings111::LocalizedCopy111& copy,
    const theme108::Theme& theme, double now_s,
    WholeWindowProbe120* probe,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  WholeWindowProbe120 local;
  WholeWindowProbe120& out = probe != nullptr ? *probe : local;
  out = WholeWindowProbe120();
  if (queue == nullptr) {
    out.error = detail::err("NullTarget",
                            "render_whole_window120");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_whole_window120");
    return out.error;
  }
  if (!copy.ok()) {
    out.error = copy.error;
    return out.error;
  }
  const std::string valid =
      settings110::validate_settings110(settings, registry);
  if (!valid.empty()) {
    out.error = valid;
    return out.error;
  }
  const window75::ViewMenu view_menu =
      window75::build_view_menu(registry, settings.visibility);
  if (!view_menu.ok()) {
    out.error = view_menu.error;
    return out.error;
  }
  out.view_menu_items = view_menu.item_count;
  const window75::DockSeed seed =
      window75::build_dock_seed(registry, settings.visibility);
  if (!seed.ok()) {
    out.error = seed.error;
    return out.error;
  }
  out.dock_seed_entries = seed.entries.size();
  const TickResult120 tick = tick120(queue, now_s);
  if (!tick.ok()) {
    out.error = tick.error;
    return out.error;
  }
  out.expired_this_frame = tick.expired_ids.size();

  const ImVec2 display = ImGui::GetIO().DisplaySize;
  if (ImGui::BeginMainMenuBar()) {
    for (const char* key : recent118::kEvidenceMenuKeys118) {
      const std::string label = copy.label(key);
      const bool open = ImGui::BeginMenu(label.c_str());
      ++out.menu_labels;
      if (open) {
        ImGui::MenuItem("Panels", nullptr, false, false);
        ImGui::EndMenu();
      }
    }
    ImGui::Separator();
    ImGui::Text("Panels (%zu)", out.view_menu_items);
    ImGui::EndMainMenuBar();
  }
  const float menu_height = ImGui::GetFrameHeight();
  const float left_width = 320.0f;
  const float status_height = 24.0f;
  const float body_height =
      display.y - menu_height - status_height;

  ImGui::SetNextWindowPos(ImVec2(0.0f, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(left_width, body_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse;
  if (ImGui::Begin("Panels###panels120", nullptr,
                   panel_flags)) {
    for (const char* id : recent118::kEvidencePanelIds118) {
      ImGui::Text("  %s", copy.panel_title(id).c_str());
      ++out.panel_titles;
    }
    ImGui::Separator();
    ImGui::Text("panels=%zu stubs=%zu", out.view_menu_items,
                recent118::stub_remaining118(registry));
    ImGui::TextWrapped("%s",
                       describe120(*queue, registry).c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(ImVec2(left_width, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, body_height),
      ImGuiCond_Always);
  if (ImGui::Begin("Viewport###viewport120", nullptr,
                   panel_flags)) {
    ImGui::TextWrapped(
        "%s",
        copy120(settings.language.current)
            .notifications.c_str());
    ImGui::TextWrapped("%s",
                       describe120(*queue, registry).c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(0.0f, display.y - status_height),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(display.x, status_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags status_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse |
      ImGuiWindowFlags_NoTitleBar |
      ImGuiWindowFlags_NoScrollbar;
  if (ImGui::Begin("StatusBar###status120", nullptr,
                   status_flags)) {
    ImGui::Text("Saved | Objects: 0 | Theme: %s | Ready",
                theme.name.c_str());
  }
  ImGui::End();

  const std::string error = render_overlay120(
      *queue, theme, settings.language.current, now_s,
      &out.overlay);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  return "";
}

}  // namespace wf::editor::toast120
