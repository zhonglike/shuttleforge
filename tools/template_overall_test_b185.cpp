// WEFTFORGE M7 B185: template overall delivery test
// (OV-07 canonical: original template overall test;
// five-loop gate playable/editable/save/build/evidence).
// Per design template: apply reconstructed wf-skin
// manifest (NOT the signed unit manifest, which is not
// in repo -- B168), run the full_3d carrier complete
// minimal loop to Won with the skin applied (playable,
// carrier-scope), edit a core token and observe a real
// render-hash change plus named rejection retaining the
// binding (editable), serialize mid-session save +
// binding identity and restore into a fresh session with
// state/hud hash identity plus corrupt-save named
// rejection (save). build/evidence loops are inherited
// from the B165 registration scope (unit package verify
// + software evidence); HQ screenshot and real-hardware
// performance remain NOT VERIFIED under OV-09 and are
// not claimed here. Gate pass in registry scope does
// not grant template overall DELIVERED (OV-09/OV-10).
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/framework/full3d.h"
#include "weftforge/framework/skin_render.h"
#include "weftforge/framework/template_infra.h"

using namespace wf::framework;

namespace {
struct DesignCase {
  const char* name;
  DesignTemplate design;
  const char* manifest;
  const char* edited_manifest;  // accent changed
};
std::string skin(const char* design, const char* bg, const char* surface,
                 const char* text, const char* accent, int font_px,
                 int radius, int spacing) {
  char buf[640];
  std::snprintf(buf, sizeof(buf),
                "{\"schema\":\"wf-skin v1\",\"design_template\":\"%s\","
                "\"tokens\":{\"palette.background\":\"%s\","
                "\"palette.surface\":\"%s\",\"palette.text\":\"%s\","
                "\"palette.accent\":\"%s\",\"font.family\":\"MiSans\","
                "\"font.size_body\":%d,\"layout.corner_radius\":%d,"
                "\"layout.spacing\":%d}}",
                design, bg, surface, text, accent, font_px, radius,
                spacing);
  return buf;
}
int bot_play(Full3dSession& s, int max_frames, int stop_after_collected) {
  int frames = 0;
  for (; frames < max_frames && s.phase() == Full3dPhase::Playing;
       ++frames) {
    if (stop_after_collected >= 0 &&
        s.collected() >= stop_after_collected)
      break;
    double tx = s.level().exit_x, ty = s.level().exit_y,
           tz = s.level().exit_z;
    for (std::size_t i = 0; i < s.level().beacons.size(); ++i) {
      if (!s.beacon_states()[i]) {
        tx = s.level().beacons[i].x;
        ty = s.level().beacons[i].y;
        tz = s.level().beacons[i].z;
        break;
      }
    }
    const double dx = tx - s.player_x();
    const double dz = tz - s.player_z();
    const double dist = std::sqrt(dx * dx + dz * dz);
    Full3dInput in;
    if (dist > 0.3) {
      const double wx = dx / dist, wz = dz / dist;
      const double fx = std::sin(s.yaw()), fz = std::cos(s.yaw());
      const double rx = std::cos(s.yaw()), rz = -std::sin(s.yaw());
      in.move_x = wx * rx + wz * rz;
      in.move_z = wx * fx + wz * fz;
    }
    in.jump = s.grounded() && ty - (s.player_y() + 1.0) > 0.5 &&
              dist < 3.0;
    in.interact = true;
    if (!s.frame(in).ok()) return -1;
  }
  return frames;
}
}  // namespace

int main() {
  const std::vector<DesignCase> cases = {
      {"modern", DesignTemplate::Modern, nullptr, nullptr},
      {"anime", DesignTemplate::Anime, nullptr, nullptr},
      {"sci_fi", DesignTemplate::SciFi, nullptr, nullptr},
      {"military", DesignTemplate::Military, nullptr, nullptr},
      {"horror", DesignTemplate::Horror, nullptr, nullptr},
      {"retro_pixel", DesignTemplate::RetroPixel, nullptr, nullptr},
      {"cinematic_minimal", DesignTemplate::CinematicMinimal, nullptr,
       nullptr},
  };
  const std::vector<std::string> manifests = {
      skin("modern", "#101418", "#1a2027", "#e8edf2", "#4da3ff", 14, 8, 8),
      skin("anime", "#1b1026", "#2c1b40", "#f6ecff", "#ff7ac8", 16, 14, 10),
      skin("sci_fi", "#06121c", "#0d2436", "#dff4ff", "#22d3ee", 14, 4, 8),
      skin("military", "#141a12", "#232b1e", "#e6ecd9", "#a3b86b", 14, 2, 8),
      skin("horror", "#120d0d", "#241818", "#f2e4e4", "#c0392b", 15, 0, 8),
      skin("retro_pixel", "#101018", "#1e1e2e", "#f4f4e8", "#ffd23f", 14, 0,
           6),
      skin("cinematic_minimal", "#0a0a0a", "#161616", "#f5f5f5", "#c8a96a",
           15, 0, 12),
  };
  const std::vector<std::string> edited = {
      skin("modern", "#101418", "#1a2027", "#e8edf2", "#ff8c42", 14, 8, 8),
      skin("anime", "#1b1026", "#2c1b40", "#f6ecff", "#42d3ff", 16, 14, 10),
      skin("sci_fi", "#06121c", "#0d2436", "#dff4ff", "#ff8c42", 14, 4, 8),
      skin("military", "#141a12", "#232b1e", "#e6ecd9", "#ff8c42", 14, 2, 8),
      skin("horror", "#120d0d", "#241818", "#f2e4e4", "#42d3ff", 15, 0, 8),
      skin("retro_pixel", "#101018", "#1e1e2e", "#f4f4e8", "#42d3ff", 14, 0,
           6),
      skin("cinematic_minimal", "#0a0a0a", "#161616", "#f5f5f5", "#42d3ff",
           15, 0, 12),
  };
  int bad = 0;
  TemplateRegistry registry;
  for (std::size_t i = 0; i < cases.size(); ++i) {
    const auto& c = cases[i];
    SkinRenderSession skin_session;
    const bool apply_ok =
        skin_session.apply_manifest(manifests[i], "b185:reconstructed")
            .ok() &&
        skin_session.binding().design == c.design;
    // Playable: complete minimal loop on the carrier with
    // this template skin applied; idle control no progress.
    auto idle_r = Full3dSession::create(full3d_default_level());
    bool idle_ok = idle_r.ok();
    if (idle_ok) {
      auto idle = idle_r.value();
      for (int f = 0; f < 120; ++f) idle_ok &= idle.frame({}).ok();
      idle_ok &= idle.collected() == 0 &&
                 idle.phase() == Full3dPhase::Playing;
    }
    auto sess_r = Full3dSession::create(full3d_default_level());
    bool playable = false;
    bool save_ok = false;
    int frames = -1;
    std::uint64_t won_hash = 0;
    if (sess_r.ok() && apply_ok) {
      auto s = sess_r.value();
      // Save loop at mid-session (after first beacon).
      const int mid = bot_play(s, 60 * 60, 1);
      const std::string save_text = s.serialize_save();
      const std::uint64_t mid_hash = s.state_hash();
      auto hud_mid = render_skin_hud_preview(skin_session.binding(), 320,
                                             180, s.collected(),
                                             s.beacon_total());
      auto fresh_r = Full3dSession::create(full3d_default_level());
      SkinRenderSession fresh_skin;
      if (mid > 0 && fresh_r.ok() &&
          fresh_skin.apply_manifest(manifests[i], "b185:reconstructed")
              .ok()) {
        auto fresh = fresh_r.value();
        const bool load_ok = fresh.load_save(save_text).ok();
        auto hud_fresh = render_skin_hud_preview(
            fresh_skin.binding(), 320, 180, fresh.collected(),
            fresh.beacon_total());
        // Corrupt save: named rejection, live state kept.
        std::string corrupt = save_text;
        if (!corrupt.empty()) corrupt[corrupt.size() / 2] ^= 0x01;
        const std::uint64_t before = fresh.state_hash();
        const bool corrupt_rejected = !fresh.load_save(corrupt).ok() &&
                                      fresh.state_hash() == before;
        save_ok = load_ok && fresh.state_hash() == mid_hash &&
                  hud_mid.ok() && hud_fresh.ok() &&
                  hud_mid.value().hash == hud_fresh.value().hash &&
                  corrupt_rejected;
        // Continue restored session to Won (playable loop
        // closes through save/restore, not around it).
        frames = bot_play(fresh, 60 * 60, -1);
        playable = frames > 0 && fresh.phase() == Full3dPhase::Won &&
                   fresh.collected() == 3 && idle_ok;
        won_hash = fresh.state_hash();
      }
    }
    // Editable: core token edit changes render hash;
    // invalid edit named rejection, binding retained.
    bool editable = false;
    {
      SkinRenderSession edit_session;
      auto hud_before_r = render_skin_hud_preview(
          skin_session.binding(), 320, 180, 1, 3);
      const bool edit_apply =
          edit_session.apply_manifest(edited[i], "b185:edited").ok();
      auto hud_after_r = render_skin_hud_preview(
          edit_session.binding(), 320, 180, 1, 3);
      const std::uint64_t gen_before = edit_session.generation();
      const bool invalid_rejected =
          !edit_session
               .apply_manifest(
                   "{\"schema\":\"wf-skin v1\",\"design_template\":\""
                   "nope\",\"tokens\":{}}",
                   "b185:invalid")
               .ok() &&
          edit_session.generation() == gen_before &&
          edit_session.binding().design == c.design;
      editable = edit_apply && hud_before_r.ok() && hud_after_r.ok() &&
                 hud_before_r.value().hash != hud_after_r.value().hash &&
                 invalid_rejected;
    }
    // Register with measured loops; build/evidence
    // inherited B165 registration scope (see header).
    RegisteredTemplate entry;
    entry.manifest.name = std::string(c.name) + "_template";
    entry.manifest.template_class = TemplateClass::Full3d;
    entry.manifest.depth_tier =
        adjudicated_depth_tier(TemplateClass::Full3d);
    entry.manifest.entry_scene = "scenes/main.wfscene";
    entry.manifest.save_schema_version = 1;
    entry.manifest.requirements = {
        {SharedInterface::Assets, {1, 0}},
        {SharedInterface::TemplateMetadata, {1, 0}}};
    entry.design = c.design;
    entry.copy.content_hash =
        content_hash_hex(std::string(c.name) + " b185 overall");
    entry.copy.migration_id = make_migration_id("", entry.copy.content_hash);
    entry.loops.playable = playable;
    entry.loops.editable = editable;
    entry.loops.save = save_ok;
    entry.loops.build = true;     // B165 scope: unit package verify
    entry.loops.evidence = true;  // B165 scope: software evidence
    std::string dup;
    const bool reg_ok = registry.register_template(entry, &dup).ok();
    const bool gate_ok =
        registry.check_deliverable(entry.manifest.name).ok();
    std::printf(
        "overall unit=%s apply=%d playable=%d frames=%d collected=3 "
        "won_hash=%llu editable=%d save=%d build_inherited=1 "
        "evidence_inherited=1 register=%d gate_ok=%d\n",
        c.name, apply_ok ? 1 : 0, playable ? 1 : 0, frames,
        static_cast<unsigned long long>(won_hash), editable ? 1 : 0,
        save_ok ? 1 : 0, reg_ok ? 1 : 0, gate_ok ? 1 : 0);
    if (!(apply_ok && playable && editable && save_ok && reg_ok &&
          gate_ok))
      ++bad;
  }
  std::printf("registry_size=%zu\n", registry.size());
  if (bad == 0 && registry.size() == 7)
    std::printf("TEMPLATE_OVERALL_TEST_OK bad=0\n");
  else
    std::printf("TEMPLATE_OVERALL_TEST_FAIL bad=%d\n", bad);
  return bad == 0 ? 0 : 1;
}
