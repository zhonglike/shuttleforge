// Sixty-ninth cut B group: editor step 19 data
// layers -- font / text panel data (family, size,
// weight, line height, letter / word spacing,
// glyph coverage ranges with the CJK gap named,
// alignment / wrap / overflow layout parameters,
// applied=false, render_text refused), achievement
// / profile panel data (definitions with target
// counts, hidden flags, reward and prerequisite
// references, profile slots with progress percent,
// the locked -> in_progress -> unlocked state
// machine, checksum tamper refusal, persisted=false,
// persist refused), accessibility panel data
// (colour-vision mode / strength, contrast target,
// text scale, reduce motion, subtitles, input
// remapping conflict detection, applied=false).
// Each panel serialises deterministically and
// deserialises strictly and transactionally. Own
// main, single TU, header-only. Real-window GUI /
// real font loading / real text rendering / real
// profile persistence / platform achievements /
// real accessibility application / real input
// capture NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor69.cpp -o ~/.cache/wf69/t69editor
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_accessibility69.h"
#include "weftforge/editor/editor_achievement69.h"
#include "weftforge/editor/editor_text69.h"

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
bool near(double a, double b, double eps = 1e-4) {
  return std::fabs(a - b) <= eps;
}
std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, from.size(), to);
  return text;
}
const float kNan = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// ---- Text --------------------------------------------------
namespace txt = wf::editor::text69;

txt::GlyphRange glyph_range(const std::string& id,
                            std::uint32_t first,
                            std::uint32_t last) {
  txt::GlyphRange entry;
  entry.id = id;
  entry.first_codepoint = first;
  entry.last_codepoint = last;
  return entry;
}

void test_text_field_validation() {
  check(!txt::kRealWindowVerified && !txt::kRealFontVerified &&
            !txt::kRealTextRenderVerified,
        "text caliber flags false");
  check(txt::validate_font(txt::FontSettings{}).empty(),
        "default font valid");
  check(txt::validate_layout(txt::FontSettings{},
                             txt::LayoutSettings{})
            .empty(),
        "default layout valid");
  check(near(txt::line_height_px(txt::FontSettings{}), 20.0),
        "default line height 16*1.25");
  check(!txt::is_bold(txt::FontSettings{}),
        "default weight not bold");
  {
    txt::FontSettings font;
    font.weight = 700;
    check(txt::is_bold(font) && txt::validate_font(font).empty(),
          "weight 700 bold and valid");
    font.weight = 450;
    check(contains(txt::validate_font(font),
                   "TextFontWeightNotStaticStep"),
          "static weight 450 refused named");
    font.variable_font = true;
    check(txt::validate_font(font).empty(),
          "variable weight 450 valid");
    font.weight = 1000;
    check(contains(txt::validate_font(font),
                   "TextFieldOutOfRange:font:weight=1000"),
          "weight over range named");
    font.weight = 0;
    check(contains(txt::validate_font(font), "weight=0"),
          "weight under range named");
  }
  {
    txt::FontSettings font;
    font.family = "";
    check(contains(txt::validate_font(font),
                   "TextFontFamilyInvalid"),
          "empty family refused named");
    font.family = " MiSans";
    check(contains(txt::validate_font(font),
                   "TextFontFamilyInvalid"),
          "leading space family refused named");
    font.family = "MiSans";
    font.fallback_family = "MiSans";
    check(contains(txt::validate_font(font),
                   "TextFontFallbackSameAsPrimary"),
          "fallback same as primary refused named");
    font.fallback_family = "Noto Sans CJK SC";
    check(txt::validate_font(font).empty(),
          "distinct fallback with spaces valid");
  }
  {
    txt::FontSettings font;
    font.size_px = 5.0f;
    check(contains(txt::validate_font(font),
                   "TextFieldOutOfRange:font:size_px=5"),
          "size under range named");
    font.size_px = kNan;
    check(contains(txt::validate_font(font), "size_px=nan"),
          "size nan named");
    font.size_px = 16.0f;
    font.line_height_ratio = 0.5f;
    check(contains(txt::validate_font(font),
                   "line_height_ratio=0.5"),
          "line height under range named");
    font.line_height_ratio = 1.25f;
    font.letter_spacing_em = 1.5f;
    check(contains(txt::validate_font(font),
                   "letter_spacing_em=1.5"),
          "letter spacing over range named");
    font.letter_spacing_em = 0.0f;
    font.word_spacing_em = kInf;
    check(contains(txt::validate_font(font),
                   "word_spacing_em=inf"),
          "word spacing inf named");
  }
  {
    const txt::FontSettings font;
    txt::LayoutSettings layout;
    layout.align = txt::TextAlign::Justify;
    layout.wrap = txt::WrapMode::None;
    check(contains(txt::validate_layout(font, layout),
                   "TextJustifyWithoutWrap"),
          "justify without wrap refused named");
    layout.wrap = txt::WrapMode::Word;
    check(txt::validate_layout(font, layout).empty(),
          "justify with word wrap valid");
    layout.overflow = txt::OverflowMode::Ellipsis;
    check(contains(txt::validate_layout(font, layout),
                   "TextEllipsisWithoutLineCap"),
          "ellipsis without line cap refused named");
    layout.max_lines = 2;
    check(txt::validate_layout(font, layout).empty(),
          "ellipsis with line cap valid");
    layout.overflow = txt::OverflowMode::ShrinkToFit;
    layout.min_size_px = 16.0f;
    check(contains(txt::validate_layout(font, layout),
                   "TextShrinkFloorNotBelowSize"),
          "shrink floor at size refused named");
    layout.min_size_px = 10.0f;
    check(txt::validate_layout(font, layout).empty(),
          "shrink floor below size valid");
    layout.hyphenation = true;
    layout.wrap = txt::WrapMode::Character;
    check(contains(txt::validate_layout(font, layout),
                   "TextHyphenationWithoutWordWrap"),
          "hyphenation without word wrap refused named");
    layout.wrap = txt::WrapMode::Word;
    layout.max_lines = -1;
    check(contains(txt::validate_layout(font, layout),
                   "max_lines=-1"),
          "negative line cap named");
  }
}

void test_text_panel_validation() {
  const txt::TextPanel panel = txt::default_panel();
  check(txt::validate_panel(panel).empty(),
        "default text panel valid");
  check(!panel.applied, "default text panel applied false");
  const txt::TextReport report = txt::report_text(panel);
  check(report.ok() && !report.applied,
        "text report ok applied false");
  check(report.cjk_gap, "default report names cjk gap");
  check(report.gaps.size() == 1 &&
            contains(report.gaps[0].name(),
                     "TextCjkCoverageGap") &&
            contains(report.gaps[0].name(), "U+4E00..U+9FFF"),
        "cjk gap named with codepoints");
  check(near(report.coverage_percent, 0.4505, 1e-3),
        "default coverage percent latin share only");
  check(contains(txt::describe_panel(panel), "cjk_gap=true") &&
            contains(txt::describe_panel(panel), "applied=false") &&
            contains(txt::describe_panel(panel), "NOT_VERIFIED"),
        "text describe plain caliber");
  check(contains(txt::render_text(panel, "hello"),
                 "TextRenderRefused") &&
            contains(txt::render_text(panel, "hello"),
                     "TextCjkCoverageGap") &&
            contains(txt::render_text(panel, "hello"),
                     "real_text_render=NOT_VERIFIED"),
        "render_text refused named with gap");
  {
    txt::TextPanel bad = panel;
    bad.applied = true;
    check(contains(txt::validate_panel(bad),
                   "TextAppliedInDataLayer"),
          "applied true refused named");
  }
  {
    txt::TextPanel strict = panel;
    strict.layout.require_full_coverage = true;
    check(contains(txt::validate_panel(strict),
                   "TextFullCoverageRequired") &&
            contains(txt::validate_panel(strict),
                     "TextCjkCoverageGap"),
          "full coverage required refuses cjk gap named");
    txt::TextPanel full = strict;
    check(txt::add_coverage_range(
              &full, glyph_range("cjk_unified", txt::kCjkFirst,
                                 txt::kCjkLast))
              .empty(),
          "adding cjk coverage accepted");
    check(txt::validate_panel(full).empty() &&
              txt::coverage_gaps(full).empty() &&
              near(txt::coverage_percent(full), 100.0),
          "full coverage panel valid at 100 percent");
    check(contains(txt::render_text(full, "hello"),
                   "coverage_gaps=0"),
          "render_text still refused at full coverage");
  }
  {
    // Partial CJK coverage splits the gap in two.
    txt::TextPanel partial = panel;
    check(txt::add_coverage_range(
              &partial, glyph_range("cjk_part", 0x5000, 0x5FFF))
              .empty(),
          "partial cjk coverage accepted");
    const std::vector<txt::CoverageGap> gaps =
        txt::coverage_gaps(partial);
    check(gaps.size() == 2 && gaps[0].cjk && gaps[1].cjk &&
              gaps[0].last_codepoint == 0x4FFF &&
              gaps[1].first_codepoint == 0x6000,
          "partial coverage splits cjk gap");
  }
  {
    txt::TextPanel bad = panel;
    bad.coverage_ranges.push_back(
        glyph_range("overlap", 0x40, 0x50));
    check(contains(txt::validate_panel(bad),
                   "TextRangesNotSortedNonOverlapping"),
          "overlapping coverage refused named");
    bad = panel;
    bad.required_ranges.push_back(
        glyph_range("basic_latin", 0xA0, 0xFF));
    check(contains(txt::validate_panel(bad),
                   "TextRangeIdDuplicate"),
          "duplicate required id refused named");
    bad = panel;
    bad.coverage_ranges.push_back(
        glyph_range("surrogates", 0xD800, 0xDFFF));
    check(contains(txt::validate_panel(bad),
                   "TextRangeIncludesSurrogates"),
          "surrogate range refused named");
    bad = panel;
    bad.coverage_ranges.push_back(
        glyph_range("backwards", 0x300, 0x200));
    check(contains(txt::validate_panel(bad),
                   "TextRangeCodepointsInvalid"),
          "backwards range refused named");
    bad = panel;
    bad.coverage_ranges.push_back(
        glyph_range("bad id!", 0x100, 0x17F));
    check(contains(txt::validate_panel(bad),
                   "TextRangeIdInvalid"),
          "bad range id refused named");
  }
}

void test_text_transactions_serialize() {
  txt::TextPanel panel = txt::default_panel();
  txt::FontSettings font = panel.font;
  font.size_px = 20.0f;
  font.weight = 600;
  font.fallback_family = "Noto Sans CJK SC";
  check(txt::set_font(&panel, font).empty() &&
            panel.font.size_px == 20.0f,
        "set_font accepted");
  const txt::TextPanel before = panel;
  txt::FontSettings bad_font = font;
  bad_font.weight = 450;
  check(contains(txt::set_font(&panel, bad_font),
                 "TextFontWeightNotStaticStep") &&
            panel == before,
        "refused set_font leaves panel untouched");
  txt::LayoutSettings layout = panel.layout;
  layout.align = txt::TextAlign::Center;
  layout.overflow = txt::OverflowMode::Ellipsis;
  layout.max_lines = 3;
  check(txt::set_layout(&panel, layout).empty(),
        "set_layout accepted");
  check(contains(txt::add_coverage_range(
                     &panel, glyph_range("basic_latin", 0x20,
                                         0x7E)),
                 "TextRangeIdDuplicate") &&
            panel.coverage_ranges.size() == 1,
        "duplicate coverage add refused untouched");
  check(txt::add_required_range(
            &panel, glyph_range("hangul_syllables", 0xAC00, 0xD7A3))
            .empty(),
        "add required range accepted");
  check(contains(txt::remove_required_range(&panel, "ghost"),
                 "TextRequiredRangeUnknown"),
        "remove unknown required refused named");
  check(txt::remove_required_range(&panel, "hangul_syllables")
            .empty(),
        "remove required range accepted");
  check(contains(txt::remove_coverage_range(&panel, "ghost"),
                 "TextCoverageRangeUnknown"),
        "remove unknown coverage refused named");

  const txt::SerializeResult text = txt::serialize_panel(panel);
  check(text.ok() && !text.applied &&
            contains(text.text, "text69-panel v1\n") &&
            contains(text.text, "applied=false\n") &&
            contains(text.text,
                     "fallback_family=Noto%20Sans%20CJK%20SC"),
        "text serialize header and escaped family");
  txt::TextPanel restored;
  check(txt::deserialize_panel(text.text, &restored).empty() &&
            restored == panel,
        "text round-trip exact");
  check(txt::serialize_panel(restored).text == text.text,
        "text serialize deterministic");
  {
    txt::TextPanel target = panel;
    check(contains(txt::deserialize_panel(
                       replaced(text.text, "applied=false",
                                "applied=true"),
                       &target),
                   "applied_not_false") &&
              target == panel,
          "text deserialize applied named untouched");
    check(contains(txt::deserialize_panel(
                       replaced(text.text, "align=center",
                                "align=diagonal"),
                       &target),
                   "layout_line") &&
              target == panel,
          "text deserialize bad align named untouched");
    check(contains(txt::deserialize_panel(
                       replaced(text.text, "weight=600",
                                "weight=450"),
                       &target),
                   "TextFontWeightNotStaticStep") &&
              target == panel,
          "text deserialize invalid weight named untouched");
    check(contains(txt::deserialize_panel(text.text + "extra\n",
                                          &target),
                   "trailing_lines") &&
              target == panel,
          "text deserialize trailing lines named untouched");
    check(contains(txt::deserialize_panel("", &target),
                   "reason=header") &&
              target == panel,
          "text deserialize empty named untouched");
  }
  const txt::SerializeResult empty_text =
      txt::serialize_panel(txt::TextPanel{});
  txt::TextPanel empty_restored = panel;
  check(empty_text.ok() &&
            contains(empty_text.text, "fallback_family=~\n") ==
                false &&
            txt::deserialize_panel(empty_text.text,
                                   &empty_restored)
                .empty() &&
            empty_restored == txt::TextPanel{},
        "empty text panel round-trip");
  check(near(txt::coverage_percent(txt::TextPanel{}), 100.0),
        "no required ranges is full coverage");
  {
    txt::TextPanel bad = panel;
    bad.font.size_px = 999.0f;
    const txt::SerializeResult refused =
        txt::serialize_panel(bad);
    check(!refused.ok() && refused.text.empty() &&
              !refused.applied,
          "text serialize refused on invalid panel");
  }
}

// ---- Achievement -------------------------------------------
namespace ach = wf::editor::achievement69;

ach::AchievementDef definition(const std::string& id,
                               std::uint64_t target) {
  ach::AchievementDef def;
  def.id = id;
  def.target_count = target;
  return def;
}
ach::AchievementPanel achievement_panel() {
  ach::AchievementPanel panel;
  ach::AchievementDef first = definition("first_steps", 1);
  first.points = 10;
  first.reward_ref = "badge_first_steps";
  ach::AchievementDef collector = definition("collector", 100);
  collector.points = 50;
  collector.reward_ref = "badge_collector";
  collector.prerequisite_id = "first_steps";
  ach::AchievementDef secret = definition("hidden_secret", 5);
  secret.hidden = true;
  panel.definitions.push_back(first);
  panel.definitions.push_back(collector);
  panel.definitions.push_back(secret);
  ach::ProfileSlot slot;
  slot.id = "slot_main";
  slot.display_name = "Main Profile";
  slot.authored_progress_percent = 0.0f;
  ach::seal_slot(&slot);
  panel.slots.push_back(slot);
  return panel;
}

void test_achievement_field_validation() {
  check(!ach::kRealWindowVerified &&
            !ach::kRealPersistenceVerified &&
            !ach::kRealPlatformVerified,
        "achievement caliber flags false");
  check(ach::transition_legal(ach::UnlockState::Locked,
                              ach::UnlockState::InProgress) &&
            ach::transition_legal(ach::UnlockState::Locked,
                                  ach::UnlockState::Unlocked) &&
            ach::transition_legal(ach::UnlockState::InProgress,
                                  ach::UnlockState::Unlocked) &&
            !ach::transition_legal(ach::UnlockState::Unlocked,
                                   ach::UnlockState::InProgress) &&
            !ach::transition_legal(ach::UnlockState::InProgress,
                                   ach::UnlockState::Locked),
        "unlock state machine edges");
  check(ach::validate_definition(definition("ok_id", 1)).empty(),
        "plain definition valid");
  {
    ach::AchievementDef def = definition("bad id!", 1);
    check(contains(ach::validate_definition(def),
                   "AchievementIdInvalid"),
          "bad achievement id refused named");
    def = definition("zero_target", 0);
    check(contains(ach::validate_definition(def),
                   "AchievementTargetCountInvalid"),
          "zero target refused named");
    def = definition("points_no_reward", 1);
    def.points = 10;
    check(contains(ach::validate_definition(def),
                   "AchievementPointsWithoutReward"),
          "points without reward refused named");
    def.reward_ref = "badge";
    def.points = 1001;
    check(contains(ach::validate_definition(def),
                   "AchievementPointsInvalid"),
          "points over cap refused named");
    def.points = 10;
    def.prerequisite_id = "points_no_reward";
    check(contains(ach::validate_definition(def),
                   "AchievementPrerequisiteSelf"),
          "self prerequisite refused named");
  }
  const ach::AchievementPanel panel = achievement_panel();
  check(ach::validate_panel(panel).empty(),
        "achievement panel valid");
  check(!panel.persisted, "achievement panel persisted false");
  const ach::AchievementReport report =
      ach::report_achievements(panel);
  check(report.ok() && !report.persisted &&
            report.definition_count == 3 &&
            report.hidden_count == 1 &&
            report.total_points == 60 &&
            report.slot_percents.size() == 1 &&
            near(report.slot_percents[0], 0.0),
        "achievement report counts");
  check(contains(ach::describe_panel(panel),
                 "persisted=false") &&
            contains(ach::describe_panel(panel), "NOT_VERIFIED"),
        "achievement describe plain caliber");
  check(contains(ach::persist(panel),
                 "AchievementPersistRefused") &&
            contains(ach::persist(panel),
                     "real_persistence=NOT_VERIFIED"),
        "persist refused named");
  {
    ach::AchievementPanel bad = panel;
    bad.persisted = true;
    check(contains(ach::validate_panel(bad),
                   "AchievementPersistedInDataLayer"),
          "persisted true refused named");
    bad = panel;
    bad.definitions.push_back(definition("first_steps", 2));
    check(contains(ach::validate_panel(bad),
                   "AchievementIdDuplicate"),
          "duplicate achievement id refused named");
    bad = panel;
    bad.definitions[0].prerequisite_id = "ghost";
    check(contains(ach::validate_panel(bad),
                   "AchievementPrerequisiteUnknown"),
          "unknown prerequisite refused named");
    bad = ach::AchievementPanel{};
    ach::AchievementDef a = definition("a", 1);
    a.prerequisite_id = "b";
    ach::AchievementDef b = definition("b", 1);
    b.prerequisite_id = "a";
    bad.definitions.push_back(a);
    bad.definitions.push_back(b);
    check(contains(ach::validate_panel(bad),
                   "AchievementPrerequisiteCycle"),
          "prerequisite cycle refused named");
    bad = panel;
    bad.slots.push_back(panel.slots[0]);
    check(contains(ach::validate_panel(bad),
                   "AchievementSlotIdDuplicate"),
          "duplicate slot id refused named");
  }
  {
    // Tamper: edit a sealed slot without re-sealing.
    ach::AchievementPanel bad = panel;
    bad.slots[0].display_name = "Forged Profile";
    check(contains(ach::validate_panel(bad),
                   "AchievementChecksumMismatch"),
          "tampered slot name refused named");
    bad = panel;
    bad.slots[0].checksum = 0;
    check(contains(ach::validate_panel(bad),
                   "AchievementChecksumMismatch"),
          "unsealed slot refused named");
    bad = panel;
    bad.slots[0].authored_progress_percent = 50.0f;
    ach::seal_slot(&bad.slots[0]);
    check(contains(ach::validate_panel(bad),
                   "AchievementProgressPercentMismatch"),
          "authored percent mismatch refused named");
    bad.slots[0].authored_progress_percent = 101.0f;
    ach::seal_slot(&bad.slots[0]);
    check(contains(ach::validate_panel(bad),
                   "AchievementProgressPercentInvalid"),
          "authored percent over range refused named");
  }
  {
    // State / count contradictions, each sealed so the
    // checksum is not what refuses them.
    ach::AchievementPanel bad = panel;
    ach::AchievementProgress entry;
    entry.achievement_id = "first_steps";
    entry.current_count = 0;
    entry.state = ach::UnlockState::Unlocked;
    entry.unlocked_at_unix = 1700000000;
    bad.slots[0].progress.push_back(entry);
    ach::seal_slot(&bad.slots[0]);
    check(contains(ach::validate_panel(bad),
                   "AchievementUnlockedBelowTarget"),
          "unlocked below target refused named");
    bad.slots[0].progress[0].current_count = 1;
    bad.slots[0].progress[0].state = ach::UnlockState::Locked;
    bad.slots[0].progress[0].unlocked_at_unix = 0;
    ach::seal_slot(&bad.slots[0]);
    check(contains(ach::validate_panel(bad),
                   "AchievementReachedButNotUnlocked"),
          "reached but locked refused named");
    bad.slots[0].progress[0].achievement_id = "collector";
    bad.slots[0].progress[0].current_count = 3;
    bad.slots[0].progress[0].state =
        ach::UnlockState::InProgress;
    ach::seal_slot(&bad.slots[0]);
    check(contains(ach::validate_panel(bad),
                   "AchievementProgressBehindPrerequisite"),
          "progress behind prerequisite refused named");
    bad.slots[0].progress[0].achievement_id = "ghost";
    ach::seal_slot(&bad.slots[0]);
    check(contains(ach::validate_panel(bad),
                   "AchievementProgressUnknown"),
          "progress for unknown achievement refused named");
  }
}

void test_achievement_transactions_serialize() {
  ach::AchievementPanel panel = achievement_panel();
  check(contains(ach::advance_progress(&panel, "slot_main",
                                       "collector", 1,
                                       1700000000),
                 "AchievementProgressBehindPrerequisite"),
        "advance behind prerequisite refused named");
  check(contains(ach::advance_progress(&panel, "slot_main",
                                       "first_steps", 0,
                                       1700000000),
                 "AchievementAdvanceZeroDelta"),
        "zero delta refused named");
  check(contains(ach::advance_progress(&panel, "ghost_slot",
                                       "first_steps", 1,
                                       1700000000),
                 "AchievementSlotUnknown"),
        "advance unknown slot refused named");
  check(contains(ach::advance_progress(&panel, "slot_main",
                                       "ghost", 1, 1700000000),
                 "AchievementUnknown"),
        "advance unknown achievement refused named");
  const ach::AchievementPanel before = panel;
  check(contains(ach::advance_progress(&panel, "slot_main",
                                       "first_steps", 2,
                                       1700000000),
                 "AchievementProgressOverTarget") &&
            panel == before,
        "advance over target refused untouched");
  check(ach::advance_progress(&panel, "slot_main", "first_steps",
                              1, 1700000000)
            .empty(),
        "advance to unlock accepted");
  const ach::ProfileSlot* slot = panel.find_slot("slot_main");
  check(slot != nullptr &&
            slot->find_progress("first_steps") != nullptr &&
            slot->find_progress("first_steps")->state ==
                ach::UnlockState::Unlocked &&
            slot->find_progress("first_steps")->unlocked_at_unix ==
                1700000000,
        "first_steps unlocked with timestamp");
  check(near(ach::progress_percent(panel, *slot), 33.3333,
             1e-3) &&
            near(slot->authored_progress_percent, 33.3333, 1e-3),
        "progress percent one of three");
  check(ach::validate_panel(panel).empty(),
        "panel valid after unlock resend seal");
  check(contains(ach::advance_progress(&panel, "slot_main",
                                       "first_steps", 1,
                                       1700000001),
                 "AchievementAdvanceAfterUnlock"),
        "advance after unlock refused named");
  check(ach::advance_progress(&panel, "slot_main", "collector",
                              40, 1700000002)
            .empty(),
        "collector partial advance accepted");
  slot = panel.find_slot("slot_main");
  check(slot->find_progress("collector")->state ==
                ach::UnlockState::InProgress &&
            slot->find_progress("collector")->current_count == 40,
        "collector in progress at 40");
  check(contains(ach::advance_progress(&panel, "slot_main",
                                       "collector", 60, 0),
                 "AchievementUnlockedWithoutTimestamp"),
        "unlock without timestamp refused named");
  check(ach::advance_progress(&panel, "slot_main", "collector",
                              60, 1700000003)
            .empty(),
        "collector unlock accepted");
  slot = panel.find_slot("slot_main");
  check(near(ach::progress_percent(panel, *slot), 66.6667,
             1e-3),
        "progress percent two of three");
  check(contains(ach::remove_definition(&panel, "first_steps"),
                 "AchievementRemovePrerequisite"),
        "remove prerequisite definition refused named");
  check(contains(ach::remove_definition(&panel, "collector"),
                 "AchievementRemoveWithProgress"),
        "remove definition with progress refused named");
  check(ach::add_definition(&panel, definition("explorer", 10))
            .empty(),
        "add definition accepted");
  check(ach::validate_panel(panel).empty(),
        "panel valid after add definition percent refresh");
  slot = panel.find_slot("slot_main");
  check(near(slot->authored_progress_percent, 50.0),
        "authored percent refreshed to two of four");
  check(ach::remove_definition(&panel, "explorer").empty(),
        "remove untouched definition accepted");
  {
    ach::ProfileSlot second;
    second.id = "slot_second";
    second.display_name = "Second";
    check(ach::add_slot(&panel, second).empty() &&
              panel.find_slot("slot_second") != nullptr &&
              panel.find_slot("slot_second")->checksum != 0,
          "add slot seals checksum");
    check(contains(ach::remove_slot(&panel, "ghost"),
                   "AchievementSlotUnknown"),
          "remove unknown slot refused named");
    check(ach::remove_slot(&panel, "slot_second").empty(),
          "remove slot accepted");
  }

  const ach::SerializeResult text = ach::serialize_panel(panel);
  check(text.ok() && !text.persisted &&
            contains(text.text, "achievement69-panel v1\n") &&
            contains(text.text, "persisted=false\n") &&
            contains(text.text, "state=unlocked"),
        "achievement serialize header and states");
  ach::AchievementPanel restored;
  check(ach::deserialize_panel(text.text, &restored).empty() &&
            restored == panel,
        "achievement round-trip exact");
  check(ach::serialize_panel(restored).text == text.text,
        "achievement serialize deterministic");
  {
    ach::AchievementPanel target = panel;
    check(contains(ach::deserialize_panel(
                       replaced(text.text, "persisted=false",
                                "persisted=true"),
                       &target),
                   "persisted_not_false") &&
              target == panel,
          "achievement deserialize persisted named untouched");
    check(contains(ach::deserialize_panel(
                       replaced(text.text, "Main%20Profile",
                                "Forged%20Profile"),
                       &target),
                   "AchievementChecksumMismatch") &&
              target == panel,
          "achievement deserialize tamper named untouched");
    check(contains(ach::deserialize_panel(
                       replaced(text.text, "condition=counter",
                                "condition=grind"),
                       &target),
                   "definition_line") &&
              target == panel,
          "achievement deserialize bad condition named");
    check(contains(ach::deserialize_panel(text.text + "extra\n",
                                          &target),
                   "trailing_lines") &&
              target == panel,
          "achievement deserialize trailing named untouched");
  }
  const ach::SerializeResult empty_text =
      ach::serialize_panel(ach::AchievementPanel{});
  ach::AchievementPanel empty_restored = panel;
  check(empty_text.ok() &&
            ach::deserialize_panel(empty_text.text,
                                   &empty_restored)
                .empty() &&
            empty_restored == ach::AchievementPanel{},
        "empty achievement panel round-trip");
  check(near(ach::progress_percent(ach::AchievementPanel{},
                                   ach::ProfileSlot{}),
             100.0),
        "no definitions is full progress");
  {
    ach::AchievementPanel bad = panel;
    bad.slots[0].display_name = "Forged";
    const ach::SerializeResult refused =
        ach::serialize_panel(bad);
    check(!refused.ok() && refused.text.empty() &&
              !refused.persisted,
          "achievement serialize refused on tampered panel");
  }
}

// ---- Accessibility -----------------------------------------
namespace acc = wf::editor::accessibility69;

acc::InputBinding binding(const std::string& action,
                          const std::string& primary,
                          acc::BindingContext context) {
  acc::InputBinding entry;
  entry.action_id = action;
  entry.primary_key = primary;
  entry.context = context;
  return entry;
}
acc::AccessibilityPanel accessibility_panel() {
  acc::AccessibilityPanel panel;
  panel.bindings.push_back(binding("jump", "space",
                                   acc::BindingContext::Gameplay));
  panel.bindings.push_back(
      binding("confirm", "space", acc::BindingContext::Menu));
  acc::InputBinding pause =
      binding("pause_game", "p", acc::BindingContext::Global);
  pause.secondary_key = "f9";
  panel.bindings.push_back(pause);
  return panel;
}

void test_accessibility_field_validation() {
  check(!acc::kRealWindowVerified &&
            !acc::kRealAccessibilityVerified &&
            !acc::kRealInputVerified,
        "accessibility caliber flags false");
  check(acc::validate_settings(acc::AccessibilitySettings{})
            .empty(),
        "default accessibility settings valid");
  check(acc::contrast_meets_aa(acc::AccessibilitySettings{}) &&
            !acc::contrast_meets_aaa(
                acc::AccessibilitySettings{}),
        "default contrast meets AA not AAA");
  check(near(acc::effective_ui_font_px(
                 acc::AccessibilitySettings{}, 16.0f),
             16.0),
        "default ui font scale identity");
  {
    acc::AccessibilitySettings s;
    s.color_vision_strength = 0.5f;
    check(contains(acc::validate_settings(s),
                   "AccessibilityColorVisionStrengthWithoutMode"),
          "strength without mode refused named");
    s.color_vision_mode = acc::ColorVisionMode::Deuteranopia;
    check(acc::validate_settings(s).empty(),
          "deuteranopia with strength valid");
    s.color_vision_strength = 0.0f;
    check(contains(acc::validate_settings(s),
                   "AccessibilityColorVisionModeZeroStrength"),
          "mode with zero strength refused named");
    s.color_vision_strength = 1.5f;
    check(contains(acc::validate_settings(s),
                   "color_vision_strength=1.5"),
          "strength over range named");
  }
  {
    acc::AccessibilitySettings s;
    s.high_contrast = true;
    s.contrast_ratio_target = 3.0f;
    check(contains(acc::validate_settings(s),
                   "AccessibilityHighContrastBelowAa"),
          "high contrast below AA refused named");
    s.contrast_ratio_target = 7.0f;
    check(acc::validate_settings(s).empty() &&
              acc::contrast_meets_aaa(s),
          "high contrast at AAA valid");
    s.contrast_ratio_target = 22.0f;
    check(contains(acc::validate_settings(s),
                   "contrast_ratio_target=22"),
          "contrast over physical cap named");
    s.contrast_ratio_target = kNan;
    check(contains(acc::validate_settings(s),
                   "contrast_ratio_target=nan"),
          "contrast nan named");
  }
  {
    acc::AccessibilitySettings s;
    s.ui_text_scale = 0.4f;
    check(contains(acc::validate_settings(s),
                   "ui_text_scale=0.4"),
          "ui text scale under range named");
    s.ui_text_scale = 2.0f;
    s.subtitle_text_scale = 3.5f;
    check(contains(acc::validate_settings(s),
                   "subtitle_text_scale=3.5"),
          "subtitle text scale over range named");
    s.subtitle_text_scale = 1.5f;
    check(acc::validate_settings(s).empty() &&
              near(acc::effective_ui_font_px(s, 16.0f), 32.0),
          "text scales valid and effective size doubles");
  }
  {
    acc::AccessibilitySettings s;
    s.reduce_motion = true;
    check(contains(acc::validate_settings(s),
                   "AccessibilityReduceMotionIntensityTooHigh"),
          "reduce motion with full intensity refused named");
    s.motion_intensity = 0.1f;
    check(contains(acc::validate_settings(s),
                   "AccessibilityReduceMotionWithScreenShake"),
          "reduce motion with screen shake refused named");
    s.screen_shake_scale = 0.0f;
    check(acc::validate_settings(s).empty(),
          "reduce motion capped valid");
    s.flash_reduction = true;
    check(contains(acc::validate_settings(s),
                   "AccessibilityFlashReductionIntensityTooHigh"),
          "flash reduction uncapped refused named");
    s.flash_intensity = 0.2f;
    check(acc::validate_settings(s).empty(),
          "flash reduction capped valid");
  }
  {
    acc::AccessibilitySettings s;
    s.subtitle_background_opacity = 0.1f;
    check(contains(acc::validate_settings(s),
                   "AccessibilitySubtitleBackgroundTooTransparent"),
          "subtitle background too transparent refused named");
    s.subtitles_enabled = false;
    check(contains(acc::validate_settings(s),
                   "AccessibilitySubtitlesDisabledButOpacitySet"),
          "subtitles disabled with opacity refused named");
    s.subtitle_background_opacity = 0.0f;
    check(acc::validate_settings(s).empty(),
          "subtitles disabled clean valid");
    s.subtitle_max_lines = 5;
    check(contains(acc::validate_settings(s),
                   "subtitle_max_lines=5"),
          "subtitle lines over cap named");
  }
  {
    acc::InputBinding entry =
        binding("jump", "escape", acc::BindingContext::Gameplay);
    check(contains(acc::validate_binding(entry),
                   "AccessibilityBindingKeyReserved"),
          "reserved primary key refused named");
    entry.primary_key = "space";
    entry.secondary_key = "space";
    check(contains(acc::validate_binding(entry),
                   "AccessibilityBindingPrimaryEqualsSecondary"),
          "primary equals secondary refused named");
    entry.secondary_key = "f1";
    check(contains(acc::validate_binding(entry),
                   "AccessibilityBindingKeyReserved"),
          "reserved secondary key refused named");
    entry.secondary_key = "";
    entry.action_id = "bad id!";
    check(contains(acc::validate_binding(entry),
                   "AccessibilityBindingActionIdInvalid"),
          "bad action id refused named");
  }
}

void test_accessibility_panel_validation() {
  const acc::AccessibilityPanel panel = accessibility_panel();
  check(acc::validate_panel(panel).empty(),
        "accessibility panel valid with cross-context key reuse");
  check(!panel.applied, "accessibility panel applied false");
  const acc::AccessibilityReport report =
      acc::report_accessibility(panel);
  check(report.ok() && !report.applied &&
            report.binding_count == 3 &&
            report.key_conflicts == 0 &&
            report.color_vision_mode == "none" &&
            report.subtitles_enabled,
        "accessibility report counts");
  check(contains(acc::describe_panel(panel), "applied=false") &&
            contains(acc::describe_panel(panel), "NOT_VERIFIED"),
        "accessibility describe plain caliber");
  check(contains(acc::apply(panel),
                 "AccessibilityApplyRefused") &&
            contains(acc::apply(panel),
                     "real_accessibility=NOT_VERIFIED"),
        "accessibility apply refused named");
  {
    acc::AccessibilityPanel bad = panel;
    bad.applied = true;
    check(contains(acc::validate_panel(bad),
                   "AccessibilityAppliedInDataLayer"),
          "applied true refused named");
    bad = panel;
    bad.bindings.push_back(binding("crouch", "space",
                                   acc::BindingContext::Gameplay));
    check(contains(acc::validate_panel(bad),
                   "AccessibilityBindingKeyConflict") &&
              contains(acc::validate_panel(bad), "key=space"),
          "same-context key conflict refused named");
    bad = panel;
    bad.bindings.push_back(binding("screenshot", "space",
                                   acc::BindingContext::Global));
    check(contains(acc::validate_panel(bad),
                   "AccessibilityBindingKeyConflict"),
          "global key conflict refused named");
    bad = panel;
    acc::InputBinding entry = binding(
        "map", "m", acc::BindingContext::Gameplay);
    entry.secondary_key = "f9";
    bad.bindings.push_back(entry);
    check(contains(acc::validate_panel(bad),
                   "AccessibilityBindingKeyConflict") &&
              contains(acc::validate_panel(bad), "key=f9"),
          "secondary key conflict refused named");
    bad = panel;
    bad.bindings.push_back(binding("jump", "k",
                                   acc::BindingContext::Gameplay));
    check(contains(acc::validate_panel(bad),
                   "AccessibilityBindingDuplicate"),
          "duplicate action context refused named");
    bad = panel;
    bad.bindings.push_back(
        binding("jump", "k", acc::BindingContext::Menu));
    check(acc::validate_panel(bad).empty(),
          "same action in another context valid");
  }
}

void test_accessibility_transactions_serialize() {
  acc::AccessibilityPanel panel = accessibility_panel();
  acc::AccessibilitySettings s = panel.settings;
  s.color_vision_mode = acc::ColorVisionMode::Protanopia;
  s.color_vision_strength = 0.8f;
  s.ui_text_scale = 1.25f;
  check(acc::set_settings(&panel, s).empty() &&
            panel.settings.ui_text_scale == 1.25f,
        "set_settings accepted");
  const acc::AccessibilityPanel before = panel;
  acc::AccessibilitySettings bad_s = s;
  bad_s.reduce_motion = true;
  check(contains(acc::set_settings(&panel, bad_s),
                 "AccessibilityReduceMotionIntensityTooHigh") &&
            panel == before,
        "refused set_settings leaves panel untouched");
  check(contains(acc::add_binding(
                     &panel, binding("crouch", "space",
                                     acc::BindingContext::Gameplay)),
                 "AccessibilityBindingKeyConflict") &&
            panel == before,
        "conflicting add_binding refused untouched");
  check(acc::add_binding(&panel,
                         binding("crouch", "ctrl_left",
                                 acc::BindingContext::Gameplay))
            .empty(),
        "add_binding accepted");
  acc::InputBinding remapped =
      binding("crouch", "c", acc::BindingContext::Gameplay);
  check(acc::update_binding(&panel, remapped).empty() &&
            panel.find_binding("crouch",
                               acc::BindingContext::Gameplay)
                    ->primary_key == "c",
        "update_binding remaps key");
  remapped.primary_key = "space";
  check(contains(acc::update_binding(&panel, remapped),
                 "AccessibilityBindingKeyConflict") &&
            panel.find_binding("crouch",
                               acc::BindingContext::Gameplay)
                    ->primary_key == "c",
        "conflicting update_binding refused untouched");
  check(contains(acc::update_binding(
                     &panel, binding("ghost", "g",
                                     acc::BindingContext::Menu)),
                 "AccessibilityBindingUnknown"),
        "update unknown binding refused named");
  check(contains(acc::remove_binding(&panel, "ghost",
                                     acc::BindingContext::Menu),
                 "AccessibilityBindingUnknown"),
        "remove unknown binding refused named");
  check(acc::remove_binding(&panel, "crouch",
                            acc::BindingContext::Gameplay)
            .empty(),
        "remove binding accepted");

  const acc::SerializeResult text = acc::serialize_panel(panel);
  check(text.ok() && !text.applied &&
            contains(text.text, "accessibility69-panel v1\n") &&
            contains(text.text, "applied=false\n") &&
            contains(text.text, "color_vision_mode=protanopia"),
        "accessibility serialize header and mode");
  acc::AccessibilityPanel restored;
  check(acc::deserialize_panel(text.text, &restored).empty() &&
            restored == panel,
        "accessibility round-trip exact");
  check(acc::serialize_panel(restored).text == text.text,
        "accessibility serialize deterministic");
  {
    acc::AccessibilityPanel target = panel;
    check(contains(acc::deserialize_panel(
                       replaced(text.text, "applied=false",
                                "applied=true"),
                       &target),
                   "applied_not_false") &&
              target == panel,
          "accessibility deserialize applied named untouched");
    check(contains(acc::deserialize_panel(
                       replaced(text.text,
                                "color_vision_mode=protanopia",
                                "color_vision_mode=sepia"),
                       &target),
                   "settings_line") &&
              target == panel,
          "accessibility deserialize bad mode named");
    check(contains(acc::deserialize_panel(
                       replaced(text.text, "primary_key=p",
                                "primary_key=space"),
                       &target),
                   "AccessibilityBindingKeyConflict") &&
              target == panel,
          "accessibility deserialize conflict named untouched");
    check(contains(acc::deserialize_panel(text.text + "extra\n",
                                          &target),
                   "trailing_lines") &&
              target == panel,
          "accessibility deserialize trailing named untouched");
  }
  const acc::SerializeResult empty_text =
      acc::serialize_panel(acc::AccessibilityPanel{});
  acc::AccessibilityPanel empty_restored = panel;
  check(empty_text.ok() &&
            acc::deserialize_panel(empty_text.text,
                                   &empty_restored)
                .empty() &&
            empty_restored == acc::AccessibilityPanel{},
        "empty accessibility panel round-trip");
  {
    acc::AccessibilityPanel bad = panel;
    bad.settings.ui_text_scale = 99.0f;
    const acc::SerializeResult refused =
        acc::serialize_panel(bad);
    check(!refused.ok() && refused.text.empty() &&
              !refused.applied,
          "accessibility serialize refused on invalid panel");
  }
}

}  // namespace

int main() {
  test_text_field_validation();
  test_text_panel_validation();
  test_text_transactions_serialize();
  test_achievement_field_validation();
  test_achievement_transactions_serialize();
  test_accessibility_field_validation();
  test_accessibility_panel_validation();
  test_accessibility_transactions_serialize();
  std::printf("editor69 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
