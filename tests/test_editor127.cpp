// 127th cut B group: global find and replace
// overlay (editor_findreplace127.h). Covers:
//   - three-source search (scene entity names /
//     script file contents / asset names) with
//     match-case and whole-word options, ASCII
//     case folding, CJK byte-exact matching and
//     CJK whole-word boundaries, non-overlapping
//     occurrences, deterministic order, preview
//     hits carrying source / item / line /
//     codepoint column / byte offset / matched
//     text / bracketed context + after-preview,
//     preview cap with true total + truncated;
//   - transactional replace-all: plan validated
//     before anything mutates, locked / read-only
//     hit, empty or overlong resulting name,
//     asset-name collision, identical replacement,
//     no matches and a host validator refusal all
//     refuse by name with the corpus
//     byte-identical; stale plan refused; empty
//     replacement deletion; replacement inserted
//     verbatim (matched case not mirrored);
//   - undo integration: one History116 entry for
//     the whole replace, undo restores the exact
//     before corpus, redo reapplies, a diverged
//     corpus refuses undo by name with the
//     timeline rolled back, a refused plan pushes
//     no entry;
//   - overlay state machine: open / query /
//     replacement / options edits re-search,
//     illegal edits refuse untouched, empty query
//     named handling, Up/Down wrap, Enter jump
//     request (never replaces), Escape close,
//     Ctrl+Shift+F chord check (free + registrable
//     in the master table, held chord refuses
//     toggle by name), replace-all from the card
//     with refusal keeping the overlay open;
//   - registration verdict: overlay, not a panel
//     -- registry stays 68, i18n table 114, chord
//     not registered, EditorApp not mounted;
//   - bilingual overlay copy composed only from
//     glyphs already in the CJK atlas merge (359,
//     unchanged this cut), every drawn zh
//     codepoint covered, glyphs resolve in the
//     UiContext font;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (overlay card
//     with preview rows, injected row click
//     selects, injected match-case toggle recounts
//     through the host transaction, injected
//     replace-all click lands one history entry,
//     injected close click closes).
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / real
// key press / GPU upload NOT_VERIFIED (injected
// ImGui IO + CPU rasterisation only); the
// overlay is not mounted in EditorApp, so no
// live document / script file / asset manifest
// is searched or renamed here, asset rename is
// the name layer only, and EditorApp::frame
// needs an RHI device so the evidence mirrors
// the editor chrome around the real overlay
// card, not a captured EditorApp frame. A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext and
// vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Wshadow -Werror
//   tests/test_editor127.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance127-20261227).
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
#include "weftforge/editor/editor_findreplace127.h"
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

namespace fr = wf::editor::findreplace127;
namespace rc = wf::editor::recent118;
namespace s110 = wf::editor::settings110;
namespace s111 = wf::editor::settings111;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
namespace uh = wf::editor::undohistory116;
namespace sc = wf::editor::shortcuts73;
using wf::editor::UiContext;

// Atlas merge size: 359 at the 126th cut; the
// find/replace zh copy reuses merged glyphs
// only, so the count is unchanged (ripple = 0
// new glyphs, counted honestly).
constexpr std::size_t kExpectedMerge127 = 359;

fr::Corpus127 fixture_corpus() {
  fr::Corpus127 corpus;
  corpus.entities.push_back({1, "Harbor Gate", false});
  corpus.entities.push_back({2, "harbor lamp", false});
  corpus.entities.push_back({3, "Gatehouse", false});
  corpus.entities.push_back({4, "Old Harbor", false});
  corpus.scripts.push_back(
      {"scripts/harbor_gate.txt",
       "open the Harbor gate\nHARBOR lights on\n"
       "the gatehouse bell\n",
       false});
  corpus.scripts.push_back(
      {"scripts/notes.txt", "a harbor in winter\n",
       false});
  corpus.assets.push_back(
      {10, "harbor_gate_mesh",
       "assets/harbor_gate_mesh.glb", false});
  corpus.assets.push_back(
      {11, "lamp_post", "assets/lamp_post.glb", false});
  return corpus;
}

void test_flags_registry_chord() {
  check(!fr::kRegisteredAsPanel &&
            fr::kAppPanelCount127 == 68 &&
            !fr::kEditorAppMounted &&
            !fr::kChordRegisteredInTable &&
            !fr::kRealWindowVerified &&
            !fr::kRealClickVerified &&
            !fr::kRealKeyPressVerified &&
            !fr::kGpuUploadVerified && !fr::kA3Authorized &&
            !fr::kBeyondUeClaimed && fr::kWrapAround127,
        "127 flags overlay not panel not mounted");
  check(rc::app_registry118().panels.size() == 68 &&
            rc::stub_remaining118(rc::app_registry118()) ==
                0,
        "registry stays 68 stubs 0");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  fr::State127 state;
  const std::string described = fr::describe127(state);
  check(contains(described, "panels=68") &&
            contains(described, "registered=false") &&
            contains(described, "overlay=true") &&
            contains(described, "mounted=false") &&
            contains(described, "chord=Ctrl+Shift+F") &&
            contains(described,
                     "chord_registered=false") &&
            contains(described, "real_window=NOT_VERIFIED") &&
            contains(described, "real_click=NOT_VERIFIED") &&
            contains(described,
                     "a3_online_authorized=false"),
        "describe panels 68 overlay chord");
  // Ctrl+Shift+F is free in the master table and
  // registrable; Ctrl+F stays with its contexts.
  const fr::ChordCheck127 chord =
      fr::check_chord127(sc::default_table());
  check(chord.ok() && chord.free && chord.holder.empty() &&
            chord.registrable &&
            chord.register_error.empty(),
        "ctrl shift f free and registrable");
  sc::ShortcutTable held = sc::default_table();
  sc::ShortcutEntry entry;
  entry.action_id = "other_action";
  entry.label = "Other";
  entry.chord = "Ctrl+Shift+F";
  entry.context = sc::ShortcutContext::Global;
  entry.panel_id = "shell";
  check(sc::register_shortcut(&held, entry).empty(),
        "held chord fixture registers");
  const fr::ChordCheck127 held_check =
      fr::check_chord127(held);
  check(held_check.ok() && !held_check.free &&
            held_check.holder == "other_action" &&
            !held_check.registrable,
        "held chord named holder not registrable");
}

void test_search() {
  const fr::Corpus127 corpus = fixture_corpus();
  check(fr::validate_corpus127(corpus).empty(),
        "fixture corpus valid");
  const fr::Options127 options;
  const fr::SearchResult127 all =
      fr::search127(corpus, "harbor", "pier", options);
  check(all.ok() && all.total == 7 &&
            all.entity_total == 3 &&
            all.script_total == 3 && all.asset_total == 1 &&
            all.hits.size() == 7 && !all.truncated,
        "search harbor three sources total 7");
  // Deterministic order: entities, scripts, assets.
  check(all.hits[0].source == fr::Source127::Entity &&
            all.hits[0].item_id == 1 &&
            all.hits[0].match_text == "Harbor" &&
            all.hits[0].line == 0 &&
            all.hits[0].column_cp == 1 &&
            all.hits[3].source == fr::Source127::Script &&
            all.hits[6].source == fr::Source127::Asset &&
            all.hits[6].item_label == "harbor_gate_mesh",
        "search order entities scripts assets");
  // Script hit position + context preview.
  const fr::Hit127& script_hit = all.hits[4];
  check(script_hit.item_label ==
                "scripts/harbor_gate.txt" &&
            script_hit.line == 2 &&
            script_hit.column_cp == 1 &&
            script_hit.match_text == "HARBOR" &&
            contains(script_hit.context, "[HARBOR]") &&
            contains(script_hit.context_after, "[pier]") &&
            contains(script_hit.context, "lights on"),
        "script hit line column context after");
  check(all.hits[0].context == "[Harbor] Gate" &&
            all.hits[0].context_after == "[pier] Gate",
        "entity hit context bracketed");
  // Match case.
  fr::Options127 cased = options;
  cased.case_sensitive = true;
  const fr::SearchResult127 cased_hits =
      fr::search127(corpus, "Harbor", "pier", cased);
  check(cased_hits.ok() && cased_hits.total == 3 &&
            cased_hits.entity_total == 2 &&
            cased_hits.script_total == 1 &&
            cased_hits.asset_total == 0,
        "match case Harbor total 3");
  // Whole word: underscore is a word byte, so the
  // asset name drops out; Gatehouse never matches.
  fr::Options127 whole = options;
  whole.whole_word = true;
  const fr::SearchResult127 whole_hits =
      fr::search127(corpus, "harbor", "pier", whole);
  check(whole_hits.ok() && whole_hits.total == 6 &&
            whole_hits.asset_total == 0,
        "whole word harbor total 6 asset excluded");
  const fr::SearchResult127 gate_hits =
      fr::search127(corpus, "gate", "door", whole);
  check(gate_hits.ok() && gate_hits.total == 2 &&
            gate_hits.entity_total == 1 &&
            gate_hits.script_total == 1,
        "whole word gate total 2 gatehouse excluded");
  // Source selection.
  fr::Options127 scripts_only = options;
  scripts_only.include_entities = false;
  scripts_only.include_assets = false;
  const fr::SearchResult127 script_hits = fr::search127(
      corpus, "harbor", "pier", scripts_only);
  check(script_hits.ok() && script_hits.total == 3 &&
            script_hits.entity_total == 0,
        "scripts only source selection");
  // Preview cap: true total stands, truncated set.
  fr::Options127 capped = options;
  capped.max_hits = 3;
  const fr::SearchResult127 capped_hits =
      fr::search127(corpus, "harbor", "pier", capped);
  check(capped_hits.ok() && capped_hits.total == 7 &&
            capped_hits.hits.size() == 3 &&
            capped_hits.truncated,
        "preview cap total stands truncated");
  // No matches is a clean empty result, not a
  // refusal (replace refuses it, search does not).
  const fr::SearchResult127 none =
      fr::search127(corpus, "zzzz", "pier", options);
  check(none.ok() && none.total == 0 && none.hits.empty(),
        "no matches clean empty search");
  // Named refusals, no hits.
  check(contains(fr::search127(corpus, "", "pier", options)
                     .error,
                 "QueryEmptyRefused") &&
            contains(fr::search127(corpus, "a\nb", "pier",
                                   options)
                         .error,
                     "QueryNewlineRefused") &&
            contains(fr::search127(
                         corpus,
                         std::string(
                             fr::kMaxQueryBytes127 + 1, 'q'),
                         "pier", options)
                         .error,
                     "QueryTooLongRefused") &&
            contains(fr::search127(corpus, "\xff", "pier",
                                   options)
                         .error,
                     "QueryUtf8Refused") &&
            contains(fr::search127(corpus, "harbor", "a\nb",
                                   options)
                         .error,
                     "ReplacementNewlineRefused"),
        "search query replacement refusals named");
  fr::Options127 no_source = options;
  no_source.include_entities = false;
  no_source.include_scripts = false;
  no_source.include_assets = false;
  check(contains(fr::search127(corpus, "harbor", "pier",
                               no_source)
                     .error,
                 "NoSourceSelectedRefused"),
        "no source selected refused");
  fr::Corpus127 broken = corpus;
  broken.entities.push_back({1, "Duplicate", false});
  check(contains(fr::search127(broken, "harbor", "pier",
                               options)
                     .error,
                 "DuplicateEntityIdRefused"),
        "invalid corpus search refused named");
}

void test_search_cjk_overlap() {
  fr::Corpus127 corpus;
  corpus.entities.push_back({5, "场景实体", false});
  corpus.scripts.push_back(
      {"scripts/cjk.txt", "ab 场景 实体\n场景实体\n",
       false});
  corpus.scripts.push_back(
      {"scripts/overlap.txt", "aaa bbbb\n", false});
  const fr::Options127 options;
  const fr::SearchResult127 hits =
      fr::search127(corpus, "场景", "地点", options);
  check(hits.ok() && hits.total == 3 &&
            hits.entity_total == 1 &&
            hits.script_total == 2,
        "cjk search byte exact total 3");
  check(hits.hits[1].line == 1 &&
            hits.hits[1].column_cp == 4 &&
            hits.hits[1].match_text == "场景",
        "cjk script column codepoints");
  // Whole word: CJK flanked by CJK is not a whole
  // word; space-flanked is.
  fr::Options127 whole = options;
  whole.whole_word = true;
  const fr::SearchResult127 whole_hits =
      fr::search127(corpus, "场景", "地点", whole);
  check(whole_hits.ok() && whole_hits.total == 1 &&
            whole_hits.script_total == 1 &&
            whole_hits.hits[0].line == 1,
        "cjk whole word boundary rule");
  // Non-overlapping occurrences.
  const fr::SearchResult127 overlap =
      fr::search127(corpus, "aa", "b", options);
  check(overlap.ok() && overlap.total == 1,
        "overlap aa in aaa counts once");
  fr::Corpus127 replaced = corpus;
  const fr::ReplaceResult127 done = fr::replace_all127(
      &replaced, "aa", "b", options);
  check(done.ok() && done.total_occurrences == 1 &&
            replaced.scripts[1].content == "ba bbbb\n",
        "overlap replace aa to ba");
}

void test_replace_transaction() {
  const fr::Options127 options;
  fr::Corpus127 corpus = fixture_corpus();
  const fr::Corpus127 before = corpus;
  const fr::Plan127 plan =
      fr::plan_replace127(corpus, "harbor", "pier", options);
  check(plan.ok() && plan.total_occurrences == 7 &&
            plan.entity_occurrences == 3 &&
            plan.script_occurrences == 3 &&
            plan.asset_occurrences == 1 &&
            plan.edits.size() == 6 &&
            corpus == before,
        "plan counts corpus untouched");
  const fr::ReplaceResult127 done =
      fr::apply_plan127(&corpus, plan);
  check(done.ok() && done.total_occurrences == 7 &&
            done.items_changed == 6 &&
            corpus.entities[0].name == "pier Gate" &&
            corpus.entities[1].name == "pier lamp" &&
            corpus.entities[3].name == "Old pier" &&
            corpus.entities[2].name == "Gatehouse" &&
            contains(corpus.scripts[0].content,
                     "open the pier gate") &&
            contains(corpus.scripts[0].content,
                     "pier lights on") &&
            corpus.scripts[1].content ==
                "a pier in winter\n" &&
            corpus.assets[0].name == "pier_gate_mesh" &&
            corpus.assets[0].path ==
                "assets/harbor_gate_mesh.glb",
        "replace all three sources verbatim case");
  // After replace the same search finds nothing.
  check(fr::search127(corpus, "harbor", "pier", options)
                .total == 0,
        "post replace search empty");
  // Stale plan: corpus moved after planning.
  fr::Corpus127 stale = fixture_corpus();
  const fr::Plan127 stale_plan = fr::plan_replace127(
      stale, "harbor", "pier", options);
  stale.entities[0].name = "Moved Gate";
  const fr::Corpus127 stale_before = stale;
  const fr::ReplaceResult127 stale_result =
      fr::apply_plan127(&stale, stale_plan);
  check(contains(stale_result.error, "StalePlanRefused") &&
            stale == stale_before,
        "stale plan refused corpus identical");
  // Named refusals leave the corpus identical.
  const auto refused = [&options](
                           fr::Corpus127 target,
                           const std::string& query,
                           const std::string& replacement,
                           const char* needle,
                           const char* what) {
    const fr::Corpus127 snapshot = target;
    const fr::ReplaceResult127 result =
        fr::replace_all127(&target, query, replacement,
                           options);
    check(contains(result.error, needle) &&
              target == snapshot,
          what);
  };
  refused(fixture_corpus(), "harbor", "harbor",
          "ReplaceIdenticalRefused", "identical refused");
  refused(fixture_corpus(), "zzzz", "pier",
          "NoMatchesRefused", "no matches refused");
  refused(fixture_corpus(), "", "pier",
          "QueryEmptyRefused", "empty query refused");
  fr::Corpus127 locked = fixture_corpus();
  locked.entities.push_back({9, "Harbor Vault", true});
  refused(locked, "harbor", "pier", "LockedItemRefused",
          "locked entity blocks whole replace");
  fr::Corpus127 readonly_script = fixture_corpus();
  readonly_script.scripts[0].read_only = true;
  refused(readonly_script, "harbor", "pier",
          "LockedItemRefused",
          "read only script blocks whole replace");
  fr::Corpus127 readonly_asset = fixture_corpus();
  readonly_asset.assets[0].read_only = true;
  refused(readonly_asset, "harbor", "pier",
          "LockedItemRefused",
          "read only asset blocks whole replace");
  fr::Corpus127 empty_name;
  empty_name.entities.push_back({1, "harbor", false});
  refused(empty_name, "harbor", "",
          "EmptyNameAfterReplaceRefused",
          "empty resulting name refused");
  fr::Corpus127 collision;
  collision.assets.push_back(
      {10, "harbor_mesh", "assets/a.glb", false});
  collision.assets.push_back(
      {11, "pier_mesh", "assets/b.glb", false});
  refused(collision, "harbor", "pier",
          "AssetNameCollisionRefused",
          "asset collision refused whole");
  // Host validator refusal, corpus identical.
  fr::Corpus127 validated = fixture_corpus();
  const fr::Corpus127 validated_before = validated;
  const fr::ReplaceResult127 validator_result =
      fr::replace_all127(
          &validated, "harbor", "pier", options,
          [](const fr::Corpus127& candidate) {
            return candidate.entities[0].name ==
                           "pier Gate"
                       ? std::string("HostGate:closed")
                       : std::string();
          });
  check(contains(validator_result.error,
                 "ValidatorRefused") &&
            contains(validator_result.error, "HostGate") &&
            validated == validated_before,
        "validator refusal named corpus identical");
  // Empty replacement deletion in script content.
  fr::Corpus127 deletion = fixture_corpus();
  const fr::ReplaceResult127 deleted = fr::replace_all127(
      &deletion, "harbor ", "", options);
  check(deleted.ok() &&
            deletion.scripts[1].content ==
                "a in winter\n" &&
            deletion.entities[1].name == "lamp",
        "empty replacement deletes");
  check(contains(fr::replace_all127(nullptr, "a", "b",
                                    options)
                     .error,
                 "NullTarget") &&
            contains(fr::apply_plan127(nullptr, plan).error,
                     "NullTarget"),
        "replace null targets refused");
}

void test_replace_undo() {
  const fr::Options127 options;
  fr::Corpus127 corpus = fixture_corpus();
  const fr::Corpus127 before = corpus;
  uh::History116 history;
  const fr::ReplaceResult127 done =
      fr::replace_all_undoable127(&corpus, &history,
                                  "harbor", "pier",
                                  options);
  check(done.ok() && done.total_occurrences == 7 &&
            history.total() == 1 && history.cursor() == 1 &&
            history.can_undo() && !history.can_redo() &&
            contains(history.view().current_label,
                     "Find/replace"),
        "undoable replace one history entry");
  const fr::Corpus127 after = corpus;
  check(history.undo().ok() && corpus == before &&
            history.can_redo(),
        "undo restores exact before corpus");
  check(history.redo().ok() && corpus == after,
        "redo reapplies after corpus");
  // Diverged corpus: undo refuses by name, the
  // timeline rolls back, outside edit stands.
  corpus.entities[0].name = "Outside Edit";
  const uh::Result116 diverged = history.undo();
  check(!diverged.ok() &&
            contains(diverged.error,
                     "StaleCorpusRefused") &&
            history.cursor() == 1 &&
            corpus.entities[0].name == "Outside Edit",
        "diverged undo refused rolled back");
  corpus.entities[0].name = after.entities[0].name;
  check(history.undo().ok() && corpus == before,
        "undo after restoring divergence works");
  // A refused plan pushes no entry, corpus intact.
  fr::Corpus127 locked = fixture_corpus();
  locked.entities.push_back({9, "Harbor Vault", true});
  const fr::Corpus127 locked_before = locked;
  uh::History116 locked_history;
  const fr::ReplaceResult127 refused_result =
      fr::replace_all_undoable127(&locked, &locked_history,
                                  "harbor", "pier",
                                  options);
  check(contains(refused_result.error,
                 "LockedItemRefused") &&
            locked == locked_before &&
            locked_history.total() == 0,
        "refused plan no history entry");
  check(contains(fr::replace_all_undoable127(
                     nullptr, &history, "a", "b", options)
                     .error,
                 "NullTarget") &&
            contains(fr::replace_all_undoable127(
                         &corpus, nullptr, "a", "b", options)
                         .error,
                     "NullTarget"),
        "undoable null targets refused");
}

void test_state_machine() {
  fr::Corpus127 corpus = fixture_corpus();
  fr::State127 state;
  check(contains(fr::set_query127(&state, corpus, "harbor"),
                 "OverlayClosedRefused"),
        "closed overlay query refused");
  check(fr::open127(&state, corpus).empty() && state.open &&
            state.total == 0 && state.selected == -1 &&
            state.last_status == "query_empty",
        "open empty query named handling");
  check(fr::set_query127(&state, corpus, "harbor")
                .empty() &&
            state.total == 7 && state.hits.size() == 7 &&
            state.selected == 0,
        "set query searches preview");
  check(fr::set_replacement127(&state, corpus, "pier")
                .empty() &&
            contains(state.hits[0].context_after, "[pier]"),
        "set replacement refreshes preview");
  // Illegal edits refuse untouched.
  const std::string query_before = state.query;
  check(contains(fr::set_query127(&state, corpus, "a\nb"),
                 "QueryNewlineRefused") &&
            state.query == query_before && state.total == 7,
        "illegal query refused state untouched");
  fr::Options127 no_source = state.options;
  no_source.include_entities = false;
  no_source.include_scripts = false;
  no_source.include_assets = false;
  check(contains(fr::set_options127(&state, corpus,
                                    no_source),
                 "NoSourceSelectedRefused") &&
            state.options.include_entities,
        "illegal options refused state untouched");
  // Options recount: whole word drops the asset.
  fr::Options127 whole = state.options;
  whole.whole_word = true;
  check(fr::set_options127(&state, corpus, whole).empty() &&
            state.total == 6 && state.asset_total == 0,
        "whole word toggle recounts");
  fr::Options127 plain = state.options;
  plain.whole_word = false;
  check(fr::set_options127(&state, corpus, plain).empty() &&
            state.total == 7,
        "whole word off recounts back");
  // Wrap-around movement + Enter jump request.
  const fr::ChordCheck127 chord =
      fr::check_chord127(sc::default_table());
  check(fr::move127(&state, -1).empty() &&
            state.selected == 6,
        "move up wraps to last");
  const fr::KeyResult127 jump =
      fr::key127(&state, corpus, chord, fr::Key127::Enter);
  check(jump.ok() && jump.action == "jump" &&
            jump.has_hit &&
            jump.hit.source == fr::Source127::Asset &&
            corpus == fixture_corpus(),
        "enter jump request never replaces");
  check(fr::key127(&state, corpus, chord, fr::Key127::Down)
                .action == "moved" &&
            state.selected == 0,
        "down wraps to first");
  // Replace-all from the card, one history entry,
  // preview refreshes to zero.
  uh::History116 history;
  const fr::ReplaceResult127 done =
      fr::replace_all_state127(&state, &corpus, &history);
  check(done.ok() && done.total_occurrences == 7 &&
            history.total() == 1 && state.total == 0 &&
            state.hits.empty() &&
            state.replaces_total == 1 &&
            state.replaced_occurrences == 7 && state.open,
        "state replace all history preview refresh");
  check(history.undo().ok() &&
            corpus == fixture_corpus(),
        "state replace undo restores corpus");
  // Refusal from the card: locked corpus, overlay
  // stays open, corpus + history untouched.
  fr::Corpus127 locked = fixture_corpus();
  locked.scripts[1].read_only = true;
  const fr::Corpus127 locked_before = locked;
  check(fr::set_query127(&state, locked, "harbor").empty() &&
            state.total == 7,
        "locked preview still searches");
  uh::History116 locked_history;
  const fr::ReplaceResult127 refused_result =
      fr::replace_all_state127(&state, &locked,
                               &locked_history);
  check(contains(refused_result.error,
                 "LockedItemRefused") &&
            contains(state.last_error, "LockedItemRefused") &&
            state.open && locked == locked_before &&
            locked_history.total() == 0,
        "card refusal open corpus history untouched");
  // Escape closes; toggle reopens; held chord
  // refuses toggle by name.
  check(fr::key127(&state, locked, chord,
                   fr::Key127::Escape)
                .action == "closed" &&
            !state.open,
        "escape closes overlay");
  check(fr::key127(&state, locked, chord,
                   fr::Key127::Escape)
                .action == "ignored_closed",
        "escape closed ignored");
  check(fr::key127(&state, locked, chord,
                   fr::Key127::Toggle)
                .action == "opened" &&
            state.open,
        "toggle chord opens");
  sc::ShortcutTable held = sc::default_table();
  sc::ShortcutEntry entry;
  entry.action_id = "other_action";
  entry.label = "Other";
  entry.chord = "Ctrl+Shift+F";
  entry.context = sc::ShortcutContext::Global;
  entry.panel_id = "shell";
  (void)sc::register_shortcut(&held, entry);
  const fr::ChordCheck127 held_chord =
      fr::check_chord127(held);
  const fr::KeyResult127 held_toggle = fr::key127(
      &state, locked, held_chord, fr::Key127::Toggle);
  check(contains(held_toggle.error, "ChordHeldRefused") &&
            contains(held_toggle.error, "other_action") &&
            state.open,
        "held chord toggle refused open stands");
  // Empty query replace refuses named.
  check(fr::set_query127(&state, locked, "").empty() &&
            state.total == 0 &&
            contains(fr::replace_all_state127(
                         &state, &locked, nullptr)
                         .error,
                     "QueryEmptyRefused"),
        "empty query replace refused named");
  check(contains(fr::move127(&state, 1),
                 "NoSelectionRefused"),
        "move without hits refused named");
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
  for (const std::string& text : fr::drawn_zh_copy127()) {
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
        "every drawn findreplace zh codepoint in merge");
  // Ripple counted honestly: no new glyphs, the
  // merge stays at the 126th cut's 359.
  check(codepoints.merge_codepoints.size() ==
            kExpectedMerge127,
        "atlas merge unchanged 359 ripple zero");
  std::printf(
      "EVIDENCE atlas merge=%zu authored_extra=%zu "
      "drawn_zh_cps=%zu\n",
      codepoints.merge_codepoints.size(),
      codepoints.authored_extra_count, drawn_cps);
  UiContext ui;
  check(ui.init().ok(), "ui init for atlas");
  check(ui.cjk_merged() &&
            ui.cjk_glyph_count() ==
                codepoints.merge_codepoints.size(),
        "ui atlas full merge incl findreplace copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  bool glyphs = font != nullptr;
  for (const std::string& text : fr::drawn_zh_copy127()) {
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
  check(glyphs, "findreplace zh glyphs resolve no fallback");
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
    write_evidence_png(dir, name, image, width, height);
    return image;
  };
  const auto render_whole =
      [&](fr::State127* state,
          const s110::EditorSettings110& settings,
          fr::WholeWindowProbe127* probe) {
        i18n::I18nState language = settings.language;
        const s111::LocalizedCopy111 copy =
            s111::build_localized_copy111(
                rc::app_i18n_table118(), &language);
        check(copy.ok(), "frame copy builds");
        ui.begin_frame({}, static_cast<std::uint32_t>(width),
                       static_cast<std::uint32_t>(height),
                       1.0f, 1.0f / 60.0f);
        const std::string error =
            fr::render_whole_window127(state, settings,
                                       copy, theme, probe);
        ImDrawData* draw = ui.end_frame();
        check(draw != nullptr && draw->TotalVtxCount > 0,
              "frame draw data");
        return error;
      };
  const auto click_at = [&](float cx, float cy,
                            fr::State127* state,
                            const s110::EditorSettings110&
                                settings,
                            fr::WholeWindowProbe127* probe) {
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
                     static_cast<std::uint32_t>(height),
                     1.0f, 1.0f / 60.0f);
      i18n::I18nState language = settings.language;
      const s111::LocalizedCopy111 copy =
          s111::build_localized_copy111(
              rc::app_i18n_table118(), &language);
      (void)fr::render_whole_window127(state, settings,
                                       copy, theme, probe);
      (void)ui.end_frame();
    }
  };

  s110::EditorSettings110 en_settings =
      s111::default_app_settings111();
  fr::Corpus127 corpus = fixture_corpus();
  fr::State127 state;
  check(fr::open127(&state, corpus).empty() &&
            fr::set_query127(&state, corpus, "harbor")
                .empty() &&
            fr::set_replacement127(&state, corpus, "pier")
                .empty(),
        "frame fixture open query replacement");

  // EN whole window: chrome at 68 panels, overlay
  // card with seven preview rows, first selected.
  fr::WholeWindowProbe127 en_probe;
  check(render_whole(&state, en_settings, &en_probe)
                .empty() &&
            en_probe.view_menu_items == 68 &&
            en_probe.dock_seed_entries == 68 &&
            en_probe.menu_labels == 3 &&
            en_probe.panel_titles == 8,
        "en whole chrome panels 68");
  check(en_probe.overlay.drawn &&
            en_probe.overlay.title ==
                "Find and Replace (global)" &&
            en_probe.overlay.rows_drawn == 7 &&
            en_probe.overlay.highlighted_rows == 1 &&
            en_probe.overlay.selected_row == 0 &&
            contains(en_probe.overlay.counts_label,
                     "Results: 7"),
        "en overlay seven rows first selected");
  check(contains(en_probe.overlay.rows[0].text,
                 "[entity] Harbor Gate") &&
            contains(en_probe.overlay.rows[0].text,
                     "[Harbor] Gate") &&
            contains(en_probe.overlay.rows[0].text,
                     "[pier] Gate") &&
            contains(en_probe.overlay.rows[4].text,
                     "[script] scripts/harbor_gate.txt:2:1") &&
            contains(en_probe.overlay.rows[6].text,
                     "[asset] harbor_gate_mesh"),
        "en rows source position context after");
  check(en_probe.overlay.query_y1 <=
                en_probe.overlay.replace_y0 &&
            en_probe.overlay.replace_all_x0 <
                en_probe.overlay.close_x0 &&
            en_probe.overlay.replace_all_y1 <=
                en_probe.overlay.y1,
        "en card rects ordered inside card");
  const std::vector<std::uint8_t> en_image =
      capture("findreplace127_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en whole window rasterized");
  std::printf(
      "EVIDENCE en rows=%d selected=%d counts=%s\n",
      en_probe.overlay.rows_drawn,
      en_probe.overlay.selected_row,
      en_probe.overlay.counts_label.c_str());

  // Injected row click selects the script row.
  const fr::RowRect127 row = en_probe.overlay.rows[4];
  fr::WholeWindowProbe127 row_click;
  click_at((row.x0 + row.x1) * 0.5f,
           (row.y0 + row.y1) * 0.5f, &state, en_settings,
           &row_click);
  check(row_click.overlay.clicked_row == 4 &&
            state.selected == 4,
        "injected row click selects");
  // Injected match-case toggle: reported, host
  // transaction recounts to the cased total, then
  // toggles back.
  fr::WholeWindowProbe127 case_click;
  click_at((en_probe.overlay.case_x0 +
            en_probe.overlay.case_x1) *
               0.5f,
           (en_probe.overlay.case_y0 +
            en_probe.overlay.case_y1) *
               0.5f,
           &state, en_settings, &case_click);
  check(case_click.overlay.case_clicked,
        "injected match case click reported");
  fr::Options127 cased = state.options;
  cased.case_sensitive = true;
  check(fr::set_query127(&state, corpus, "Harbor").empty() &&
            fr::set_options127(&state, corpus, cased)
                .empty() &&
            state.total == 3,
        "host match case transaction recounts");
  check(fr::set_query127(&state, corpus, "harbor").empty() &&
            fr::set_options127(&state, corpus,
                               fr::Options127())
                .empty() &&
            state.total == 7,
        "host options reset recounts back");
  // Injected replace-all click: reported, host
  // transaction lands one history entry.
  fr::WholeWindowProbe127 replace_probe;
  check(render_whole(&state, en_settings, &replace_probe)
            .empty(),
        "replace frame renders");
  fr::WholeWindowProbe127 replace_click;
  click_at((replace_probe.overlay.replace_all_x0 +
            replace_probe.overlay.replace_all_x1) *
               0.5f,
           (replace_probe.overlay.replace_all_y0 +
            replace_probe.overlay.replace_all_y1) *
               0.5f,
           &state, en_settings, &replace_click);
  check(replace_click.overlay.replace_all_clicked &&
            corpus == fixture_corpus(),
        "injected replace click reported not performed");
  uh::History116 history;
  const fr::ReplaceResult127 done =
      fr::replace_all_state127(&state, &corpus, &history);
  check(done.ok() && done.total_occurrences == 7 &&
            history.total() == 1 && state.total == 0,
        "host replace transaction one entry");
  fr::WholeWindowProbe127 after_probe;
  check(render_whole(&state, en_settings, &after_probe)
                .empty() &&
            after_probe.overlay.rows_drawn == 0 &&
            contains(after_probe.overlay.counts_label,
                     "Results: 0"),
        "after replace card shows zero results");
  (void)capture("findreplace127_en_after.png");
  // Injected close click closes through the host.
  fr::WholeWindowProbe127 close_click;
  click_at((after_probe.overlay.close_x0 +
            after_probe.overlay.close_x1) *
               0.5f,
           (after_probe.overlay.close_y0 +
            after_probe.overlay.close_y1) *
               0.5f,
           &state, en_settings, &close_click);
  check(close_click.overlay.close_clicked && state.open,
        "injected close click reported not performed");
  check(fr::close127(&state).empty() && !state.open,
        "host close transaction");
  fr::WholeWindowProbe127 closed_probe;
  check(render_whole(&state, en_settings, &closed_probe)
                .empty() &&
            !closed_probe.overlay.drawn,
        "closed overlay draws no card");

  // ZH whole window: zh title / tags / counts on
  // the CJK atlas, seven rows again on a fresh
  // corpus.
  s110::EditorSettings110 zh_settings = en_settings;
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              rc::app_registry118())
            .empty(),
        "zh settings");
  fr::Corpus127 zh_corpus = fixture_corpus();
  fr::State127 zh_state;
  check(fr::open127(&zh_state, zh_corpus).empty() &&
            fr::set_query127(&zh_state, zh_corpus, "harbor")
                .empty() &&
            fr::set_replacement127(&zh_state, zh_corpus,
                                   "pier")
                .empty(),
        "zh fixture open query replacement");
  fr::WholeWindowProbe127 zh_probe;
  check(render_whole(&zh_state, zh_settings, &zh_probe)
                .empty() &&
            zh_probe.view_menu_items == 68 &&
            zh_probe.overlay.drawn &&
            zh_probe.overlay.title == "全局找与换" &&
            zh_probe.overlay.rows_drawn == 7 &&
            contains(zh_probe.overlay.counts_label,
                     "结果: 7") &&
            contains(zh_probe.overlay.rows[0].text,
                     "[场景] Harbor Gate") &&
            contains(zh_probe.overlay.rows[4].text,
                     "[脚本]") &&
            contains(zh_probe.overlay.rows[6].text,
                     "[资产]"),
        "zh overlay title tags counts rows");
  const std::vector<std::uint8_t> zh_image =
      capture("findreplace127_zh.png");
  check(count_non_clear(zh_image, th::gray(18)) > 60000,
        "zh whole window rasterized");
  std::printf(
      "EVIDENCE zh rows=%d title=%s counts=%s\n",
      zh_probe.overlay.rows_drawn,
      zh_probe.overlay.title.c_str(),
      zh_probe.overlay.counts_label.c_str());

  // Broken theme refuses named; null state too.
  ui.begin_frame({}, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  th::Theme broken = theme;
  broken.tokens.clear();
  fr::Probe127 broken_probe;
  check(!fr::render_overlay127(&zh_state, broken,
                               i18n::Language::En,
                               &broken_probe)
             .empty(),
        "invalid theme overlay refused named");
  check(contains(fr::render_overlay127(nullptr, theme,
                                       i18n::Language::En,
                                       &broken_probe),
                 "NullTarget"),
        "null state overlay refused named");
  (void)ui.end_frame();
  ui.shutdown();
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance127-20261227";
  test_flags_registry_chord();
  test_search();
  test_search_cjk_overlap();
  test_replace_transaction();
  test_replace_undo();
  test_state_machine();
  test_atlas();
  test_frames(dir);
  std::printf("editor127 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
