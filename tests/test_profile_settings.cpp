// Achievements / stats / profile + settings tests
// (2026-12-25): session vs lifetime stats, milestones,
// jump-flag anti-cheat sanity, monotonic restore,
// achievement condition trees exactly-once unlock,
// profile envelope round-trip, typed settings validation,
// observer order, graphics presets, v1->v2 migration,
// byte-stable serialization, accessibility apply.
// Data layer only; no platform SDK, real GPU NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>
#include <vector>

#include "weftforge/framework/profile_settings.h"

using namespace wf::profile;

namespace {
StatTracker make_stats() {
  StatTracker s;
  REQUIRE(s.register_stat({"fish_caught", StatKind::Counter,
                           "stats.fish_caught", 50.0,
                           {1.0, 10.0, 100.0}}) ==
          ProfileError::None);
  REQUIRE(s.register_stat({"blocks_placed", StatKind::Counter,
                           "stats.blocks_placed", 0.0, {}}) ==
          ProfileError::None);
  REQUIRE(s.register_stat({"walk_distance_m", StatKind::Counter,
                           "stats.walk_distance_m", 0.0, {}}) ==
          ProfileError::None);
  REQUIRE(s.register_stat({"play_seconds", StatKind::Duration,
                           "stats.play_seconds", 0.0, {3600.0}}) ==
          ProfileError::None);
  REQUIRE(s.register_stat({"longest_cast_m", StatKind::Maximum,
                           "stats.longest_cast_m", 30.0, {20.0}}) ==
          ProfileError::None);
  return s;
}

AchievementSystem make_achievements() {
  AchievementSystem a;
  AchievementDef first;
  first.id = "first_fish";
  first.name_key = "ach.first_fish.name";
  first.desc_key = "ach.first_fish.desc";
  first.icon_placeholder = "icon: small fish on teal";
  first.condition =
      AchievementCondition::stat_at_least("fish_caught", 1.0);
  first.platform_ids = {{"steam", "ACH_FIRST_FISH"}};
  REQUIRE(a.register_achievement(first) == ProfileError::None);

  AchievementDef angler;
  angler.id = "angler";
  angler.name_key = "ach.angler.name";
  angler.desc_key = "ach.angler.desc";
  angler.condition = AchievementCondition::all({
      AchievementCondition::stat_at_least("fish_caught", 100.0),
      AchievementCondition::stat_at_least("longest_cast_m", 20.0),
  });
  REQUIRE(a.register_achievement(angler) == ProfileError::None);

  AchievementDef night;
  night.id = "first_night";
  night.name_key = "ach.first_night.name";
  night.desc_key = "ach.first_night.desc";
  night.hidden = true;
  night.condition = AchievementCondition::any({
      AchievementCondition::event_once("first_night_survived"),
      AchievementCondition::stat_at_least("play_seconds", 86400.0),
  });
  REQUIRE(a.register_achievement(night) == ProfileError::None);
  return a;
}
}  // namespace

TEST_CASE("stats session lifetime milestones maximum",
          "[profile][stats]") {
  StatTracker s = make_stats();
  auto r = s.add("fish_caught", 1.0, 100);
  REQUIRE(r.ok());
  REQUIRE(r.milestones_crossed == std::vector<double>{1.0});
  r = s.add("fish_caught", 9.0, 101);
  REQUIRE(r.milestones_crossed == std::vector<double>{10.0});
  REQUIRE(s.value("fish_caught", StatScope::Session) == 10.0);
  REQUIRE(s.value("fish_caught", StatScope::Lifetime) == 10.0);
  s.reset_session();
  REQUIRE(s.value("fish_caught", StatScope::Session) == 0.0);
  REQUIRE(s.value("fish_caught", StatScope::Lifetime) == 10.0);
  r = s.add("fish_caught", 5.0, 200);
  REQUIRE(r.milestones_crossed.empty());  // 10 already crossed
  REQUIRE(s.value("fish_caught", StatScope::Session) == 5.0);
  REQUIRE(s.value("fish_caught", StatScope::Lifetime) == 15.0);

  REQUIRE(s.add("play_seconds", 3600.0).milestones_crossed ==
          std::vector<double>{3600.0});
  REQUIRE(s.add("walk_distance_m", 123.5).ok());

  // Maximum: lower observations change nothing, no error.
  REQUIRE(s.observe_max("longest_cast_m", 12.5).ok());
  REQUIRE(s.observe_max("longest_cast_m", 8.0).ok());
  REQUIRE(s.value("longest_cast_m", StatScope::Lifetime) == 12.5);
  r = s.observe_max("longest_cast_m", 25.0);
  REQUIRE(r.milestones_crossed == std::vector<double>{20.0});
  s.reset_session();
  REQUIRE(s.value("longest_cast_m", StatScope::Session) == 0.0);
  REQUIRE(s.value("longest_cast_m", StatScope::Lifetime) == 25.0);

  // Kind mismatches and unknown ids are named.
  REQUIRE(s.add("longest_cast_m", 1.0).error ==
          ProfileError::TypeMismatch);
  REQUIRE(s.observe_max("fish_caught", 1.0).error ==
          ProfileError::TypeMismatch);
  REQUIRE(s.add("nope", 1.0).error == ProfileError::UnknownStat);
  REQUIRE_FALSE(s.value("nope", StatScope::Lifetime).has_value());
  // Duplicate / invalid definitions.
  REQUIRE(s.register_stat({"fish_caught", StatKind::Counter, "",
                           0.0, {}}) ==
          ProfileError::DuplicateStat);
  REQUIRE(s.register_stat({"bad_ms", StatKind::Counter, "", 0.0,
                           {10.0, 5.0}}) ==
          ProfileError::InvalidDefinition);
}

TEST_CASE("stats jump flag negative nonfinite not applied",
          "[profile][stats]") {
  StatTracker s = make_stats();
  REQUIRE(s.add("fish_caught", 3.0).ok());
  auto r = s.add("fish_caught", 10000.0, 555);
  REQUIRE(r.error == ProfileError::JumpTooLarge);
  REQUIRE(s.value("fish_caught", StatScope::Lifetime) == 3.0);
  REQUIRE(s.flags().size() == 1);
  REQUIRE(s.flags()[0].stat_id == "fish_caught");
  REQUIRE(s.flags()[0].attempted == 10000.0);
  REQUIRE(s.flags()[0].limit == 50.0);
  REQUIRE(s.flags()[0].timestamp == 555);
  // Exactly at the limit is plausible and applies.
  REQUIRE(s.add("fish_caught", 50.0).ok());
  REQUIRE(s.value("fish_caught", StatScope::Lifetime) == 53.0);

  REQUIRE(s.add("fish_caught", -1.0).error ==
          ProfileError::NegativeDelta);
  REQUIRE(s.add("fish_caught", NAN).error ==
          ProfileError::NonFiniteValue);
  REQUIRE(s.value("fish_caught", StatScope::Lifetime) == 53.0);

  // Maximum rise beyond the jump limit is flagged too.
  REQUIRE(s.observe_max("longest_cast_m", 10.0).ok());
  r = s.observe_max("longest_cast_m", 500.0, 777);
  REQUIRE(r.error == ProfileError::JumpTooLarge);
  REQUIRE(s.value("longest_cast_m", StatScope::Lifetime) == 10.0);
  REQUIRE(s.flags().size() == 2);
}

TEST_CASE("stats save monotonic restore unknown preserved",
          "[profile][stats]") {
  StatTracker s = make_stats();
  REQUIRE(s.add("fish_caught", 42.0).ok());
  wf::world::SaveValue doc = s.to_save();

  StatTracker fresh = make_stats();
  REQUIRE(fresh.from_save(doc) == ProfileError::None);
  REQUIRE(fresh.value("fish_caught", StatScope::Lifetime) ==
          42.0);
  REQUIRE(fresh.value("fish_caught", StatScope::Session) == 0.0);

  // Restoring an older (smaller) lifetime over a larger one
  // is a named monotonic decrease; nothing changes.
  StatTracker older = make_stats();
  REQUIRE(older.add("fish_caught", 1.0).ok());
  REQUIRE(s.from_save(older.to_save()) ==
          ProfileError::MonotonicDecrease);
  REQUIRE(s.value("fish_caught", StatScope::Lifetime) == 42.0);

  // Unknown stat from a newer build survives round-trip.
  wf::world::SaveObject lifetime;
  lifetime["fish_caught"] = 7.0;
  lifetime["dragons_petted"] = 3.0;
  wf::world::SaveObject root;
  root["lifetime"] = wf::world::SaveValue(lifetime);
  StatTracker t = make_stats();
  REQUIRE(t.from_save(wf::world::SaveValue(root)) ==
          ProfileError::None);
  wf::world::SaveValue back = t.to_save();
  const wf::world::SaveValue* unk = back.find("unknown");
  REQUIRE(unk != nullptr);
  REQUIRE(unk->find("dragons_petted") != nullptr);

  // Negative stored value rejects the whole document.
  wf::world::SaveObject bad_lt;
  bad_lt["fish_caught"] = -5.0;
  bad_lt["blocks_placed"] = 100.0;
  wf::world::SaveObject bad_root;
  bad_root["lifetime"] = wf::world::SaveValue(bad_lt);
  REQUIRE(t.from_save(wf::world::SaveValue(bad_root)) ==
          ProfileError::BadSaveData);
  REQUIRE(t.value("blocks_placed", StatScope::Lifetime) == 0.0);
}

TEST_CASE("achievement threshold unlock exactly once progress",
          "[profile][achievements]") {
  StatTracker s = make_stats();
  AchievementSystem a = make_achievements();
  REQUIRE(a.progress("first_fish", s) == 0.0);
  REQUIRE(a.evaluate(s, 1000).empty());
  REQUIRE(s.add("fish_caught", 1.0).ok());
  auto fresh = a.evaluate(s, 1001);
  REQUIRE(fresh.size() == 1);
  REQUIRE(fresh[0].achievement_id == "first_fish");
  REQUIRE(fresh[0].timestamp == 1001);
  REQUIRE(a.is_unlocked("first_fish"));
  REQUIRE(a.unlocked_at("first_fish") == 1001);
  REQUIRE(a.progress("first_fish", s) == 1.0);
  // Exactly once: re-evaluation never re-fires.
  REQUIRE(a.evaluate(s, 1002).empty());
  REQUIRE(s.add("fish_caught", 5.0).ok());
  REQUIRE(a.evaluate(s, 1003).empty());
  auto drained = a.drain_unlock_events();
  REQUIRE(drained.size() == 1);
  REQUIRE(a.drain_unlock_events().empty());
  REQUIRE(a.platform_id("first_fish", "steam") ==
          std::optional<std::string>("ACH_FIRST_FISH"));
  REQUIRE_FALSE(a.platform_id("first_fish", "epic").has_value());
  REQUIRE_FALSE(a.progress("nope", s).has_value());
}

TEST_CASE("achievement AND OR event hidden progress",
          "[profile][achievements]") {
  StatTracker s = make_stats();
  AchievementSystem a = make_achievements();
  // Hidden: keys concealed until unlock.
  REQUIRE_FALSE(a.keys_visible("first_night"));
  REQUIRE(a.keys_visible("angler"));

  // AND progress is the bottleneck (min).
  REQUIRE(s.add("fish_caught", 50.0).ok());
  REQUIRE(s.observe_max("longest_cast_m", 10.0).ok());
  REQUIRE(a.progress("angler", s) == 0.5);
  REQUIRE(s.add("fish_caught", 50.0).ok());
  REQUIRE(a.progress("angler", s) == 0.5);  // cast still short
  REQUIRE(a.evaluate(s, 2000).size() == 1);  // first_fish only
  REQUIRE_FALSE(a.is_unlocked("angler"));
  REQUIRE(s.observe_max("longest_cast_m", 20.0).ok());
  auto fresh = a.evaluate(s, 2001);
  REQUIRE(fresh.size() == 1);
  REQUIRE(fresh[0].achievement_id == "angler");

  // OR: one-shot event unlocks without the stat path.
  REQUIRE(a.progress("first_night", s) == 0.0);
  fresh = a.notify_event("first_night_survived", s, 3000);
  REQUIRE(fresh.size() == 1);
  REQUIRE(fresh[0].achievement_id == "first_night");
  REQUIRE(a.keys_visible("first_night"));
  REQUIRE(a.notify_event("first_night_survived", s, 3001)
              .empty());

  // Invalid definitions named.
  AchievementDef bad;
  bad.id = "bad";
  bad.name_key = "ach.bad.name";
  bad.condition =
      AchievementCondition::stat_at_least("fish_caught", 0.0);
  REQUIRE(a.register_achievement(bad) ==
          ProfileError::InvalidDefinition);
  AchievementDef dup;
  dup.id = "angler";
  dup.name_key = "ach.angler.name";
  dup.condition = AchievementCondition::event_once("x");
  REQUIRE(a.register_achievement(dup) ==
          ProfileError::DuplicateAchievement);
}

TEST_CASE("profile pack unpack roundtrip tamper unknown",
          "[profile]") {
  PlayerProfile p;
  p.profile_id = "player-1";
  p.display_name = "zhonglike";
  p.created_at = 1700000000;
  p.last_played_at = 1700100000;
  p.stats = make_stats();
  p.achievements = make_achievements();
  REQUIRE(p.stats.add("fish_caught", 12.0).ok());
  REQUIRE(p.achievements.evaluate(p.stats, 1700100000).size() ==
          1);
  const std::string bytes = p.pack();

  PlayerProfile q;
  q.stats = make_stats();
  q.achievements = make_achievements();
  REQUIRE(q.unpack(bytes) == ProfileError::None);
  REQUIRE(q.profile_id == "player-1");
  REQUIRE(q.display_name == "zhonglike");
  REQUIRE(q.stats.value("fish_caught", StatScope::Lifetime) ==
          12.0);
  REQUIRE(q.achievements.is_unlocked("first_fish"));
  REQUIRE(q.pack() == bytes);  // byte-stable round-trip

  // Tampered envelope rejected, profile untouched.
  std::string bad = bytes;
  bad[bad.size() - 1] = static_cast<char>(bad.back() ^ 0x01);
  PlayerProfile r;
  r.profile_id = "keep-me";
  r.stats = make_stats();
  r.achievements = make_achievements();
  REQUIRE(r.unpack(bad) == ProfileError::BadSaveData);
  REQUIRE(r.profile_id == "keep-me");
}

TEST_CASE("settings typed validation snap keybind",
          "[profile][settings]") {
  SettingsSystem st;
  st.register_default_settings();
  REQUIRE(st.get_choice("graphics.quality_preset") ==
          std::optional<std::string>("medium"));
  REQUIRE(st.is_default("audio.master_volume"));
  REQUIRE(st.ids_in_category(SettingCategory::Graphics).size() ==
          6);
  REQUIRE(st.ids_in_category(SettingCategory::Accessibility)
              .size() == 4);

  // Slider: in-range snaps to step grid, out-of-range named.
  REQUIRE(st.set("audio.master_volume", SettingValue(0.437)) ==
          ProfileError::None);
  REQUIRE(st.get_slider("audio.master_volume") ==
          std::optional<double>(0.44));
  REQUIRE(st.set("audio.master_volume", SettingValue(1.5)) ==
          ProfileError::OutOfRange);
  REQUIRE(st.get_slider("audio.master_volume") ==
          std::optional<double>(0.44));  // unchanged
  REQUIRE(st.set("audio.master_volume", SettingValue(true)) ==
          ProfileError::TypeMismatch);
  REQUIRE(st.set("audio.master_volume", SettingValue(NAN)) ==
          ProfileError::NonFiniteValue);
  REQUIRE(st.set("no.such", SettingValue(1.0)) ==
          ProfileError::UnknownSetting);

  // Choice / toggle validation.
  REQUIRE(st.set("gameplay.difficulty", SettingValue("hard")) ==
          ProfileError::None);
  REQUIRE(st.set("gameplay.difficulty", SettingValue("nightmare")) ==
          ProfileError::InvalidOption);
  REQUIRE(st.get_choice("gameplay.difficulty") ==
          std::optional<std::string>("hard"));
  REQUIRE(st.set("audio.muted", SettingValue(1.0)) ==
          ProfileError::TypeMismatch);

  // Keybind <-> input Binding.
  auto binding = st.keybind_binding("controls.bind_jump");
  REQUIRE(binding.has_value());
  REQUIRE(binding->source == wf::input::SourceKind::Keyboard);
  REQUIRE(binding->control == "Space");
  wf::input::Binding pad;
  pad.source = wf::input::SourceKind::Gamepad;
  pad.control = "pad_a";
  REQUIRE(st.set_keybind("controls.bind_jump", pad) ==
          ProfileError::None);
  REQUIRE(st.get_choice("controls.bind_jump") ==
          std::optional<std::string>("gamepad:pad_a"));
  REQUIRE(st.set("controls.bind_jump",
                 SettingValue("banana:Space")) ==
          ProfileError::InvalidKeybind);
  REQUIRE(st.set("controls.bind_jump", SettingValue("keyboard:")) ==
          ProfileError::InvalidKeybind);
  REQUIRE(st.set("controls.bind_jump",
                 SettingValue("keyboard:A:B")) ==
          ProfileError::InvalidKeybind);

  // Duplicate registration named.
  SettingDef dup;
  dup.id = "audio.muted";
  dup.type = SettingType::Toggle;
  dup.default_value = SettingValue(false);
  REQUIRE(st.register_setting(dup) ==
          ProfileError::DuplicateSetting);
}

TEST_CASE("settings observers order reset defaults",
          "[profile][settings]") {
  SettingsSystem st;
  st.register_default_settings();
  std::vector<std::string> log;
  auto tok_a = st.add_observer(
      [&](const std::string& id, const SettingValue&,
          const SettingValue&) { log.push_back("A:" + id); });
  st.add_observer([&](const std::string& id, const SettingValue&,
                      const SettingValue&) {
    log.push_back("B:" + id);
  });
  REQUIRE(st.set("audio.muted", SettingValue(true)) ==
          ProfileError::None);
  REQUIRE(log == std::vector<std::string>{"A:audio.muted",
                                          "B:audio.muted"});
  // No change -> no notification.
  REQUIRE(st.set("audio.muted", SettingValue(true)) ==
          ProfileError::None);
  REQUIRE(log.size() == 2);
  // Unsubscribed observer stops receiving.
  REQUIRE(st.remove_observer(tok_a));
  REQUIRE_FALSE(st.remove_observer(tok_a));
  REQUIRE(st.set("audio.muted", SettingValue(false)) ==
          ProfileError::None);
  REQUIRE(log.size() == 3);
  REQUIRE(log.back() == "B:audio.muted");

  // Reset one category: sorted id order, only changed entries.
  log.clear();
  REQUIRE(st.set("audio.master_volume", SettingValue(0.1)) ==
          ProfileError::None);
  REQUIRE(st.set("gameplay.show_hud", SettingValue(false)) ==
          ProfileError::None);
  log.clear();
  st.reset_defaults(SettingCategory::Audio);
  REQUIRE(log ==
          std::vector<std::string>{"B:audio.master_volume"});
  REQUIRE(st.is_default("audio.master_volume"));
  REQUIRE(st.get_toggle("gameplay.show_hud") ==
          std::optional<bool>(false));  // other category kept
  st.reset_defaults();
  REQUIRE(st.is_default("gameplay.show_hud"));
}

TEST_CASE("settings graphics presets and custom preset",
          "[profile][settings]") {
  SettingsSystem st;
  st.register_default_settings();
  REQUIRE(st.apply_graphics_preset("low") == ProfileError::None);
  const auto& low = wf::render::quality_preset_low();
  REQUIRE(st.get_choice("graphics.quality_preset") ==
          std::optional<std::string>("low"));
  REQUIRE(st.get_slider("graphics.shadow_cascades") ==
          std::optional<double>(low.shadow_cascades));
  REQUIRE(st.get_choice("graphics.shadow_resolution") ==
          std::optional<std::string>(
              std::to_string(low.shadow_resolution)));
  REQUIRE(st.get_slider("graphics.drs_min_scale") ==
          std::optional<double>(0.5));
  REQUIRE(st.apply_graphics_preset("high") == ProfileError::None);
  const auto& high = wf::render::quality_preset_high();
  REQUIRE(st.get_slider("graphics.shadow_cascades") ==
          std::optional<double>(high.shadow_cascades));
  REQUIRE(st.get_choice("graphics.target_fps") ==
          std::optional<std::string>("60"));
  REQUIRE(st.apply_graphics_preset("ultra") ==
          ProfileError::UnknownPreset);
  REQUIRE(st.get_choice("graphics.quality_preset") ==
          std::optional<std::string>("high"));  // unchanged

  // Custom preset: registration validates, apply notifies
  // in sorted id order.
  REQUIRE(st.register_preset(
              "quiet_night",
              {{"audio.music_volume", SettingValue(0.2)},
               {"audio.master_volume", SettingValue(0.3)}}) ==
          ProfileError::None);
  REQUIRE(st.register_preset(
              "broken", {{"audio.master_volume",
                          SettingValue(9.0)}}) ==
          ProfileError::OutOfRange);
  REQUIRE_FALSE(st.has_preset("broken"));
  std::vector<std::string> order;
  st.add_observer([&](const std::string& id, const SettingValue&,
                      const SettingValue&) {
    order.push_back(id);
  });
  REQUIRE(st.apply_preset("quiet_night") == ProfileError::None);
  REQUIRE(order == std::vector<std::string>{
                       "audio.master_volume",
                       "audio.music_volume"});
  REQUIRE(st.apply_preset("nope") == ProfileError::UnknownPreset);
}

TEST_CASE("settings migration v1 byte stable unknown a11y",
          "[profile][settings]") {
  SettingsSystem st;
  st.register_default_settings();
  // v1 document with renamed, removed and unknown keys.
  wf::world::SaveObject values;
  values["gfx_quality"] = "high";
  values["volume"] = 0.25;
  values["mouse_sens"] = 1.5;
  values["legacy_fullscreen_exclusive"] = true;
  values["future_haptics_strength"] = 0.7;
  values["gameplay.difficulty"] = "story";
  wf::world::SaveObject doc;
  doc["version"] = std::int64_t{1};
  doc["values"] = wf::world::SaveValue(values);
  SettingsMigrationReport rep;
  REQUIRE(st.from_save(wf::world::SaveValue(doc), &rep) ==
          ProfileError::None);
  REQUIRE(st.get_choice("graphics.quality_preset") ==
          std::optional<std::string>("high"));
  REQUIRE(st.get_slider("audio.master_volume") ==
          std::optional<double>(0.25));
  REQUIRE(st.get_slider("controls.mouse_sensitivity") ==
          std::optional<double>(1.5));
  REQUIRE(st.get_choice("gameplay.difficulty") ==
          std::optional<std::string>("story"));
  REQUIRE(rep.renamed.size() == 3);
  REQUIRE(rep.dropped ==
          std::vector<std::string>{"legacy_fullscreen_exclusive"});
  REQUIRE(rep.preserved_unknown ==
          std::vector<std::string>{"future_haptics_strength"});

  // Byte-stable pack/unpack, unknown key preserved.
  const std::string bytes = st.pack();
  SettingsSystem st2;
  st2.register_default_settings();
  REQUIRE(st2.unpack(bytes) == ProfileError::None);
  REQUIRE(st2.pack() == bytes);
  REQUIRE(st2.get_slider("audio.master_volume") ==
          std::optional<double>(0.25));

  // One bad known entry rejects the whole document.
  wf::world::SaveObject bad_values;
  bad_values["audio.master_volume"] = 5.0;
  bad_values["audio.music_volume"] = 0.1;
  wf::world::SaveObject bad_doc;
  bad_doc["version"] =
      static_cast<std::int64_t>(SettingsSystem::kSettingsVersion);
  bad_doc["values"] = wf::world::SaveValue(bad_values);
  REQUIRE(st2.from_save(wf::world::SaveValue(bad_doc)) ==
          ProfileError::OutOfRange);
  REQUIRE(st2.get_slider("audio.music_volume") ==
          std::optional<double>(0.7));  // untouched

  // Future version named.
  wf::world::SaveObject future;
  future["version"] = std::int64_t{99};
  future["values"] =
      wf::world::SaveValue(wf::world::SaveObject{});
  REQUIRE(st2.from_save(wf::world::SaveValue(future)) ==
          ProfileError::UnsupportedVersion);

  // Accessibility apply into the l10n struct.
  REQUIRE(st.set("accessibility.subtitle_scale",
                 SettingValue(1.4)) == ProfileError::None);
  REQUIRE(st.set("accessibility.reduce_flashing",
                 SettingValue(true)) == ProfileError::None);
  wf::l10n::AccessibilitySettings a11y;
  REQUIRE(st.apply_to_accessibility(a11y).empty());
  REQUIRE(a11y.subtitle_scale == 1.4f);
  REQUIRE(a11y.reduce_flashing);
  a11y.screen_shake_scale = 0.25f;
  REQUIRE(st.load_from_accessibility(a11y) ==
          ProfileError::None);
  REQUIRE(st.get_slider("accessibility.screen_shake_scale") ==
          std::optional<double>(0.25));
}
