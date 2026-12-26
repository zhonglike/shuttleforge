// 120th cut B group: editor notification /
// toast system (editor_toast120.h, mounted in
// EditorApp as a bottom-right overlay).
// Covers:
//   - queue model: four levels, monotonic ids,
//     caller-supplied time, named transactional
//     refusals (empty / oversize / bad ttl /
//     action shape / invalid level / clock
//     regression / corrupt queue) with the queue
//     byte-identical after every refusal;
//   - de-duplication merge: repeat count, title /
//     message / action refresh, expiry restart,
//     move to newest, no eviction on merge into
//     a full queue;
//   - capacity eviction counted: oldest
//     lowest-severity first, errors last, the
//     just-pushed toast never evicts itself;
//   - timeout expiry at the deadline boundary,
//     sticky toasts survive, expired ids named;
//   - close / clear with unknown-id refusal;
//   - transactional action dispatch: success
//     dismisses, named callback refusal keeps
//     the toast (attempt counted), unknown id /
//     no action / null callback refused, a
//     callback that re-pushes the same dedup key
//     (failed retry) merges instead of doubling,
//     a callback that removes its own toast is
//     already_gone success;
//   - registration verdict: overlay, not a
//     panel -- registry stays 68, describe says
//     registered=false, counters explicit;
//   - authored zh copy in the CJK atlas merge
//     (i18n106 authored_toast list + cjk112),
//     every drawn zh codepoint covered, glyphs
//     resolve in the UiContext font;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (four
//     levels stacked bottom-right, repeat badge,
//     progress bars, action + close buttons),
//     injected close / action clicks reported
//     through the probe and performed through
//     the data API.
// Fixture paths are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO only);
// EditorApp::frame needs an RHI device, so the
// evidence mirrors the chrome around the real
// overlay body (editor_app.cpp is syntax-checked
// separately; its event hooks drive exactly the
// push / tick / invoke paths exercised here).
// A3 unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext and
// vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Wshadow -Werror
//   tests/test_editor120.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance120-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/editor_toast120.h"
#include "weftforge/editor/ui_context.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}

namespace ts = wf::editor::toast120;
namespace rc = wf::editor::recent118;
namespace s110 = wf::editor::settings110;
namespace s111 = wf::editor::settings111;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
using wf::editor::UiContext;
using Level = ts::Level120;

ts::PushSpec120 spec(Level level, const char* title,
                     const char* message,
                     const char* dedup = "",
                     double ttl = 6.0,
                     const char* action_id = "",
                     const char* action_label = "") {
  ts::PushSpec120 out;
  out.level = level;
  out.title = title;
  out.message = message;
  out.dedup_key = dedup;
  out.ttl_s = ttl;
  out.action_id = action_id;
  out.action_label = action_label;
  return out;
}

void test_flags_levels() {
  check(ts::kEditorAppMounted &&
            !ts::kRegisteredAsPanel &&
            ts::kAppPanelCount120 == 68 &&
            !ts::kRealWindowVerified &&
            !ts::kRealClickVerified &&
            !ts::kGpuUploadVerified && !ts::kA3Authorized &&
            !ts::kBeyondUeClaimed,
        "120 flags overlay not panel real window not verified");
  check(rc::app_registry118().panels.size() == 68 &&
            rc::stub_remaining118(rc::app_registry118()) == 0,
        "registry stays 68 stubs 0");
  check(std::string(ts::level_name120(Level::Info)) ==
                "info" &&
            std::string(ts::level_name120(Level::Success)) ==
                "success" &&
            std::string(ts::level_name120(Level::Warning)) ==
                "warning" &&
            std::string(ts::level_name120(Level::Error)) ==
                "error",
        "level names four");
  check(ts::level_token120(Level::Warning) ==
                th::Token::Warning &&
            ts::level_token120(Level::Error) ==
                th::Token::Error &&
            ts::level_token120(Level::Success) ==
                th::Token::Accent &&
            ts::level_token120(Level::Info) ==
                th::Token::TextSecondary,
        "level tokens theme warning error chromatic only");
  check(ts::level_severity120(Level::Info) <
                ts::level_severity120(Level::Success) &&
            ts::level_severity120(Level::Success) <
                ts::level_severity120(Level::Warning) &&
            ts::level_severity120(Level::Warning) <
                ts::level_severity120(Level::Error),
        "severity order info success warning error");
  const ts::Copy120 en = ts::copy120(i18n::Language::En);
  const ts::Copy120 zh = ts::copy120(i18n::Language::ZhCn);
  check(en.level_label(Level::Error) == "Error" &&
            en.close == "Close" && en.retry == "Retry" &&
            zh.level_label(Level::Error) == "错误" &&
            zh.close == "关闭" && zh.retry == "重试" &&
            zh.project_saved == "项目已保存",
        "copy en zh level close retry saved");
}

void test_push_validation() {
  ts::ToastQueue120 queue;
  const ts::PushResult120 first = ts::push_toast120(
      &queue, spec(Level::Success, "Project saved",
                   "Scene and manifest written to disk.",
                   "project.save.success", 4.0),
      10.0);
  check(first.ok() && first.id == 1 && !first.merged &&
            first.repeat_count == 1 && first.evicted == 0 &&
            queue.toasts.size() == 1 &&
            queue.pushed_total == 1,
        "push first toast id 1");
  const ts::PushResult120 second = ts::push_toast120(
      &queue, spec(Level::Info, "Theme changed", "dark",
                   "theme.changed", 3.0),
      11.0);
  check(second.ok() && second.id == 2 &&
            queue.count_level(Level::Success) == 1 &&
            queue.count_level(Level::Info) == 1 &&
            queue.find(2) != nullptr &&
            queue.find(99) == nullptr,
        "push second monotonic id level counts");

  // Every refusal is named and transactional.
  const ts::ToastQueue120 before = queue;
  const auto refused = [&](const ts::PushSpec120& bad,
                           double now, const char* needle,
                           const char* what) {
    const ts::PushResult120 result =
        ts::push_toast120(&queue, bad, now);
    check(!result.ok() && contains(result.error, needle) &&
              queue == before,
          what);
  };
  refused(spec(Level::Info, "", ""), 12.0,
          "EmptyToastRefused", "empty toast refused untouched");
  ts::PushSpec120 long_title =
      spec(Level::Info, "x", "y");
  long_title.title = std::string(161, 'x');
  refused(long_title, 12.0, "TitleTooLongRefused",
          "long title refused untouched");
  ts::PushSpec120 long_message =
      spec(Level::Info, "x", "y");
  long_message.message = std::string(513, 'y');
  refused(long_message, 12.0, "MessageTooLongRefused",
          "long message refused untouched");
  refused(spec(Level::Info, "x", "y", "", -1.0), 12.0,
          "InvalidTtlRefused", "negative ttl refused");
  refused(spec(Level::Info, "x", "y", "",
               std::numeric_limits<double>::quiet_NaN()),
          12.0, "InvalidTtlRefused", "nan ttl refused");
  refused(spec(Level::Info, "x", "y", "", 3601.0), 12.0,
          "InvalidTtlRefused", "oversize ttl refused");
  refused(spec(Level::Error, "x", "y", "", 0.0, "retry_save",
               ""),
          12.0, "ActionShapeRefused",
          "action id without label refused");
  refused(spec(Level::Error, "x", "y", "", 0.0, "", "Retry"),
          12.0, "ActionShapeRefused",
          "action label without id refused");
  ts::PushSpec120 bad_level = spec(Level::Info, "x", "y");
  bad_level.level = static_cast<Level>(9);
  refused(bad_level, 12.0, "InvalidLevelRefused",
          "invalid level refused untouched");
  refused(spec(Level::Info, "x", "y"), 5.0,
          "ClockRegressionRefused",
          "clock regression refused untouched");
  refused(spec(Level::Info, "x", "y"),
          std::numeric_limits<double>::infinity(),
          "InvalidTimeRefused", "infinite now refused");
  check(contains(ts::push_toast120(nullptr,
                                   spec(Level::Info, "x", "y"),
                                   12.0)
                     .error,
                 "NullTarget"),
        "push null queue refused named");

  // Corrupt queue state refuses before mutation.
  ts::ToastQueue120 corrupt;
  corrupt.capacity = 0;
  check(contains(ts::push_toast120(
                     &corrupt, spec(Level::Info, "x", "y"), 0.0)
                     .error,
                 "InvalidCapacityRefused"),
        "zero capacity queue refused");
  ts::ToastQueue120 dup = queue;
  dup.toasts.push_back(dup.toasts.front());
  dup.capacity = 5;
  check(contains(ts::validate_queue120(dup),
                 "DuplicateIdRefused"),
        "duplicate id queue invalid named");
  ts::ToastQueue120 dup_key = queue;
  dup_key.toasts[1].dedup_key =
      dup_key.toasts[0].dedup_key;
  check(contains(ts::validate_queue120(dup_key),
                 "DuplicateDedupKeyRefused"),
        "duplicate dedup key queue invalid named");
}

void test_dedup_merge() {
  ts::ToastQueue120 queue;
  queue.capacity = 2;
  const ts::PushResult120 error_push = ts::push_toast120(
      &queue,
      spec(Level::Error, "Save failed", "disk full",
           "error:disk full", 0.0, "retry_save", "Retry"),
      0.0);
  (void)ts::push_toast120(
      &queue, spec(Level::Info, "Theme changed", "dark",
                   "theme.changed", 3.0),
      1.0);
  check(queue.toasts.size() == 2 &&
            queue.toasts.front().id == error_push.id,
        "dedup fixture full queue error oldest");
  // Same dedup key into a full queue: merges,
  // never evicts, moves to newest, refreshes.
  const ts::PushResult120 merged = ts::push_toast120(
      &queue,
      spec(Level::Error, "Save failed", "disk full again",
           "error:disk full", 0.0, "retry_save", "Retry"),
      2.0);
  check(merged.ok() && merged.merged &&
            merged.id == error_push.id &&
            merged.repeat_count == 2 && merged.evicted == 0 &&
            queue.toasts.size() == 2 &&
            queue.evicted_total == 0 &&
            queue.merged_total == 1 &&
            queue.toasts.back().id == error_push.id &&
            queue.toasts.back().message ==
                "disk full again" &&
            queue.toasts.back().created_s == 2.0,
        "dedup merge repeat newest refresh no eviction");
  const ts::PushResult120 merged_again = ts::push_toast120(
      &queue,
      spec(Level::Warning, "Save failed", "still failing",
           "error:disk full", 10.0),
      3.0);
  check(merged_again.merged &&
            merged_again.repeat_count == 3 &&
            queue.toasts.back().level == Level::Warning &&
            !queue.toasts.back().has_action() &&
            queue.toasts.back().expires_s() == 13.0 &&
            queue.merged_total == 2 &&
            queue.pushed_total == 2,
        "dedup merge level action ttl refresh counted");
  // Empty dedup key never merges.
  ts::ToastQueue120 plain;
  (void)ts::push_toast120(
      &plain, spec(Level::Info, "Note", "same"), 0.0);
  const ts::PushResult120 plain_second = ts::push_toast120(
      &plain, spec(Level::Info, "Note", "same"), 1.0);
  check(!plain_second.merged && plain.toasts.size() == 2,
        "empty dedup key stacks");
}

void test_eviction() {
  ts::ToastQueue120 queue;
  queue.capacity = 3;
  const ts::PushResult120 err = ts::push_toast120(
      &queue, spec(Level::Error, "Save failed", "disk full",
                   "e1", 0.0),
      0.0);
  const ts::PushResult120 info = ts::push_toast120(
      &queue, spec(Level::Info, "Theme changed", "dark",
                   "i1", 30.0),
      1.0);
  (void)ts::push_toast120(
      &queue, spec(Level::Warning, "Interrupted save",
                   "projects/alpha/save.tmp", "w1", 0.0),
      2.0);
  // Full: the info toast evicts before the older
  // error; eviction is counted and named by id.
  const ts::PushResult120 pushed = ts::push_toast120(
      &queue, spec(Level::Success, "Project saved", "ok",
                   "s1", 4.0),
      3.0);
  check(pushed.ok() && pushed.evicted == 1 &&
            pushed.evicted_id == info.id &&
            queue.find(info.id) == nullptr &&
            queue.find(err.id) != nullptr &&
            queue.evicted_total == 1 &&
            queue.toasts.size() == 3,
        "eviction oldest lowest severity error kept counted");
  // Next eviction takes the success (severity 1)
  // before warning / error.
  const ts::PushResult120 pushed2 = ts::push_toast120(
      &queue, spec(Level::Info, "Language changed", "en",
                   "i2", 3.0),
      4.0);
  check(pushed2.evicted_id == pushed.id &&
            queue.evicted_total == 2,
        "eviction success before warning error");
  // A queue of errors evicts its oldest error,
  // never the just-pushed one.
  ts::ToastQueue120 errors;
  errors.capacity = 2;
  const ts::PushResult120 e1 = ts::push_toast120(
      &errors, spec(Level::Error, "A", "a", "a", 0.0), 0.0);
  (void)ts::push_toast120(
      &errors, spec(Level::Error, "B", "b", "b", 0.0), 1.0);
  const ts::PushResult120 e3 = ts::push_toast120(
      &errors, spec(Level::Error, "C", "c", "c", 0.0), 2.0);
  check(e3.evicted_id == e1.id &&
            errors.find(e3.id) != nullptr &&
            errors.toasts.size() == 2,
        "eviction all errors oldest just pushed kept");
  // Capacity 1 keeps only the newest.
  ts::ToastQueue120 single;
  single.capacity = 1;
  (void)ts::push_toast120(
      &single, spec(Level::Info, "A", "a", "a", 30.0), 0.0);
  const ts::PushResult120 only = ts::push_toast120(
      &single, spec(Level::Info, "B", "b", "b", 30.0), 1.0);
  check(single.toasts.size() == 1 &&
            single.toasts.front().id == only.id &&
            single.evicted_total == 1,
        "capacity one keeps newest counted");
}

void test_expiry_dismiss() {
  ts::ToastQueue120 queue;
  const ts::PushResult120 timed = ts::push_toast120(
      &queue, spec(Level::Success, "Project saved", "ok",
                   "s", 4.0),
      10.0);
  const ts::PushResult120 sticky = ts::push_toast120(
      &queue, spec(Level::Error, "Save failed", "disk full",
                   "e", 0.0, "retry_save", "Retry"),
      10.0);
  const ts::TickResult120 early = ts::tick120(&queue, 13.9);
  check(early.ok() && early.expired_ids.empty() &&
            queue.toasts.size() == 2,
        "tick before deadline keeps timed toast");
  const ts::TickResult120 boundary =
      ts::tick120(&queue, 14.0);
  check(boundary.ok() && boundary.expired_ids.size() == 1 &&
            boundary.expired_ids.front() == timed.id &&
            queue.toasts.size() == 1 &&
            queue.toasts.front().id == sticky.id &&
            queue.expired_total == 1,
        "tick at deadline expires sticky survives counted");
  const ts::ToastQueue120 before = queue;
  const ts::TickResult120 regression =
      ts::tick120(&queue, 1.0);
  check(!regression.ok() &&
            contains(regression.error,
                     "ClockRegressionRefused") &&
            queue == before,
        "tick clock regression refused untouched");
  check(contains(ts::tick120(nullptr, 0.0).error,
                 "NullTarget"),
        "tick null refused named");
  check(contains(ts::dismiss120(&queue, 999),
                 "UnknownToastRefused") &&
            queue == before,
        "dismiss unknown refused untouched");
  check(ts::dismiss120(&queue, sticky.id).empty() &&
            queue.toasts.empty() &&
            queue.dismissed_total == 1,
        "dismiss close removes counted");
  (void)ts::push_toast120(
      &queue, spec(Level::Info, "A", "a", "a", 30.0), 20.0);
  (void)ts::push_toast120(
      &queue, spec(Level::Info, "B", "b", "b", 30.0), 21.0);
  check(ts::clear120(&queue).empty() &&
            queue.toasts.empty() &&
            queue.dismissed_total == 3,
        "clear dismisses all counted");
  check(contains(ts::clear120(nullptr), "NullTarget"),
        "clear null refused named");
}

void test_action_dispatch() {
  ts::ToastQueue120 queue;
  const ts::PushResult120 error_push = ts::push_toast120(
      &queue,
      spec(Level::Error, "Save failed", "disk full",
           "error:disk full", 0.0, "retry_save", "Retry"),
      0.0);
  const ts::PushResult120 plain = ts::push_toast120(
      &queue, spec(Level::Info, "Theme changed", "dark",
                   "theme.changed", 30.0),
      1.0);
  // Named refusals before any callback runs.
  bool called = false;
  const auto ok_callback =
      [&called](const ts::Toast120&) -> std::string {
    called = true;
    return "";
  };
  check(contains(ts::invoke_action120(&queue, 999, ok_callback)
                     .error,
                 "UnknownToastRefused") &&
            !called,
        "invoke unknown refused callback not run");
  check(contains(
            ts::invoke_action120(&queue, plain.id, ok_callback)
                .error,
            "NoActionRefused") &&
            !called,
        "invoke no action refused callback not run");
  check(contains(ts::invoke_action120(&queue, error_push.id,
                                      nullptr)
                     .error,
                 "NullCallbackRefused"),
        "invoke null callback refused named");
  check(contains(ts::invoke_action120(nullptr, 1, ok_callback)
                     .error,
                 "NullTarget"),
        "invoke null queue refused named");

  // Callback refusal: toast stays, attempt and
  // refusal counted, refusal returned verbatim.
  const ts::ActionResult120 refused = ts::invoke_action120(
      &queue, error_push.id,
      [](const ts::Toast120& toast) -> std::string {
        return "SaveRetryRefused:action_id=" + toast.action_id;
      });
  check(!refused.ok() &&
            contains(refused.error, "SaveRetryRefused") &&
            refused.action_id == "retry_save" &&
            queue.find(error_push.id) != nullptr &&
            queue.find(error_push.id)->action_attempts == 1 &&
            queue.action_refused_total == 1 &&
            queue.action_run_total == 0,
        "invoke refusal toast stays attempt counted");

  // Failed retry re-pushes the same dedup key
  // from inside the callback: merges (repeat
  // badge) instead of doubling, toast stays.
  const ts::ActionResult120 retry_failed =
      ts::invoke_action120(
          &queue, error_push.id,
          [&queue](const ts::Toast120&) -> std::string {
            (void)ts::push_toast120(
                &queue,
                spec(Level::Error, "Save failed",
                     "disk full", "error:disk full", 0.0,
                     "retry_save", "Retry"),
                2.0);
            return "disk full";
          });
  check(!retry_failed.ok() &&
            queue.toasts.size() == 2 &&
            queue.find(error_push.id) != nullptr &&
            queue.find(error_push.id)->repeat_count == 2 &&
            queue.merged_total == 1 &&
            queue.action_refused_total == 2,
        "invoke failed retry merges dedup toast stays");

  // Success: callback pushes the success toast,
  // the error toast is dismissed by the invoke.
  const ts::ActionResult120 ran = ts::invoke_action120(
      &queue, error_push.id,
      [&queue](const ts::Toast120&) -> std::string {
        (void)ts::push_toast120(
            &queue,
            spec(Level::Success, "Project saved", "ok",
                 "project.save.success", 4.0),
            3.0);
        return "";
      });
  check(ran.ok() && !ran.already_gone &&
            queue.find(error_push.id) == nullptr &&
            queue.count_level(Level::Success) == 1 &&
            queue.action_run_total == 1 &&
            queue.dismissed_total == 0,
        "invoke success dismisses action counted");

  // Callback removes its own toast: already_gone.
  const ts::PushResult120 self = ts::push_toast120(
      &queue,
      spec(Level::Warning, "Interrupted save", "tmp", "w",
           0.0, "open_recent_projects", "Open recent"),
      4.0);
  const ts::ActionResult120 gone = ts::invoke_action120(
      &queue, self.id,
      [&queue](const ts::Toast120& toast) -> std::string {
        return ts::dismiss120(&queue, toast.id);
      });
  check(gone.ok() && gone.already_gone &&
            queue.find(self.id) == nullptr &&
            queue.action_run_total == 2,
        "invoke callback removed toast already gone");
}

void test_describe() {
  ts::ToastQueue120 queue;
  queue.capacity = 2;
  (void)ts::push_toast120(
      &queue, spec(Level::Error, "Save failed", "disk full",
                   "e", 0.0, "retry_save", "Retry"),
      0.0);
  (void)ts::push_toast120(
      &queue, spec(Level::Error, "Save failed", "disk full",
                   "e", 0.0, "retry_save", "Retry"),
      1.0);
  (void)ts::push_toast120(
      &queue, spec(Level::Info, "Theme changed", "dark", "i",
                   2.0),
      1.0);
  (void)ts::push_toast120(
      &queue, spec(Level::Success, "Project saved", "ok",
                   "s", 4.0),
      2.0);
  (void)ts::tick120(&queue, 10.0);
  const std::string describe = ts::describe120(queue);
  check(contains(describe, "Toast120 panels=68") &&
            contains(describe, "registered=false") &&
            contains(describe, "overlay=true") &&
            contains(describe, "merged=1") &&
            contains(describe, "evicted=1") &&
            contains(describe, "expired=1") &&
            contains(describe, "real_window=NOT_VERIFIED") &&
            contains(describe, "real_click=NOT_VERIFIED") &&
            contains(describe, "gpu_upload=NOT_VERIFIED") &&
            contains(describe, "a3_online_authorized=false"),
        "describe panels 68 counters not verified");
  std::printf("EVIDENCE %s\n", describe.c_str());
}

void test_atlas() {
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114,
        "atlas codepoints over 114 table");
  const auto in_merge = [&codepoints](std::uint32_t cp) {
    return std::binary_search(
        codepoints.merge_codepoints.begin(),
        codepoints.merge_codepoints.end(), cp);
  };
  bool drawn_covered = true;
  std::size_t drawn_cps = 0;
  for (const std::string& text : ts::drawn_zh_copy120()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      drawn_covered = false;
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      ++drawn_cps;
      if (!in_merge(cp)) drawn_covered = false;
    }
  }
  check(drawn_covered && drawn_cps > 0,
        "every drawn toast zh codepoint in merge set");
  bool authored_covered = true;
  for (const std::string& text :
       i18n::authored_toast_zh_copy106()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      authored_covered = false;
    for (std::uint32_t cp : cps)
      if (cp >= 0x80 && !in_merge(cp))
        authored_covered = false;
  }
  check(authored_covered &&
            i18n::authored_toast_zh_copy106().size() ==
                ts::drawn_zh_copy120().size(),
        "authored toast copy in merge set lockstep size");
  const c112::AppCodepoints112 ui_set =
      c112::app_codepoints112();
  check(ui_set.ok() &&
            ui_set.merge_codepoints.size() ==
                codepoints.merge_codepoints.size(),
        "ui merge set same size as 120 set");
  std::printf(
      "EVIDENCE atlas merge=%zu authored_extra=%zu "
      "drawn_zh_cps=%zu\n",
      codepoints.merge_codepoints.size(),
      codepoints.authored_extra_count, drawn_cps);

  UiContext ui;
  check(ui.init().ok(), "ui init for atlas");
  check(ui.cjk_merged() &&
            ui.cjk_glyph_count() ==
                ui_set.merge_codepoints.size(),
        "ui atlas full merge incl toast copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  check(font != nullptr, "ui font present");
  bool glyphs = font != nullptr;
  for (const std::string& text : ts::drawn_zh_copy120()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      glyphs = false;
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      if (font != nullptr &&
          font->FindGlyphNoFallback(
              static_cast<ImWchar>(cp)) == nullptr)
        glyphs = false;
    }
  }
  check(glyphs, "toast zh glyphs resolve no fallback");
  (void)ui.end_frame();
  ui.shutdown();
}

// CPU rasterizer over draw data sampling the
// atlas RGBA alpha (cut-110/113/118/119 route).
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}

// Four-level fixture in the frame language: a
// timed success, a sticky warning, a sticky
// error with a retry action merged three times
// (repeat badge), a timed info. Push order is
// stack order, newest nearest the corner.
ts::ToastQueue120 fixture_queue(i18n::Language language) {
  const ts::Copy120 copy = ts::copy120(language);
  ts::ToastQueue120 queue;
  ts::PushSpec120 saved;
  saved.level = Level::Success;
  saved.title = copy.project_saved;
  saved.message = copy.project_saved_detail;
  saved.dedup_key = "project.save.success";
  saved.ttl_s = 30.0;
  (void)ts::push_toast120(&queue, saved, 0.0);
  ts::PushSpec120 interrupted;
  interrupted.level = Level::Warning;
  interrupted.title = copy.interrupted_save;
  interrupted.message = "projects/alpha/save.tmp";
  interrupted.dedup_key = "project.open.interrupted_save";
  interrupted.ttl_s = 0.0;
  (void)ts::push_toast120(&queue, interrupted, 0.1);
  ts::PushSpec120 failed;
  failed.level = Level::Error;
  failed.title = copy.save_failed;
  failed.message = "disk full (fixture)";
  failed.dedup_key = "error:disk full (fixture)";
  failed.ttl_s = 0.0;
  failed.action_id = "retry_save";
  failed.action_label = copy.retry;
  (void)ts::push_toast120(&queue, failed, 0.2);
  (void)ts::push_toast120(&queue, failed, 0.3);
  (void)ts::push_toast120(&queue, failed, 0.4);
  ts::PushSpec120 theme;
  theme.level = Level::Info;
  theme.title = copy.theme_changed;
  theme.message = "dark";
  theme.dedup_key = "theme.changed";
  theme.ttl_s = 30.0;
  (void)ts::push_toast120(&queue, theme, 0.5);
  return queue;
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 800;
  const th::Theme theme = th::dark_theme();
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0, "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    // Card ink in the bottom-right stack region:
    // panel_alt (gray 28) card faces must really
    // rasterize there, not just probe-drawn.
    std::size_t card_ink = 0;
    for (int y = 380; y < height - 30; ++y) {
      for (int x = 900; x < width; ++x) {
        const std::size_t pixel =
            (static_cast<std::size_t>(y) *
                 static_cast<std::size_t>(width) +
             static_cast<std::size_t>(x)) *
            4;
        if (image[pixel] == 28 && image[pixel + 1] == 28 &&
            image[pixel + 2] == 28)
          ++card_ink;
      }
    }
    check(card_ink > 20000, "frame toast cards rasterized");
    write_evidence_png(dir, name, image, width, height);
  };
  const auto render_whole =
      [&](ts::ToastQueue120* queue,
          const s110::EditorSettings110& settings,
          ts::WholeWindowProbe120* probe) {
        i18n::I18nState state = settings.language;
        const s111::LocalizedCopy111 copy =
            s111::build_localized_copy111(
                rc::app_i18n_table118(), &state);
        check(copy.ok(), "frame copy builds");
        ui.begin_frame({}, static_cast<std::uint32_t>(width),
                       static_cast<std::uint32_t>(height), 1.0f,
                       1.0f / 60.0f);
        const std::string error =
            ts::render_whole_window120(queue, settings, copy,
                                       theme, 1.0, probe);
        ImDrawData* draw = ui.end_frame();
        check(draw != nullptr && draw->TotalVtxCount > 0,
              "frame draw data");
        return error;
      };

  // EN whole window, four-level stack.
  s110::EditorSettings110 en_settings =
      s111::default_app_settings111();
  ts::ToastQueue120 en_queue =
      fixture_queue(i18n::Language::En);
  check(en_queue.toasts.size() == 4 &&
            en_queue.merged_total == 2,
        "fixture four toasts merged twice");
  ts::WholeWindowProbe120 en_probe;
  check(render_whole(&en_queue, en_settings, &en_probe)
            .empty(),
        "en whole window renders");
  check(en_probe.menu_labels == 3 &&
            en_probe.panel_titles == 8 &&
            en_probe.view_menu_items == 68 &&
            en_probe.dock_seed_entries == 68 &&
            en_probe.expired_this_frame == 0,
        "en probe chrome panels 68");
  check(en_probe.overlay.drawn == 4 &&
            en_probe.overlay.info_drawn == 1 &&
            en_probe.overlay.success_drawn == 1 &&
            en_probe.overlay.warning_drawn == 1 &&
            en_probe.overlay.error_drawn == 1 &&
            en_probe.overlay.repeat_badges == 1 &&
            en_probe.overlay.progress_bars == 2 &&
            en_probe.overlay.cards.size() == 4,
        "en probe four levels badge progress bars");
  check(en_probe.overlay.x1 > 1240.0f &&
            en_probe.overlay.x1 <= 1280.0f &&
            en_probe.overlay.y1 > 740.0f &&
            en_probe.overlay.y1 <= 762.0f &&
            en_probe.overlay.cards.front().y0 <
                en_probe.overlay.cards.back().y0,
        "en overlay bottom right stack order");
  capture("toast120_en_whole.png");

  // Injected click on the error card's action
  // button (third card), then perform it through
  // the transactional dispatch.
  const ts::CardRect120 error_card =
      en_probe.overlay.cards[2];
  check(error_card.has_action_rect,
        "error card action rect present");
  const auto click_at = [&](float cx, float cy,
                            ts::ToastQueue120* queue,
                            ts::WholeWindowProbe120* probe) {
    for (int step = 0; step < 3; ++step) {
      std::vector<wf::WindowEvent> events;
      wf::WindowEvent move;
      move.type = wf::WindowEventType::MouseMoved;
      move.mouse_x = cx;
      move.mouse_y = cy;
      events.push_back(move);
      if (step == 1) {
        wf::WindowEvent press;
        press.type = wf::WindowEventType::MouseButtonPressed;
        press.button = wf::MouseButton::Left;
        press.mouse_x = cx;
        press.mouse_y = cy;
        events.push_back(press);
      }
      if (step == 2) {
        wf::WindowEvent release;
        release.type =
            wf::WindowEventType::MouseButtonReleased;
        release.button = wf::MouseButton::Left;
        release.mouse_x = cx;
        release.mouse_y = cy;
        events.push_back(release);
      }
      ui.begin_frame(events, static_cast<std::uint32_t>(width),
                     static_cast<std::uint32_t>(height), 1.0f,
                     1.0f / 60.0f);
      i18n::I18nState state = en_settings.language;
      const s111::LocalizedCopy111 copy =
          s111::build_localized_copy111(
              rc::app_i18n_table118(), &state);
      (void)ts::render_whole_window120(queue, en_settings,
                                       copy, theme, 1.0,
                                       probe);
      (void)ui.end_frame();
    }
  };
  ts::WholeWindowProbe120 action_probe;
  click_at((error_card.action_x0 + error_card.action_x1) *
               0.5f,
           (error_card.action_y0 + error_card.action_y1) *
               0.5f,
           &en_queue, &action_probe);
  check(action_probe.overlay.clicked_action_id ==
                error_card.id &&
            action_probe.overlay.clicked_action ==
                "retry_save",
        "injected action click reported retry_save");
  const ts::ActionResult120 ran = ts::invoke_action120(
      &en_queue, action_probe.overlay.clicked_action_id,
      [](const ts::Toast120&) -> std::string { return ""; });
  check(ran.ok() && en_queue.toasts.size() == 3 &&
            en_queue.count_level(Level::Error) == 0,
        "action performed error toast dismissed");

  // Injected click on the first card's close
  // button, performed through dismiss120.
  ts::WholeWindowProbe120 rerender;
  check(render_whole(&en_queue, en_settings, &rerender)
            .empty() &&
            rerender.overlay.drawn == 3,
        "rerender three cards after action");
  const ts::CardRect120 first_card =
      rerender.overlay.cards.front();
  ts::WholeWindowProbe120 close_probe;
  click_at((first_card.close_x0 + first_card.close_x1) * 0.5f,
           (first_card.close_y0 + first_card.close_y1) * 0.5f,
           &en_queue, &close_probe);
  check(close_probe.overlay.clicked_close_id ==
            first_card.id,
        "injected close click reported");
  check(ts::dismiss120(&en_queue,
                       close_probe.overlay.clicked_close_id)
                .empty() &&
            en_queue.toasts.size() == 2 &&
            en_queue.dismissed_total == 1,
        "close performed dismiss counted");
  std::printf(
      "EVIDENCE click action=retry_save close_id=%llu "
      "remaining=%zu\n",
      static_cast<unsigned long long>(first_card.id),
      en_queue.toasts.size());

  // Empty queue overlay draws nothing, no error;
  // invalid theme refuses by name.
  ts::ToastQueue120 empty;
  ui.begin_frame({}, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  ts::OverlayProbe120 empty_probe;
  check(ts::render_overlay120(empty, theme,
                              i18n::Language::En, 0.0,
                              &empty_probe)
                .empty() &&
            empty_probe.drawn == 0,
        "empty queue overlay draws nothing");
  th::Theme broken = theme;
  broken.tokens.clear();
  ts::ToastQueue120 one =
      fixture_queue(i18n::Language::En);
  ts::OverlayProbe120 broken_probe;
  check(!ts::render_overlay120(one, broken,
                               i18n::Language::En, 1.0,
                               &broken_probe)
             .empty(),
        "invalid theme overlay refused named");
  (void)ui.end_frame();
  check(contains(ts::render_whole_window120(
                     nullptr, en_settings,
                     s111::LocalizedCopy111(), theme, 0.0,
                     nullptr),
                 "NullTarget"),
        "whole window null queue refused named");

  // ZH whole window, zh level labels / titles /
  // retry / close over the same stack shape.
  s110::EditorSettings110 zh_settings = en_settings;
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              rc::app_registry118())
            .empty(),
        "zh settings");
  ts::ToastQueue120 zh_queue =
      fixture_queue(i18n::Language::ZhCn);
  ts::WholeWindowProbe120 zh_probe;
  check(render_whole(&zh_queue, zh_settings, &zh_probe)
            .empty(),
        "zh whole window renders");
  check(zh_probe.view_menu_items == 68 &&
            zh_probe.overlay.drawn == 4 &&
            zh_probe.overlay.repeat_badges == 1 &&
            zh_probe.overlay.progress_bars == 2,
        "zh probe panels stack badge bars");
  std::printf(
      "EVIDENCE zh overlay x0=%.1f y0=%.1f x1=%.1f y1=%.1f "
      "card0=%.1f,%.1f-%.1f,%.1f\n",
      zh_probe.overlay.x0, zh_probe.overlay.y0,
      zh_probe.overlay.x1, zh_probe.overlay.y1,
      zh_probe.overlay.cards.front().x0,
      zh_probe.overlay.cards.front().y0,
      zh_probe.overlay.cards.front().x1,
      zh_probe.overlay.cards.front().y1);
  capture("toast120_zh_whole.png");
  ui.shutdown();
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance120-20261227";
  test_flags_levels();
  test_push_validation();
  test_dedup_merge();
  test_eviction();
  test_expiry_dismiss();
  test_action_dispatch();
  test_describe();
  test_atlas();
  test_frames(dir);
  std::printf("editor120 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
