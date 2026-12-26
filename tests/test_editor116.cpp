// 116th cut B group: undo history panel data
// layer + headless render
// (editor_undohistory116.h). Covers:
//   - registry decision: NOT a 67th panel --
//     app registry / View menu / dock seed /
//     i18n panel titles all stay 66, candidate
//     id absent, stubs 0 of 66;
//   - visualisation data: entry list, cursor,
//     undo/redo counts and labels, save point;
//   - jump-to undo/redo transactional: multi-
//     step jumps, illegal targets refused by
//     name with state untouched, a failing
//     step rolls completed steps back, a
//     failing rollback names the partial state;
//   - branch marking: undo then a new command
//     retains the abandoned redo suffix as a
//     marked branch (never silently dropped),
//     branch entries refuse jumps by name,
//     redo-after-branch names the retention,
//     save point in the suffix is superseded;
//   - real Command adapter over a real
//     EditorDocument (create/rename, jump
//     reverts and re-applies in the document);
//   - capacity refusal instead of eviction,
//     explicit reset confirm token;
//   - headless ImGui frames CPU-rasterized to
//     PNG evidence (live timeline with redo
//     rows + retained branch section), plus an
//     injected mouse click on a row jumping.
// Honest gaps: not mounted in EditorApp, real
// window / real click / GPU upload
// NOT_VERIFIED (injected ImGui IO only),
// retained branches not re-appliable or
// persisted, zh copy not authored while
// unregistered. A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, editor
// document/commands and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Wshadow -Werror
//   tests/test_editor116.cpp
//   src/editor/ui_context.cpp
//   src/editor/document.cpp
//   src/editor/commands.cpp src/editor/id.cpp
//   src/core/math.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance116-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_undohistory116.h"
#include "weftforge/editor/editor_window75.h"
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

namespace uh = wf::editor::undohistory116;
namespace reg = wf::editor::registry73;
namespace s111 = wf::editor::settings111;
namespace s110 = wf::editor::settings110;
namespace win = wf::editor::window75;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

// A tiny document stand-in: an ordered log the
// callbacks append to / remove from, so apply
// and revert effects are directly observable.
struct Log {
  std::vector<std::string> items;
  std::string fail_apply_label;
  std::string fail_revert_label;
  bool fail_once = true;
  std::string joined() const {
    std::string out;
    for (const std::string& item : items) {
      if (!out.empty()) out += ",";
      out += item;
    }
    return out;
  }
};

uh::Result116 exec_log(uh::History116* history, Log* log,
                       const std::string& label) {
  return history->execute(
      label, "log",
      [log, label]() -> std::string {
        if (log->fail_apply_label == label) {
          if (log->fail_once) log->fail_apply_label.clear();
          return "log_apply_refused:" + label;
        }
        log->items.push_back(label);
        return "";
      },
      [log, label]() -> std::string {
        if (log->fail_revert_label == label) {
          if (log->fail_once) log->fail_revert_label.clear();
          return "log_revert_refused:" + label;
        }
        if (log->items.empty() || log->items.back() != label)
          return "log_revert_mismatch:" + label;
        log->items.pop_back();
        return "";
      });
}

void test_registry_decision() {
  const reg::PanelRegistry registry =
      s111::app_registry111();
  check(registry.panels.size() == 66 &&
            uh::kAppPanelCount116 == 66 &&
            !uh::kRegisteredAsPanel && !uh::kEditorAppMounted,
        "app registry stays 66 not registered");
  check(reg::find_panel(registry, uh::kCandidatePanelId) ==
            nullptr,
        "candidate undo_history absent from registry");
  check(reg::find_panel(registry, "history") == nullptr &&
            reg::find_panel(registry, "settings") != nullptr,
        "shell history not in 66 settings is");
  const s110::EditorSettings110 defaults =
      s111::default_app_settings111();
  const win::ViewMenu menu =
      win::build_view_menu(registry, defaults.visibility);
  check(menu.ok() && menu.item_count == 66 &&
            menu.categories.size() == 14,
        "view menu stays 66 items 14 categories");
  const win::DockSeed seed =
      win::build_dock_seed(registry, defaults.visibility);
  check(seed.ok() && seed.entries.size() == 66,
        "dock seed stays 66 entries");
  const i18n::Table table = s111::app_i18n_table111();
  check(table.entries.size() == 112 &&
            table.count_kind(i18n::EntryKind::Panel) == 66,
        "i18n stays 112 entries 66 panel titles");
  check(s111::stub_remaining111(registry) == 0,
        "stubs stay 0 of 66");
  std::printf(
      "EVIDENCE registry panels=%zu view=%zu dock=%zu "
      "i18n_panels=%zu candidate_absent=true\n",
      registry.panels.size(), menu.item_count,
      seed.entries.size(),
      table.count_kind(i18n::EntryKind::Panel));
}

void test_view_and_jump() {
  Log log;
  uh::History116 history;
  check(history.validate().empty() && history.cursor() == 0 &&
            !history.can_undo() && !history.can_redo() &&
            !history.dirty(),
        "empty history clean at initial");
  check(contains(history.undo().error, "UndoEmptyRefused"),
        "undo empty refused named");
  check(contains(history.redo().error, "RedoEmptyRefused"),
        "redo empty refused named");
  check(exec_log(&history, &log, "Create Cube").ok() &&
            exec_log(&history, &log, "Move Cube").ok() &&
            exec_log(&history, &log, "Paint Cube").ok() &&
            exec_log(&history, &log, "Add Light").ok(),
        "execute four commands");
  check(log.joined() == "Create Cube,Move Cube,Paint Cube,"
                        "Add Light",
        "log applied in order");
  uh::View116 view = history.view();
  check(view.cursor == 4 && view.total == 4 &&
            view.undo_count == 4 && view.redo_count == 0 &&
            view.can_undo && !view.can_redo &&
            view.undo_label == "Add Light" &&
            view.current_label == "Add Light" &&
            view.rows.size() == 4 &&
            view.rows[3].is_current &&
            view.rows[3].state == uh::EntryState116::Applied &&
            view.rows[0].jump_target == 1 &&
            view.dirty,
        "view at tip counts labels current dirty");
  history.mark_saved();
  check(!history.dirty() && history.view().rows[3].is_save_point,
        "save point at tip clean");
  // Multi-step jump back, then forward.
  const uh::Result116 back = history.jump_to(1);
  check(back.ok() && back.steps == 3 && back.from_cursor == 4 &&
            back.to_cursor == 1 &&
            log.joined() == "Create Cube",
        "jump back three steps transactional");
  view = history.view();
  check(view.cursor == 1 && view.undo_count == 1 &&
            view.redo_count == 3 && view.can_redo &&
            view.redo_label == "Move Cube" &&
            view.rows[1].state ==
                uh::EntryState116::RedoAvailable &&
            view.rows[0].is_current && view.dirty,
        "view mid timeline redo rows");
  const uh::Result116 fwd = history.jump_to(3);
  check(fwd.ok() && fwd.steps == 2 &&
            log.joined() == "Create Cube,Move Cube,Paint Cube",
        "jump forward two steps");
  check(history.jump_to(3).ok() && history.cursor() == 3,
        "jump to current is named no-op ok");
  check(history.undo().ok() && history.cursor() == 2 &&
            history.redo().ok() && history.cursor() == 3,
        "single undo redo");
  // Illegal targets: named, state untouched.
  const std::string before = log.joined();
  const uh::Result116 oor = history.jump_to(99);
  check(contains(oor.error, "JumpTargetOutOfRangeRefused") &&
            history.cursor() == 3 && log.joined() == before,
        "jump out of range refused state untouched");
  const uh::Result116 unknown = history.jump_to_entry(4242);
  check(contains(unknown.error, "JumpEntryUnknownRefused") &&
            history.cursor() == 3 && log.joined() == before,
        "jump unknown seq refused state untouched");
  const std::uint64_t first_seq = view.rows[0].seq;
  check(history.jump_to_entry(first_seq).ok() &&
            history.cursor() == 1,
        "jump to entry by seq");
  check(history.jump_to(0).ok() && log.items.empty() &&
            history.view().current_label.empty(),
        "jump to initial state");
  check(history.jump_to(4).ok() && !history.dirty(),
        "jump back to save point clean");
  std::printf("EVIDENCE %s\n", uh::describe116(history).c_str());
}

void test_branch_retention() {
  Log log;
  uh::History116 history;
  check(exec_log(&history, &log, "A").ok() &&
            exec_log(&history, &log, "B").ok() &&
            exec_log(&history, &log, "C").ok(),
        "branch fixture abc");
  history.mark_saved();
  check(history.jump_to(1).ok(), "undo to fork point");
  const uh::Result116 branched = exec_log(&history, &log, "D");
  check(branched.ok() && branched.branch_created &&
            branched.retained_count == 2,
        "new command after undo creates branch");
  check(log.joined() == "A,D" && history.cursor() == 2 &&
            history.total() == 2 && history.branch_count() == 1 &&
            history.retained_count() == 2,
        "live timeline ad retained bc");
  const uh::View116 view = history.view();
  check(view.branch_rows.size() == 2 &&
            view.branch_rows[0].label == "B" &&
            view.branch_rows[1].label == "C" &&
            view.branch_rows[0].state ==
                uh::EntryState116::BranchRetained &&
            view.branch_rows[0].jump_target == -1 &&
            view.rows[1].branch_id !=
                view.branch_rows[0].branch_id &&
            view.rows[0].branch_id ==
                view.branch_rows[0].branch_id,
        "branch rows marked fork branch ids");
  check(view.save_superseded && !view.save_valid &&
            view.dirty,
        "save point in abandoned suffix superseded");
  // Branch entries refuse jumps, state intact.
  const uh::Result116 jump_branch =
      history.jump_to_entry(view.branch_rows[1].seq);
  check(contains(jump_branch.error,
                 "BranchEntryNotJumpableRefused") &&
            contains(jump_branch.error, "retained=true") &&
            history.cursor() == 2 && log.joined() == "A,D",
        "branch entry jump refused named untouched");
  const uh::Result116 redo = history.redo();
  check(contains(redo.error,
                 "RedoUnavailableBranchRetainedRefused") &&
            history.cursor() == 2,
        "redo after branch names retention");
  // A failed execute must not branch away redo.
  check(history.undo().ok() && history.can_redo(),
        "undo d redo available");
  log.fail_apply_label = "E";
  const uh::Result116 failed = exec_log(&history, &log, "E");
  check(contains(failed.error, "ExecuteApplyFailed") &&
            history.can_redo() && history.branch_count() == 1 &&
            history.retained_count() == 2 &&
            log.joined() == "A",
        "failed execute keeps redo unbranched");
  check(history.redo().ok() && log.joined() == "A,D",
        "redo still works after failed execute");
  // Second fork retains again, counts accumulate.
  check(history.jump_to(0).ok(), "jump initial for second fork");
  const uh::Result116 second = exec_log(&history, &log, "F");
  check(second.ok() && second.branch_created &&
            second.retained_count == 2 &&
            history.branch_count() == 2 &&
            history.retained_count() == 4 &&
            log.joined() == "F",
        "second fork retained accumulates");
  check(history.validate().empty(), "branched history validates");
  std::printf("EVIDENCE %s\n", uh::describe116(history).c_str());
}

void test_transactional_failure() {
  Log log;
  uh::History116 history;
  check(exec_log(&history, &log, "A").ok() &&
            exec_log(&history, &log, "B").ok() &&
            exec_log(&history, &log, "C").ok(),
        "failure fixture abc");
  // Revert of B fails once: jump 3->0 reverts
  // C, then B refuses; C must be re-applied.
  log.fail_revert_label = "B";
  const uh::Result116 jump = history.jump_to(0);
  check(contains(jump.error, "JumpStepFailedRolledBack") &&
            contains(jump.error, "label=B") &&
            history.cursor() == 3 && log.joined() == "A,B,C",
        "failing step rolls back cursor and document");
  check(history.jump_to(0).ok() && log.items.empty(),
        "jump succeeds after transient failure");
  // Apply of B fails once on the way forward.
  log.fail_apply_label = "B";
  const uh::Result116 fwd = history.jump_to(3);
  check(contains(fwd.error, "JumpStepFailedRolledBack") &&
            history.cursor() == 0 && log.items.empty(),
        "failing forward step rolls back");
  check(history.jump_to(3).ok() && log.joined() == "A,B,C",
        "forward jump after transient failure");
  // Rollback itself fails: revert B ok, revert
  // A fails, rollback re-apply of B fails too.
  Log log2;
  uh::History116 history2;
  check(exec_log(&history2, &log2, "A").ok() &&
            exec_log(&history2, &log2, "B").ok(),
        "partial fixture ab");
  log2.fail_revert_label = "A";
  log2.fail_once = false;
  log2.fail_apply_label = "B";
  const uh::Result116 partial = history2.jump_to(0);
  check(contains(partial.error, "JumpRollbackFailedPartial") &&
            history2.cursor() == 1 && log2.joined() == "A",
        "rollback failure names partial actual cursor");
}

void test_capacity_and_reset() {
  Log log;
  uh::History116 history(3);
  check(exec_log(&history, &log, "A").ok() &&
            exec_log(&history, &log, "B").ok() &&
            exec_log(&history, &log, "C").ok(),
        "capacity fixture fills");
  const uh::Result116 over = exec_log(&history, &log, "D");
  check(contains(over.error, "CapacityRefused") &&
            history.total() == 3 && log.joined() == "A,B,C",
        "capacity refused not evicted");
  check(contains(history.execute("", "x", [] { return std::string(); },
                                 [] { return std::string(); })
                     .error,
                 "LabelInvalidRefused"),
        "empty label refused named");
  check(contains(history.execute("X", "x", nullptr, nullptr).error,
                 "CallbackMissingRefused"),
        "missing callbacks refused named");
  const uh::Result116 bad_reset =
      history.reset_for_new_document116("yes");
  check(contains(bad_reset.error, "ResetConfirmRefused") &&
            history.total() == 3,
        "reset without confirm token refused");
  const uh::Result116 reset =
      history.reset_for_new_document116("discard_all_history");
  check(reset.ok() && reset.steps == 3 &&
            history.total() == 0 && history.cursor() == 0 &&
            !history.dirty(),
        "explicit reset reports discarded");
}

void test_real_command_adapter() {
  wf::editor::EditorDocument document =
      wf::editor::EditorDocument::create("history116");
  uh::History116 history;
  const wf::editor::ObjectId root =
      wf::editor::kInvalidObjectId;
  auto create = std::make_unique<wf::editor::CreateObjectCommand>(
      "Cube", root);
  wf::editor::CreateObjectCommand* create_raw = create.get();
  check(uh::execute_command116(&history, std::move(create),
                               &document, "scene")
            .ok(),
        "adapter executes create command");
  const wf::editor::ObjectId cube = create_raw->created_id();
  check(cube.valid() && document.contains(cube) &&
            (document.find(cube) != nullptr ? document.find(cube)->name : std::string("<missing>")) == "Cube",
        "document has cube after create");
  check(uh::execute_command116(
            &history,
            std::make_unique<wf::editor::RenameObjectCommand>(
                cube, "Crate"),
            &document)
            .ok() &&
            (document.find(cube) != nullptr ? document.find(cube)->name : std::string("<missing>")) == "Crate",
        "adapter executes rename command");
  check(history.jump_to(0).ok() && !document.contains(cube),
        "jump to initial removes cube from document");
  check(history.jump_to(2).ok() && document.contains(cube) &&
            (document.find(cube) != nullptr ? document.find(cube)->name : std::string("<missing>")) == "Crate",
        "jump to tip restores renamed cube same id");
  check(history.undo().ok() &&
            (document.find(cube) != nullptr ? document.find(cube)->name : std::string("<missing>")) == "Cube",
        "undo rename in document");
  // Branch over real commands: retained rename
  // is marked, live timeline takes the new edit.
  check(uh::execute_command116(
            &history,
            std::make_unique<wf::editor::RenameObjectCommand>(
                cube, "Box"),
            &document)
            .branch_created &&
            (document.find(cube) != nullptr ? document.find(cube)->name : std::string("<missing>")) == "Box" &&
            history.retained_count() == 1 &&
            history.view().branch_rows[0].label ==
                "Rename object",
        "real command branch retained marked");
  check(contains(uh::execute_command116(&history, nullptr,
                                        &document)
                     .error,
                 "CommandAdapterNullRefused") &&
            contains(uh::execute_command116(
                         nullptr,
                         std::make_unique<
                             wf::editor::RenameObjectCommand>(
                             cube, "Nope"),
                         &document)
                         .error,
                     "CommandAdapterNullRefused"),
        "adapter nulls refused named");
  check((document.find(cube) != nullptr ? document.find(cube)->name : std::string("<missing>")) == "Box",
        "null adapter left document untouched");
  std::printf("EVIDENCE %s\n", uh::describe116(history).c_str());
}
// CPU rasterizer over draw data sampling the
// atlas RGBA alpha (cut-110/113 route).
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


void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 800;
  Log log;
  uh::History116 history;
  check(exec_log(&history, &log, "Create Cube").ok() &&
            exec_log(&history, &log, "Move Cube").ok() &&
            exec_log(&history, &log, "Paint Cube").ok() &&
            exec_log(&history, &log, "Add Light").ok(),
        "frame fixture four commands");
  history.mark_saved();
  check(history.jump_to(2).ok(), "frame undo to fork");
  check(exec_log(&history, &log, "Add Camera").branch_created &&
            exec_log(&history, &log, "Frame Camera").ok(),
        "frame branch plus new command");
  check(history.jump_to(2).ok() &&
            log.joined() == "Create Cube,Move Cube",
        "frame mid timeline redo rows present");

  UiContext ui;
  check(ui.init().ok(), "ui init");
  const auto render_frame = [&](uh::Probe116* probe) {
    ui.begin_frame({}, static_cast<std::uint32_t>(width),
                   static_cast<std::uint32_t>(height), 1.0f,
                   1.0f / 60.0f);
    ImGui::SetNextWindowPos(ImVec2(40.0f, 40.0f),
                            ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(640.0f, 640.0f),
                             ImGuiCond_Always);
    bool open = true;
    const std::string error =
        uh::render_history_window116(&history, probe, &open);
    ImGui::SetNextWindowPos(ImVec2(720.0f, 40.0f),
                            ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(520.0f, 640.0f),
                             ImGuiCond_Always);
    if (ImGui::Begin("History Model###hist116_side")) {
      ImGui::TextWrapped("%s",
                         uh::describe116(history).c_str());
      ImGui::Separator();
      ImGui::TextWrapped(
          "Click a live row to jump. Retained branch "
          "rows are marked and not jumpable; nothing "
          "is silently dropped.");
      ImGui::TextWrapped(
          "Not registered as a 67th panel this cut: "
          "registry / View menu / dock seed stay 66. "
          "Not mounted in EditorApp yet.");
      ImGui::TextWrapped(
          "real_window=NOT_VERIFIED "
          "real_click=NOT_VERIFIED "
          "gpu_upload=NOT_VERIFIED");
    }
    ImGui::End();
    ImDrawData* draw = ui.end_frame();
    check(draw != nullptr && draw->TotalVtxCount > 0,
          "frame draw data");
    return error;
  };
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0, "font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
  };

  uh::Probe116 probe;
  check(render_frame(&probe).empty(), "mid frame renders");
  check(probe.rows_drawn == 4 && probe.applied_rows == 2 &&
            probe.redo_rows == 2 &&
            probe.branch_rows_drawn == 2 &&
            probe.current_rows == 1 && probe.undo_enabled &&
            probe.redo_enabled &&
            probe.row_rects.size() == 5,
        "mid frame probe rows branch current");
  capture("undohistory116_mid_branch.png");

  // Injected click on the tip row (jump 4):
  // move, press, release across frames.
  const uh::RowRect116 tip = probe.row_rects.back();
  check(tip.jump_target == 4, "tip row rect jump target");
  const float cx = (tip.x0 + tip.x1) * 0.5f;
  const float cy = (tip.y0 + tip.y1) * 0.5f;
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
      release.type = wf::WindowEventType::MouseButtonReleased;
      release.button = wf::MouseButton::Left;
      release.mouse_x = cx;
      release.mouse_y = cy;
      events.push_back(release);
    }
    ui.begin_frame(events, static_cast<std::uint32_t>(width),
                   static_cast<std::uint32_t>(height), 1.0f,
                   1.0f / 60.0f);
    ImGui::SetNextWindowPos(ImVec2(40.0f, 40.0f),
                            ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(640.0f, 640.0f),
                             ImGuiCond_Always);
    bool open = true;
    uh::Probe116 click_probe;
    (void)uh::render_history_window116(&history, &click_probe,
                                       &open);
    (void)ui.end_frame();
  }
  check(history.cursor() == 4 &&
            log.joined() ==
                "Create Cube,Move Cube,Add Camera,Frame Camera",
        "injected row click jumps to tip");
  std::printf("EVIDENCE click jump_target=4 cursor=%zu "
              "status=%s\n",
              history.cursor(), history.last_status().c_str());

  uh::Probe116 tip_probe;
  check(render_frame(&tip_probe).empty(), "tip frame renders");
  check(tip_probe.rows_drawn == 4 &&
            tip_probe.applied_rows == 4 &&
            tip_probe.redo_rows == 0 &&
            tip_probe.branch_rows_drawn == 2 &&
            tip_probe.current_rows == 1 &&
            tip_probe.undo_enabled && !tip_probe.redo_enabled,
        "tip frame probe");
  capture("undohistory116_tip_branch.png");
  ui.shutdown();
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance116-20261227";
  test_registry_decision();
  test_view_and_jump();
  test_branch_retention();
  test_transactional_failure();
  test_capacity_and_reset();
  test_real_command_adapter();
  test_frames(dir);
  std::printf("editor116 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
