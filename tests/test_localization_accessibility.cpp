// Localization + accessibility tests (2026-12-25).
// Software model only; font rendering / on-screen presentation
// NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>

#include "weftforge/framework/localization_accessibility.h"

using namespace wf::l10n;

namespace {
bool near(float a, float b, float eps = 1e-5f) {
  return std::fabs(a - b) <= eps;
}
StringTable sample() {
  StringTable t;
  t.add("en", "menu.play", "Play");
  t.add("en", "hud.wood", "Wood: {0}");
  t.add("zh", "menu.play", "开始");
  t.add("zh-CN", "hud.wood", "木材：{0}");
  t.add_plural("en", "item.count",
               {{"one", "{0} item"}, {"other", "{0} items"}});
  t.add_plural("zh", "item.count", {{"other", "{0} 个物品"}});
  return t;
}
}  // namespace

TEST_CASE("fallback chain zh-CN -> zh -> en -> key + missing report",
          "[l10n]") {
  REQUIRE(fallback_chain("zh-CN").size() == 3);
  REQUIRE(fallback_chain("en-US").size() == 2);
  REQUIRE(fallback_chain("en").size() == 1);
  StringTable t = sample();
  REQUIRE(t.get("zh-CN", "hud.wood") == "木材：{0}");   // exact
  REQUIRE(t.get("zh-CN", "menu.play") == "开始");        // via zh
  REQUIRE(t.get("fr-FR", "menu.play") == "Play");        // via en
  REQUIRE(t.get("zh-CN", "no.such.key") == "no.such.key");  // raw key
  REQUIRE(t.missing_report().count("zh-CN:no.such.key") == 1);
  REQUIRE(t.add("en", "menu.play", "Again") == L10nError::DuplicateEntry);
  REQUIRE(t.add("", "k", "v") == L10nError::InvalidLocale);
  // Untranslated: zh lacks hud.wood (only zh-CN has it) + plurals.
  auto un = t.untranslated("zh");
  bool has_wood = false;
  for (const auto& k : un)
    if (k == "hud.wood") has_wood = true;
  REQUIRE(has_wood);
}

TEST_CASE("plural rules zh single form, en one/other", "[l10n]") {
  REQUIRE(plural_category("zh-CN", 1) == "other");
  REQUIRE(plural_category("en", 1) == "one");
  REQUIRE(plural_category("en", 0) == "other");
  REQUIRE(plural_category("en", 5) == "other");
  StringTable t = sample();
  REQUIRE(t.get_plural("en", "item.count", 1) == "{0} item");
  REQUIRE(t.get_plural("en", "item.count", 3) == "{0} items");
  REQUIRE(t.get_plural("zh-CN", "item.count", 1) == "{0} 个物品");
  REQUIRE(t.add_plural("en", "bad", {{"one", "x"}}) ==
          L10nError::InvalidValue);  // missing mandatory other
}

TEST_CASE("format placeholders validated", "[l10n]") {
  auto [ok, e1] = StringTable::format("Wood: {0} / {1}", {"3", "10"});
  REQUIRE(e1 == L10nError::None);
  REQUIRE((ok.has_value() && *ok == "Wood: 3 / 10"));
  auto [few, e2] = StringTable::format("{0} {1}", {"only"});
  REQUIRE(e2 == L10nError::PlaceholderMismatch);
  REQUIRE(!few.has_value());
  auto [gap, e3] = StringTable::format("{1} only", {"a", "b"});
  REQUIRE(e3 == L10nError::PlaceholderMismatch);  // non-contiguous
  REQUIRE(!gap.has_value());
  auto [extra, e4] = StringTable::format("plain", {"unused"});
  REQUIRE(e4 == L10nError::PlaceholderMismatch);
  // Cross-locale placeholder consistency.
  StringTable t = sample();
  REQUIRE(t.placeholder_violations().empty());
  t.add("zh", "hud.wood", "木材");  // dropped {0}
  auto bad = t.placeholder_violations();
  REQUIRE(bad.size() == 1);
  REQUIRE(bad[0] == "zh:hud.wood");
}

TEST_CASE("font fallback chain owner standard", "[l10n]") {
  FontFallbackChain chain;
  REQUIRE(chain.validate() == L10nError::None);
  REQUIRE(chain.families[0] == "MiSans");
  REQUIRE(chain.families[1] == "小米兰亭");
  REQUIRE(chain.css_value().find("MiSans") != std::string::npos);
  FontFallbackChain dup;
  dup.families = {"MiSans", "MiSans"};
  REQUIRE(dup.validate() == L10nError::InvalidValue);
  FontFallbackChain empty;
  empty.families.clear();
  REQUIRE(empty.validate() == L10nError::InvalidValue);
}

TEST_CASE("accessibility settings validate serialize round trip",
          "[a11y]") {
  AccessibilitySettings s;
  REQUIRE(s.validate().empty());
  s.subtitles = true;
  s.subtitle_scale = 1.4f;
  s.colorblind = ColorblindMode::Deuteranopia;
  s.screen_shake_scale = 0.0f;
  s.reduce_flashing = true;
  s.one_hand = OneHandPreset::LeftHand;
  s.hold_to_toggle = {"crouch", "aim"};
  s.invert_look_y = true;
  std::string text = s.serialize();
  auto [back, bad] = AccessibilitySettings::deserialize(text);
  REQUIRE(bad.empty());
  REQUIRE(back.has_value());
  REQUIRE(back->serialize() == text);
  REQUIRE(back->colorblind == ColorblindMode::Deuteranopia);
  REQUIRE(back->hold_to_toggle.size() == 2);
  // Out-of-range value rejected with field name.
  auto [b1, f1] =
      AccessibilitySettings::deserialize("subtitle_scale=9.0\n");
  REQUIRE(!b1.has_value());
  REQUIRE(f1 == "subtitle_scale");
  // Unknown key named, not silently ignored.
  auto [b2, f2] = AccessibilitySettings::deserialize("subtitel_scale=1.2\n");
  REQUIRE(!b2.has_value());
  REQUIRE(f2 == "subtitel_scale");
  auto [b3, f3] = AccessibilitySettings::deserialize("colorblind=purple\n");
  REQUIRE(!b3.has_value());
  REQUIRE(f3 == "colorblind");
  AccessibilitySettings dup;
  dup.hold_to_toggle = {"crouch", "crouch"};
  REQUIRE(dup.validate() == "hold_to_toggle");
  // One-hand presets are data for ActionMap rebinding.
  REQUIRE(AccessibilitySettings::one_hand_bindings(OneHandPreset::LeftHand)
              .count("move") == 1);
  REQUIRE(AccessibilitySettings::one_hand_bindings(OneHandPreset::Off)
              .empty());
}

TEST_CASE("colorblind matrices identity blend rows sum to one", "[a11y]") {
  auto id = colorblind_matrix(ColorblindMode::None, 1.0f);
  REQUIRE(near(id[0], 1.0f));
  REQUIRE(near(id[1], 0.0f));
  auto zero = colorblind_matrix(ColorblindMode::Protanopia, 0.0f);
  REQUIRE(near(zero[0], 1.0f));  // strength 0 = identity
  for (auto mode : {ColorblindMode::Protanopia,
                    ColorblindMode::Deuteranopia,
                    ColorblindMode::Tritanopia}) {
    auto m = colorblind_matrix(mode, 1.0f);
    for (int row = 0; row < 3; ++row) {
      float sum = m[row * 3] + m[row * 3 + 1] + m[row * 3 + 2];
      REQUIRE(near(sum, 1.0f, 1e-4f));  // gray stays gray
    }
  }
  auto half = colorblind_matrix(ColorblindMode::Deuteranopia, 0.5f);
  REQUIRE((half[0] > 0.625f && half[0] < 1.0f));
}
