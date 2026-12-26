// 115th cut B group: command palette mounted in
// EditorApp (editor_cmdpalette115.h). Covers:
//   - Ctrl+P registered in the app shortcut table
//     (historical default 29 + alias = 30, the
//     111th cut registry precedent): conflict
//     audit over default / rebound / reserved
//     chords, held-chord registration refused by
//     name with the holder, rebind onto Ctrl+P
//     refused by name, dispatch93 coverage for
//     the alias, both chords dispatch, TextEdit
//     context keeps both chords out of text
//     fields;
//   - mount routing: open builds the 111-command
//     catalog (both palette actions excluded),
//     typed text / Backspace edit the query,
//     Up/Down wrap, Enter executes and closes,
//     refused Enter/click stays open with the
//     refusal named, Escape/toggle closes, other
//     chords consumed, panel/setting outcomes
//     commit through the 114 backends;
//   - authored palette zh codepoints merged into
//     the UiContext CJK atlas (114 gap closed),
//     glyph lookup for setting/overlay copy;
//   - headless whole-window evidence en + zh
//     (menu bar, panel column, viewport,
//     inspector, status bar, centered overlay
//     with highlighted row) CPU-rasterized PNGs,
//     plus an injected mouse click on a result
//     row executing it.
// Honest gaps: real window / real click / real
// key press / GPU upload NOT_VERIFIED (injected
// ImGui IO only); EditorApp::frame needs an RHI
// device, so the whole-window frame mirrors the
// chrome around the real overlay code. A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext and vendored
// ImGui sources.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Werror tests/test_editor115.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance115-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_cmdpalette115.h"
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

namespace cp = wf::editor::cmdpalette114;
namespace m115 = wf::editor::cmdpalette115;
namespace s110 = wf::editor::settings110;
namespace s111 = wf::editor::settings111;
namespace sc = wf::editor::shortcuts73;
namespace d93 = wf::editor::dispatch93;
namespace a54 = wf::editor::actions54;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
using wf::editor::UiContext;

struct FakeHost : d93::ShortcutHost93 {
  std::vector<std::string> executed;
  std::string refuse_action;
  d93::DispatchResult93 execute_shortcut_action(
      const std::string& action_id) override {
    d93::DispatchResult93 result;
    result.action_id = action_id;
    if (action_id == refuse_action) {
      result.outcome = d93::DispatchOutcome::RefusedNamed;
      result.message = "fake_host_refusal:" + action_id;
      return result;
    }
    executed.push_back(action_id);
    result.outcome = d93::DispatchOutcome::Executed;
    result.message = "fake_host_executed:" + action_id;
    return result;
  }
};

struct Fixture {
  s110::EditorSettings110 settings =
      s111::default_app_settings111();
  FakeHost host;
  a54::ActionRegistry actions;
  std::vector<std::string> action_runs;
  Fixture() {
    check(m115::ensure_alias_in_settings115(&settings).empty(),
          "fixture alias registered");
    (void)a54::register_builtin_actions(actions);
    (void)actions.bind(
        "save_layout",
        [this](const a54::ActionContext&) -> std::string {
          action_runs.push_back("save_layout");
          return "";
        });
    (void)actions.bind(
        "play",
        [this](const a54::ActionContext&) -> std::string {
          action_runs.push_back("play");
          return "";
        });
  }
  cp::Backends114 backends() {
    cp::Backends114 out;
    out.host = &host;
    out.actions = &actions;
    out.action_context.has_document = true;
    out.settings = &settings;
    out.registry = s111::app_registry111();
    return out;
  }
};

void test_registration() {
  check(!m115::kRealWindowVerified &&
            !m115::kRealClickVerified &&
            !m115::kRealKeyPressVerified &&
            !m115::kGpuUploadVerified &&
            m115::kEditorAppMounted &&
            m115::kCtrlPRegisteredInAppTable &&
            m115::kHistoricalDefaultTable29 &&
            m115::kAuthoredZhInAtlas && !m115::kA3Authorized &&
            !m115::kBeyondUeClaimed,
        "honest caliber flags");

  // Default table audit: historical 29, primary
  // held by command_palette, Ctrl+P free,
  // reserved chords refused, palette chords not
  // reserved.
  const sc::ShortcutTable def = sc::default_table();
  const m115::AliasAudit115 audit_def =
      m115::audit_chords115(def);
  check(audit_def.ok() && audit_def.table_size == 29 &&
            audit_def.primary_holder == "command_palette" &&
            audit_def.primary_is_palette &&
            audit_def.alias_free &&
            !audit_def.alias_registered &&
            audit_def.reserved_refused == 4,
        "default audit 29 primary held alias free reserved");
  check(!sc::normalize_chord("Alt+F4").ok() &&
            contains(sc::normalize_chord("Alt+F4").error,
                     "Reserved"),
        "reserved chord refused by name");
  check(sc::normalize_chord("Ctrl+P").ok() &&
            sc::normalize_chord("Ctrl+Shift+P").ok(),
        "palette chords not reserved");

  // App table: 30, both chords held by palette.
  const sc::ShortcutTable app = m115::app_table115();
  const m115::AliasAudit115 audit_app =
      m115::audit_chords115(app);
  check(audit_app.ok() && audit_app.table_size == 30 &&
            audit_app.alias_holder ==
                "command_palette_alias" &&
            audit_app.alias_registered &&
            !audit_app.alias_free,
        "app table 30 alias registered");
  check(m115::app_table115().shortcuts == app.shortcuts,
        "app table deterministic");
  sc::ShortcutTable again = app;
  check(m115::register_alias115(&again).empty() &&
            again.shortcuts == app.shortcuts,
        "register alias idempotent");

  // Coverage: app table exact 30, historical 29
  // still validates with alias absent.
  const d93::CoverageReport93 cov_app =
      d93::validate_coverage93(app);
  check(cov_app.ok() && cov_app.total == 30 &&
            cov_app.alias_present &&
            cov_app.panel_action == 4 &&
            cov_app.executed() == 30,
        "coverage app 30 alias panel");
  const d93::CoverageReport93 cov_def =
      d93::validate_coverage93(def);
  check(cov_def.ok() && cov_def.total == 29 &&
            !cov_def.alias_present &&
            cov_def.executed() == 29,
        "coverage historical 29 alias optional");
  const d93::CoverageEntry93* alias_cov =
      d93::coverage_for("command_palette_alias");
  check(alias_cov != nullptr &&
            alias_cov->backend ==
                d93::DispatchBackend::PanelAction,
        "dispatch93 alias coverage panel action");

  // Rebound holder: undo on Ctrl+P (pre-115
  // table) refuses registration by name, table
  // untouched; ensure in settings likewise.
  s110::EditorSettings110 held =
      s111::default_app_settings111();
  check(s111::rebind_shortcut111(&held, "undo", "Ctrl+P",
                                 s111::app_registry111())
            .empty(),
        "rebind undo Ctrl+P pre-115");
  sc::ShortcutTable held_table = held.shortcuts;
  const std::string held_error =
      m115::register_alias115(&held_table);
  check(contains(held_error, "AliasChordHeldRefused") &&
            contains(held_error, "held_by=undo") &&
            held_table.shortcuts == held.shortcuts.shortcuts,
        "held Ctrl+P registration refused named untouched");
  const s110::EditorSettings110 held_before = held;
  check(contains(m115::ensure_alias_in_settings115(&held),
                 "held_by=undo") &&
            held.shortcuts.shortcuts ==
                held_before.shortcuts.shortcuts,
        "ensure alias held refused settings untouched");

  // Alias rebound elsewhere: strict register
  // names the mismatch; ensure leaves user chord.
  s110::EditorSettings110 rebound =
      s111::default_app_settings111();
  check(m115::ensure_alias_in_settings115(&rebound).empty() &&
            rebound.shortcuts.shortcuts.size() == 30,
        "ensure alias 30");
  check(s111::rebind_shortcut111(
            &rebound, "command_palette_alias", "Ctrl+Alt+P",
            s111::app_registry111())
            .empty(),
        "rebind alias Ctrl+Alt+P");
  sc::ShortcutTable rebound_table = rebound.shortcuts;
  check(contains(m115::register_alias115(&rebound_table),
                 "AliasEntryMismatchRefused"),
        "alias mismatch refused named");
  check(m115::ensure_alias_in_settings115(&rebound).empty() &&
            s111::chord_for_action111(
                rebound, "command_palette_alias") ==
                "Ctrl+Alt+P",
        "ensure leaves rebound alias chord");

  // Rebind onto Ctrl+P while alias registered:
  // named conflict, never silent.
  s110::EditorSettings110 app_settings =
      s111::default_app_settings111();
  check(m115::ensure_alias_in_settings115(&app_settings)
            .empty(),
        "app settings alias");
  const std::string conflict = s111::rebind_shortcut111(
      &app_settings, "undo", "Ctrl+P",
      s111::app_registry111());
  check(contains(conflict, "ShortcutConflictRefused") &&
            contains(conflict, "command_palette_alias") &&
            s111::chord_for_action111(app_settings, "undo") ==
                "Ctrl+Z",
        "rebind onto Ctrl+P conflict named untouched");
  check(contains(s111::rebind_shortcut111(
                     &app_settings, "command_palette",
                     "Ctrl+P", s111::app_registry111()),
                 "ShortcutConflictRefused"),
        "rebind primary onto Ctrl+P conflict named");
  check(contains(s111::rebind_shortcut111(
                     &app_settings, "undo", "Alt+F4",
                     s111::app_registry111()),
                 "Reserved"),
        "rebind reserved refused named");

  // Both chords dispatch to the host; TextEdit
  // context refuses both by name, host untouched.
  FakeHost host;
  d93::KeyEvent93 primary;
  primary.ctrl = true;
  primary.shift = true;
  primary.main_key = "P";
  d93::KeyEvent93 alias;
  alias.ctrl = true;
  alias.main_key = "P";
  const d93::DispatchResult93 r1 =
      s111::dispatch_rebound111(
          app_settings, primary,
          d93::ShortcutContext::Global, &host);
  const d93::DispatchResult93 r2 =
      s111::dispatch_rebound111(
          app_settings, alias, d93::ShortcutContext::Global,
          &host);
  check(r1.executed() && r1.action_id == "command_palette" &&
            r2.executed() &&
            r2.action_id == "command_palette_alias" &&
            host.executed.size() == 2,
        "both toggle chords dispatch");
  const d93::DispatchResult93 r3 =
      s111::dispatch_rebound111(
          app_settings, alias,
          d93::ShortcutContext::TextEdit, &host);
  const d93::DispatchResult93 r4 =
      s111::dispatch_rebound111(
          app_settings, primary,
          d93::ShortcutContext::TextEdit, &host);
  check(!r3.executed() &&
            contains(r3.message, "ShortcutTextEditOwnsKey") &&
            !r4.executed() &&
            contains(r4.message, "ShortcutTextEditOwnsKey") &&
            host.executed.size() == 2,
        "text edit keeps both toggle chords");
  check(m115::register_alias115(nullptr) ==
            "CmdPalette115:NullTarget:register_alias115",
        "null table refused named");
}

void test_routing() {
  Fixture fx;
  m115::Mount115 mount;
  cp::Backends114 backends = fx.backends();

  // Closed routing consumes nothing.
  m115::RouteResult115 routed = m115::route_key115(
      &mount, m115::MountKey115::Enter, &backends);
  check(routed.action == "ignored_closed" &&
            fx.host.executed.empty(),
        "closed route ignored");
  check(m115::route_text115(&mount, "save").action ==
            "ignored_closed",
        "closed text ignored");

  // Open: 111 commands, both palette actions
  // excluded, full catalog hits.
  check(m115::open_mount115(&mount, fx.settings).empty() &&
            mount.open() && mount.catalog.commands.size() ==
                                111 &&
            mount.catalog.excluded_self == 2 &&
            mount.catalog.find("action:command_palette") ==
                nullptr &&
            mount.catalog.find(
                "action:command_palette_alias") == nullptr &&
            mount.state.hits.size() == 111 &&
            mount.state.selected == 0 && mount.focus_search,
        "open catalog 111 self+alias excluded");

  // Typed text + Backspace edit the query.
  routed = m115::route_text115(&mount, "savex");
  check(routed.ok() && mount.state.query == "savex",
        "route text appends");
  routed = m115::route_key115(
      &mount, m115::MountKey115::Backspace, &backends);
  check(routed.ok() && mount.state.query == "save" &&
            !mount.state.hits.empty() &&
            mount.state.hits[0].command_id ==
                "action:save_scene",
        "backspace query save first hit");
  routed = m115::route_text115(&mount, "\xff");
  check(!routed.ok() && routed.action == "refused_open" &&
            mount.state.query == "save" && mount.open(),
        "invalid text refused query untouched open");

  // Up/Down wrap; other chords consumed.
  const int hits = static_cast<int>(mount.state.hits.size());
  routed = m115::route_key115(&mount, m115::MountKey115::Up,
                              &backends);
  check(routed.ok() && mount.state.selected == hits - 1,
        "up wraps to last");
  routed = m115::route_key115(&mount, m115::MountKey115::Down,
                              &backends);
  check(routed.ok() && mount.state.selected == 0,
        "down wraps to first");
  routed = m115::route_key115(&mount, m115::MountKey115::Other,
                              &backends);
  check(routed.ok() && routed.action == "consumed" &&
            fx.host.executed.empty() && mount.open(),
        "other chord consumed host untouched");

  // Enter executes through host and closes.
  routed = m115::route_key115(&mount, m115::MountKey115::Enter,
                              &backends);
  check(routed.ok() && routed.action == "executed_closed" &&
            !mount.open() && fx.host.executed.size() == 1 &&
            fx.host.executed[0] == "save_scene",
        "enter executes save closes");

  // Setting outcome commits (theme light).
  check(m115::toggle_mount115(&mount, fx.settings).action ==
            "opened",
        "toggle opens");
  check(m115::route_text115(&mount, "theme light").ok(),
        "query theme light");
  routed = m115::execute_row115(&mount, 0, &backends);
  check(routed.ok() && !mount.open() &&
            fx.settings.theme.current == th::ThemeId::Light,
        "row execute theme light closes");

  // Panel outcome commits visibility.
  check(m115::open_mount115(&mount, fx.settings).empty(),
        "reopen panel");
  check(m115::route_text115(&mount, "panel:settings").ok() &&
            !mount.state.hits.empty(),
        "query settings panel");
  routed = m115::execute_row115(&mount, 0, &backends);
  check(routed.ok() &&
            wf::editor::window75::is_visible(
                fx.settings.visibility, "settings"),
        "panel command opens settings panel");

  // Refused Enter stays open, selection kept:
  // native-ImGui select-all-text.
  check(m115::open_mount115(&mount, fx.settings).empty(),
        "reopen refused");
  check(m115::route_text115(&mount, "select all text").ok() &&
            !mount.state.hits.empty() &&
            mount.state.hits[0].command_id ==
                "action:select_all_text",
        "query select all text");
  const int selected = mount.state.selected;
  routed = m115::route_key115(&mount, m115::MountKey115::Enter,
                              &backends);
  check(!routed.ok() && routed.action == "refused_open" &&
            contains(routed.error, "NativeImGuiRefused") &&
            mount.open() &&
            mount.state.selected == selected,
        "refused enter stays open selection kept");
  routed = m115::execute_row115(&mount, 999, &backends);
  check(!routed.ok() &&
            contains(routed.error, "RowIndexRefused") &&
            mount.open(),
        "row index refused stays open");

  // Escape closes; toggle chord route closes.
  routed = m115::route_key115(
      &mount, m115::MountKey115::Escape, &backends);
  check(routed.ok() && routed.action == "closed" &&
            !mount.open() && mount.state.query.empty(),
        "escape closes clears");
  check(m115::open_mount115(&mount, fx.settings).empty(),
        "reopen toggle close");
  routed = m115::route_key115(
      &mount, m115::MountKey115::Toggle, &backends);
  check(routed.ok() && !mount.open(), "toggle route closes");
  check(contains(m115::describe115(mount, fx.settings),
                 "shortcuts=30") &&
            contains(m115::describe115(mount, fx.settings),
                     "alias_holder=command_palette_alias") &&
            contains(m115::describe115(mount, fx.settings),
                     "real_key=NOT_VERIFIED"),
        "describe honest");
}

void test_atlas() {
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112();
  check(codepoints.ok() && codepoints.authored_extra_count > 0,
        "authored palette codepoints in merge set");
  bool all_present = true;
  for (const std::string& text :
       i18n::authored_palette_zh_copy106()) {
    std::vector<std::uint32_t> cps;
    check(i18n::decode_utf8(text, &cps).empty(),
          "authored copy decodes");
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      if (!std::binary_search(
              codepoints.merge_codepoints.begin(),
              codepoints.merge_codepoints.end(), cp))
        all_present = false;
    }
  }
  check(all_present, "every authored codepoint merged");
  std::printf(
      "EVIDENCE atlas merge=%zu authored_extra=%zu\n",
      codepoints.merge_codepoints.size(),
      codepoints.authored_extra_count);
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
  Fixture fx;
  cp::Backends114 backends = fx.backends();

  // EN whole window + injected row click.
  {
    UiContext ui;
    check(ui.init().ok(), "en ui init");
    check(ui.cjk_merged(), "en ui cjk merged");
    m115::Mount115 mount;
    check(m115::open_mount115(&mount, fx.settings).empty(),
          "en mount open");
    check(m115::route_text115(&mount, "save").ok(),
          "en query save");
    s111::LocalizedCopy111 copy =
        s111::build_localized_copy111(
            &fx.settings.language);
    check(copy.ok(), "en copy");
    ui.begin_frame({}, static_cast<std::uint32_t>(width),
                   static_cast<std::uint32_t>(height), 1.0f,
                   1.0f / 60.0f);
    m115::WholeWindowProbe115 probe;
    check(m115::render_whole_window115(
              &mount, fx.settings, copy, &backends, &probe)
              .empty(),
          "en whole window renders");
    check(probe.menu_labels == 3 && probe.panel_titles == 8 &&
              probe.overlay.centered &&
              probe.overlay.body.rows_drawn > 3 &&
              probe.overlay.body.highlighted_rows == 1 &&
              probe.overlay.body.selected_row == 0 &&
              probe.overlay.body.search_y1 <
                  probe.overlay.body.selected_y0,
          "en whole window overlay centered highlighted");
    check(mount.rows.size() > 1 &&
              mount.rows[1].command_id ==
                  mount.state.hits[1].command_id,
          "en row rects recorded");
    const m115::RowRect115 click_row = mount.rows[1];
    ImDrawData* draw = ui.end_frame();
    check(draw != nullptr && draw->TotalVtxCount > 0,
          "en draw data");
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0, "en font pixels");
    th::Theme theme;
    check(th::current_theme(fx.settings.theme, &theme).empty(),
          "en theme");
    const th::Color bg =
        theme.color_or(th::Token::Background, th::gray(0));
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000,
          "en whole window ink");
    write_evidence_png(dir, "cmdpalette115_en_whole.png",
                       image, width, height);

    // Injected click on row 1: move, press,
    // release across frames; executes and closes.
    const float cx = (click_row.x0 + click_row.x1) * 0.5f;
    const float cy = (click_row.y0 + click_row.y1) * 0.5f;
    const std::size_t host_before = fx.host.executed.size();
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
      m115::WholeWindowProbe115 click_probe;
      (void)m115::render_whole_window115(
          &mount, fx.settings, copy, &backends, &click_probe);
      (void)ui.end_frame();
    }
    check(!mount.open() &&
              (fx.host.executed.size() == host_before + 1 ||
               !fx.action_runs.empty()),
          "injected row click executes closes");
    std::printf(
        "EVIDENCE click row=%s open=%d status=%s hits=%zu\n",
        click_row.command_id.c_str(), mount.open() ? 1 : 0,
        mount.status.c_str(), mount.state.hits.size());
    std::printf("EVIDENCE click executed=%s\n",
                fx.host.executed.empty()
                    ? "none"
                    : fx.host.executed.back().c_str());
    ui.shutdown();
  }

  // ZH whole window on the UiContext CJK atlas:
  // query 主题 hits the authored setting titles.
  {
    s110::EditorSettings110 zh_settings = fx.settings;
    check(s110::set_language110(
              &zh_settings, i18n::Language::ZhCn,
              s111::app_registry111())
              .empty(),
          "zh settings");
    m115::Mount115 mount;
    check(m115::open_mount115(&mount, zh_settings).empty(),
          "zh mount open");
    check(m115::route_text115(&mount, "主题").ok() &&
              mount.state.hits.size() == 3,
          "zh query theme hits 3");
    s111::LocalizedCopy111 copy =
        s111::build_localized_copy111(&zh_settings.language);
    check(copy.ok(), "zh copy");
    UiContext ui;
    check(ui.init().ok(), "zh ui init");
    check(ui.cjk_merged() &&
              ui.cjk_glyph_count() ==
                  c112::app_codepoints112()
                      .merge_codepoints.size(),
          "zh ui atlas full merge incl authored");
    std::printf("EVIDENCE ui route=%s glyphs=%zu\n",
                ui.cjk_route().c_str(), ui.cjk_glyph_count());
    ui.begin_frame({}, static_cast<std::uint32_t>(width),
                   static_cast<std::uint32_t>(height), 1.0f,
                   1.0f / 60.0f);
    // Authored glyphs resolve in the live atlas.
    ImFont* font = ImGui::GetFont();
    check(font != nullptr, "zh font present");
    bool glyphs = font != nullptr;
    const char* authored = "主题深浅高对比度语言英缩放重置快捷键命令面板输入搜索上下移动循环回车运行关闭无匹配已拒绝动作设置当前结果";
    std::vector<std::uint32_t> cps;
    check(i18n::decode_utf8(authored, &cps).empty(),
          "authored probe decodes");
    for (std::uint32_t cp : cps)
      if (font != nullptr &&
          font->FindGlyphNoFallback(
              static_cast<ImWchar>(cp)) == nullptr)
        glyphs = false;
    check(glyphs, "authored zh glyphs in atlas");
    m115::WholeWindowProbe115 probe;
    check(m115::render_whole_window115(
              &mount, zh_settings, copy, &backends, &probe)
              .empty(),
          "zh whole window renders");
    check(probe.overlay.centered &&
              probe.overlay.body.rows_drawn == 3 &&
              probe.overlay.body.highlighted_rows == 1,
          "zh overlay rows highlighted");
    ImDrawData* draw = ui.end_frame();
    check(draw != nullptr && draw->TotalVtxCount > 0,
          "zh draw data");
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* pixels =
        ui.font_pixels(font_w, font_h);
    check(pixels != nullptr && font_w > 0, "zh font pixels");
    th::Theme theme;
    check(th::current_theme(zh_settings.theme, &theme).empty(),
          "zh theme");
    const th::Color bg =
        theme.color_or(th::Token::Background, th::gray(0));
    const std::vector<std::uint8_t> image = rasterize(
        pixels, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000,
          "zh whole window ink");
    write_evidence_png(dir, "cmdpalette115_zh_whole.png",
                       image, width, height);
    ui.shutdown();
  }
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance115-20261227";
  test_registration();
  test_routing();
  test_atlas();
  test_frames(dir);
  std::printf("editor115 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
