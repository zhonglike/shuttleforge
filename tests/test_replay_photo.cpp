// Replay + photo-mode data layer tests (2026-12-25).
// Deterministic toy sim only; no real game recorded, no
// RHI/GPU photo path, real GPU NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstring>
#include <vector>

#include "weftforge/framework/photo_mode.h"
#include "weftforge/framework/replay.h"

using namespace wf;

namespace {

// Toy deterministic sim: planar position/velocity + jump
// height. Input: move Analog2D (2 comps), look Analog2D
// (2 comps), jump + interact digital bits 0/1.
struct Sim {
  float x = 0, z = 0, vx = 0, vz = 0, h = 0, vh = 0, yaw = 0;
  std::uint64_t tick = 0;
  void step(const replay::InputFrame& f) {
    const float mx = replay::dequantize_axis(f.analog[0]);
    const float mz = replay::dequantize_axis(f.analog[1]);
    const float look = replay::dequantize_axis(f.analog[2]);
    yaw += look * 0.02f;
    vx += mx * 0.05f;
    vz += mz * 0.05f;
    vx *= 0.98f;
    vz *= 0.98f;
    x += vx;
    z += vz;
    if ((f.digital & 1u) && h == 0.0f) vh = 0.30f;
    if (h > 0.0f || vh > 0.0f) {
      h += vh;
      vh -= 0.02f;
      if (h <= 0.0f) { h = 0.0f; vh = 0.0f; }
    }
    ++tick;
  }
  std::vector<std::uint8_t> blob() const {
    std::vector<std::uint8_t> b(sizeof(float) * 7 + sizeof(std::uint64_t));
    float vals[7] = {x, z, vx, vz, h, vh, yaw};
    std::memcpy(b.data(), vals, sizeof(vals));
    std::memcpy(b.data() + sizeof(vals), &tick, sizeof(tick));
    return b;
  }
  void restore(const std::vector<std::uint8_t>& b) {
    float vals[7];
    std::memcpy(vals, b.data(), sizeof(vals));
    x = vals[0]; z = vals[1]; vx = vals[2]; vz = vals[3];
    h = vals[4]; vh = vals[5]; yaw = vals[6];
    std::memcpy(&tick, b.data() + sizeof(vals), sizeof(tick));
  }
  std::uint64_t hash() const {
    const auto b = blob();
    std::uint64_t hsh = 1469598103934665603ull;
    for (std::uint8_t byte : b) {
      hsh ^= byte;
      hsh *= 1099511628211ull;
    }
    return hsh;
  }
};

std::vector<replay::Channel> channels() {
  return {{"move", replay::ChannelKind::Analog2D},
          {"look", replay::ChannelKind::Analog2D},
          {"jump", replay::ChannelKind::Digital},
          {"interact", replay::ChannelKind::Digital}};
}

replay::InputFrame scripted(std::uint64_t t) {
  replay::InputFrame f;
  f.analog.assign(4, 0);
  if (t < 300) {  // constant run -> RLE
    f.analog[0] = replay::quantize_axis(0.5f);
    f.analog[1] = replay::quantize_axis(-0.25f);
  } else if (t < 600) {  // varying -> deltas
    f.analog[0] = replay::quantize_axis(
        std::sin(static_cast<float>(t) * 0.05f));
    f.analog[1] = replay::quantize_axis(
        std::cos(static_cast<float>(t) * 0.03f) * 0.5f);
    f.analog[2] = replay::quantize_axis(0.1f);
    if (t % 90 == 0) f.digital |= 1u;  // jump pulses
  } else {  // idle, one interact press
    if (t == 700) f.digital |= 2u;
  }
  return f;
}

struct Recorded {
  std::vector<std::uint8_t> bytes;
  std::vector<std::uint64_t> direct_hash_at;  // per tick, after step
  Sim final_sim;
};

Recorded record_run(std::uint64_t ticks = 900) {
  replay::Recorder rec(channels(), "0.6.0", 42, 60, 300);
  Sim sim;
  Recorded out;
  for (std::uint64_t t = 0; t < ticks; ++t) {
    const auto frame = scripted(t);
    const bool due = (t % 300) == 0;
    // Keyframe state = state BEFORE stepping tick t.
    const auto blob = sim.blob();
    REQUIRE(rec.record(frame, due ? &blob : nullptr, sim.hash()) ==
            replay::ReplayError::Ok);
    sim.step(frame);
    out.direct_hash_at.push_back(sim.hash());
  }
  REQUIRE(rec.finalize(out.bytes) == replay::ReplayError::Ok);
  out.final_sim = sim;
  return out;
}

bool same_bytes(const std::vector<std::uint8_t>& a,
                const std::vector<std::uint8_t>& b) {
  return a == b;
}

double mean_luma(const render::SoftImage& img) {
  double s = 0;
  for (std::size_t i = 0; i + 2 < img.rgb.size(); i += 3)
    s += 0.2126 * img.rgb[i] + 0.7152 * img.rgb[i + 1] +
         0.0722 * img.rgb[i + 2];
  return s / (img.rgb.size() / 3);
}

render::SoftImage flat_image(int w, int h, std::uint8_t r, std::uint8_t g,
                             std::uint8_t b) {
  render::SoftImage img;
  img.width = w;
  img.height = h;
  img.rgb.resize(static_cast<std::size_t>(w) * h * 3);
  for (std::size_t i = 0; i + 2 < img.rgb.size(); i += 3) {
    img.rgb[i] = r; img.rgb[i + 1] = g; img.rgb[i + 2] = b;
  }
  return img;
}

}  // namespace

TEST_CASE("replay record parse seek resim matches direct run",
          "[replay]") {
  const Recorded rec = record_run();
  replay::ReplayData data;
  REQUIRE(replay::parse_replay(rec.bytes, data) ==
          replay::ReplayError::Ok);
  REQUIRE(data.header.engine_version == "0.6.0");
  REQUIRE(data.header.seed == 42);
  REQUIRE(data.header.total_ticks == 900);
  REQUIRE(data.keyframes.size() == 3);
  REQUIRE(data.frames.size() == 900);
  for (std::uint64_t t = 0; t < 900; ++t)
    REQUIRE(data.frames[t] == scripted(t));

  // Seek to several targets: restore keyframe, resimulate
  // inputs, land on the direct-run hash (state before tick
  // target == hash after stepping target-1; target 0 is
  // the initial state).
  replay::Player player(data);
  for (std::uint64_t target : {0ull, 1ull, 299ull, 300ull, 451ull,
                               899ull, 900ull}) {
    const auto seek = player.seek(target);
    REQUIRE(seek.error == replay::ReplayError::Ok);
    REQUIRE(seek.keyframe != nullptr);
    REQUIRE(seek.resim_from == seek.keyframe->tick);
    REQUIRE(seek.resim_to == target);
    Sim sim;
    sim.restore(seek.keyframe->state);
    REQUIRE(sim.hash() == seek.keyframe->state_hash);
    REQUIRE_FALSE(player.check_state_hash(seek.keyframe->tick,
                                         sim.hash()));
    for (std::uint64_t t = seek.resim_from; t < seek.resim_to; ++t)
      sim.step(data.frames[t]);
    if (target == 0) {
      Sim fresh;
      REQUIRE(sim.hash() == fresh.hash());
    } else {
      REQUIRE(sim.hash() == rec.direct_hash_at[target - 1]);
    }
  }
  REQUIRE(player.seek(901).error == replay::ReplayError::SeekOutOfRange);
}

TEST_CASE("replay playback speed pause step and divergence",
          "[replay]") {
  const Recorded rec = record_run();
  replay::ReplayData data;
  REQUIRE(replay::parse_replay(rec.bytes, data) ==
          replay::ReplayError::Ok);
  replay::Player player(data);
  // 0.5s at 60tps, speed 1 -> 30 ticks.
  auto range = player.advance(0.5);
  REQUIRE(range.first == 0);
  REQUIRE(range.second == 30);
  player.set_paused(true);
  range = player.advance(1.0);
  REQUIRE(range.first == range.second);
  player.set_paused(false);
  REQUIRE(player.set_speed(2.0) == replay::ReplayError::Ok);
  range = player.advance(0.5);  // 60 ticks at 2x
  REQUIRE(range.second - range.first == 60);
  REQUIRE(player.set_speed(-1.0) == replay::ReplayError::InvalidConfig);
  REQUIRE(player.set_speed(100.0) == replay::ReplayError::InvalidConfig);
  // Single stepping returns frames in order.
  const std::uint64_t at = player.tick();
  const auto frame = player.step_frame();
  REQUIRE(frame.has_value());
  REQUIRE(*frame == data.frames[at]);
  // Divergence is named by tick with expected vs actual.
  const auto div = player.check_state_hash(300, 0xdeadbeefull);
  REQUIRE(div.has_value());
  REQUIRE(div->tick == 300);
  REQUIRE(div->expected_hash == data.keyframes[1].state_hash);
  REQUIRE(div->actual_hash == 0xdeadbeefull);
  // Non-keyframe ticks carry no recorded hash: no verdict.
  REQUIRE_FALSE(player.check_state_hash(301, 0xdeadbeefull));
}

TEST_CASE("replay envelope tamper and recorder named rejects",
          "[replay]") {
  const Recorded rec = record_run();
  replay::ReplayData data;
  {  // flipped payload byte -> CRC
    auto bad = rec.bytes;
    bad[bad.size() / 2] ^= 0x01;
    REQUIRE(replay::parse_replay(bad, data) ==
            replay::ReplayError::CrcMismatch);
  }
  {  // bad magic
    auto bad = rec.bytes;
    bad[0] = 'X';
    REQUIRE(replay::parse_replay(bad, data) ==
            replay::ReplayError::BadMagic);
  }
  {  // truncated below minimum envelope size
    std::vector<std::uint8_t> bad(rec.bytes.begin(),
                                  rec.bytes.begin() + 10);
    REQUIRE(replay::parse_replay(bad, data) ==
            replay::ReplayError::Truncated);
    // A longer truncation is indistinguishable from
    // tampering without a length field: CRC catches it.
    std::vector<std::uint8_t> cut(rec.bytes.begin(),
                                  rec.bytes.begin() + 200);
    REQUIRE(replay::parse_replay(cut, data) ==
            replay::ReplayError::CrcMismatch);
  }
  {  // future format version with repaired CRC
    auto bad = rec.bytes;
    bad[6] = 99;
    bad[7] = 0;
    // Recompute CRC32 the same way the format defines it.
    std::uint32_t crc = 0xffffffffu;
    for (std::size_t i = 0; i + 4 < bad.size(); ++i) {
      crc ^= bad[i];
      for (int k = 0; k < 8; ++k)
        crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    crc ^= 0xffffffffu;
    for (int i = 0; i < 4; ++i)
      bad[bad.size() - 4 + i] = (crc >> (i * 8)) & 0xff;
    REQUIRE(replay::parse_replay(bad, data) ==
            replay::ReplayError::UnsupportedVersion);
  }
  // Recorder contract violations.
  replay::Recorder r(channels(), "0.6.0", 1, 60, 300);
  replay::InputFrame f;
  f.analog.assign(4, 0);
  REQUIRE(r.record(f, nullptr, 0) ==
          replay::ReplayError::MissingKeyframeState);
  const std::vector<std::uint8_t> blob = {1, 2, 3};
  REQUIRE(r.record(f, &blob, 7) == replay::ReplayError::Ok);
  REQUIRE(r.record(f, &blob, 7) ==
          replay::ReplayError::UnexpectedKeyframeState);
  replay::InputFrame wrong;
  wrong.analog.assign(2, 0);
  REQUIRE(r.record(wrong, nullptr, 0) ==
          replay::ReplayError::FrameShapeMismatch);
  replay::Recorder empty(channels(), "0.6.0", 1, 60, 300);
  std::vector<std::uint8_t> out;
  REQUIRE(empty.finalize(out) == replay::ReplayError::EmptyReplay);
  // Quantizer clamps, never wraps.
  REQUIRE(replay::quantize_axis(2.0f) == 32767);
  REQUIRE(replay::quantize_axis(-2.0f) == -32767);
  REQUIRE(replay::quantize_axis(0.0f) == 0);
}

TEST_CASE("replay delta RLE encoding is compact for steady input",
          "[replay]") {
  const Recorded rec = record_run();
  // Raw would be 900 * (8 digital + 4*2 analog) = 14400
  // bytes of frames alone; delta+RLE + header + 3 small
  // keyframes must land far below half of that.
  INFO("encoded bytes=" << rec.bytes.size());
  REQUIRE(rec.bytes.size() < 4000);
}

TEST_CASE("photo camera fov forward coc and validation", "[photo]") {
  photo::PhotoCamera cam;
  REQUIRE(cam.validate() == photo::PhotoError::Ok);
  // 35mm full-frame: horizontal ~54.4 deg.
  REQUIRE(std::abs(cam.horizontal_fov_deg() - 54.43f) < 0.1f);
  REQUIRE(cam.vertical_fov_deg() < cam.horizontal_fov_deg());
  photo::PhotoCamera wide = cam;
  wide.focal_mm = 16.0f;
  REQUIRE(wide.horizontal_fov_deg() > cam.horizontal_fov_deg());
  photo::PhotoCamera tele = cam;
  tele.focal_mm = 135.0f;
  REQUIRE(tele.horizontal_fov_deg() < cam.horizontal_fov_deg());

  cam.yaw_deg = 90.0f;
  const Vec3 fwd = cam.forward();
  REQUIRE(std::abs(fwd.x - 1.0f) < 1e-5f);
  REQUIRE(std::abs(fwd.z) < 1e-5f);
  cam.yaw_deg = 0.0f;
  cam.pitch_deg = 90.0f - 1.0f;
  REQUIRE(cam.forward().y > 0.99f);
  cam.pitch_deg = 0.0f;

  // CoC: zero at focus, grows away, wider aperture blurs more.
  REQUIRE(cam.circle_of_confusion_mm(cam.focus_distance_m) == 0.0f);
  const float near_coc = cam.circle_of_confusion_mm(2.0f);
  const float far_coc = cam.circle_of_confusion_mm(100.0f);
  REQUIRE(near_coc > 0.0f);
  REQUIRE(far_coc > 0.0f);
  photo::PhotoCamera open = cam;
  open.aperture_f = 1.4f;
  REQUIRE(open.circle_of_confusion_mm(2.0f) > near_coc);

  photo::PhotoCamera bad = cam;
  bad.focal_mm = 8.0f;
  REQUIRE(bad.validate() == photo::PhotoError::FocalOutOfRange);
  bad = cam; bad.aperture_f = 0.9f;
  REQUIRE(bad.validate() == photo::PhotoError::ApertureOutOfRange);
  bad = cam; bad.pitch_deg = 95.0f;
  REQUIRE(bad.validate() == photo::PhotoError::AngleOutOfRange);
  bad = cam; bad.exposure_comp_ev = 4.0f;
  REQUIRE(bad.validate() == photo::PhotoError::ExposureOutOfRange);

  const auto guides = photo::guides_for(cam);
  REQUIRE(guides.level);
  REQUIRE(std::abs(guides.thirds_x[0] - 1.0f / 3.0f) < 1e-6f);
  photo::PhotoCamera tilted = cam;
  tilted.roll_deg = 3.0f;
  REQUIRE_FALSE(photo::guides_for(tilted).level);
  REQUIRE(photo::guides_for(tilted).horizon_tilt_deg == 3.0f);
}

TEST_CASE("photo filter chain application semantics", "[photo]") {
  const auto base = flat_image(64, 48, 120, 90, 70);
  {  // identity leaves bytes untouched
    auto img = base;
    REQUIRE(photo::apply_filter(img, photo::preset_original()) ==
            photo::PhotoError::Ok);
    REQUIRE(same_bytes(img.rgb, base.rgb));
  }
  {  // +1 EV brightens, -1 EV darkens
    auto bright = base, dark = base;
    photo::FilterChain up; up.exposure_ev = 1.0f;
    photo::FilterChain down; down.exposure_ev = -1.0f;
    REQUIRE(photo::apply_filter(bright, up) == photo::PhotoError::Ok);
    REQUIRE(photo::apply_filter(dark, down) == photo::PhotoError::Ok);
    REQUIRE(mean_luma(bright) > mean_luma(base));
    REQUIRE(mean_luma(dark) < mean_luma(base));
  }
  {  // saturation 0 -> exact grey
    auto img = base;
    photo::FilterChain f; f.saturation = 0.0f;
    REQUIRE(photo::apply_filter(img, f) == photo::PhotoError::Ok);
    for (std::size_t i = 0; i + 2 < img.rgb.size(); i += 3) {
      REQUIRE(img.rgb[i] == img.rgb[i + 1]);
      REQUIRE(img.rgb[i + 1] == img.rgb[i + 2]);
    }
  }
  {  // warm temperature raises R-B separation, cool lowers it
    auto warm = flat_image(8, 8, 128, 128, 128);
    auto cool = warm;
    photo::FilterChain wf; wf.temperature_k = 3500.0f;
    photo::FilterChain cf; cf.temperature_k = 9500.0f;
    REQUIRE(photo::apply_filter(warm, wf) == photo::PhotoError::Ok);
    REQUIRE(photo::apply_filter(cool, cf) == photo::PhotoError::Ok);
    REQUIRE(warm.rgb[0] > warm.rgb[2]);
    REQUIRE(cool.rgb[0] < cool.rgb[2]);
  }
  {  // vignette: corner darkens, centre ~unchanged
    auto img = flat_image(65, 49, 160, 160, 160);
    photo::FilterChain f; f.vignette = 1.0f;
    REQUIRE(photo::apply_filter(img, f) == photo::PhotoError::Ok);
    const std::size_t centre = (24 * 65 + 32) * 3;
    REQUIRE(img.rgb[centre] >= 158);
    REQUIRE(img.rgb[0] < 100);
  }
  {  // grain deterministic per seed, changes pixels
    auto a = base, b = base;
    const auto film = photo::preset_film();
    REQUIRE(photo::apply_filter(a, film) == photo::PhotoError::Ok);
    REQUIRE(photo::apply_filter(b, film) == photo::PhotoError::Ok);
    REQUIRE(same_bytes(a.rgb, b.rgb));
    REQUIRE_FALSE(same_bytes(a.rgb, base.rgb));
  }
  {  // invalid chain rejected, image untouched
    auto img = base;
    photo::FilterChain f; f.saturation = 3.0f;
    REQUIRE(photo::apply_filter(img, f) ==
            photo::PhotoError::FilterOutOfRange);
    REQUIRE(same_bytes(img.rgb, base.rgb));
  }
}

TEST_CASE("photo metadata manifest fields and mode state", "[photo]") {
  photo::PhotoModeState state;
  REQUIRE_FALSE(state.active);
  REQUIRE(state.hide_ui);
  photo::PhotoMetadata meta;
  meta.captured_at = "2026-12-25T18:42:00+08:00";
  meta.game_day = 3;
  meta.game_hour = 18.7f;
  meta.position = {19.0f, 2.3f, 7.5f};
  meta.weather = "clear";
  meta.engine_version = "0.6.0";
  meta.filter_name = "warm_sun";
  meta.camera.focal_mm = 35.0f;
  const auto fields = meta.manifest_fields();
  REQUIRE(fields.at("photo_game_day") == "3");
  REQUIRE(fields.at("photo_weather") == "clear");
  REQUIRE(fields.at("photo_filter") == "warm_sun");
  REQUIRE(fields.at("photo_engine_version") == "0.6.0");
  REQUIRE(fields.at("photo_position") == "19.000,2.300,7.500");
  REQUIRE(fields.count("photo_focal_mm") == 1);
  REQUIRE(fields.count("photo_shutter_s") == 1);
  // Manifest's own fields are not duplicated here.
  REQUIRE(fields.count("sha256") == 0);
  REQUIRE(fields.count("index") == 0);
}

TEST_CASE("photo filters on saltflat software render", "[photo]") {
  std::vector<render::SoftTriangle> tris;
  std::vector<render::SoftMaterial> mats;
  REQUIRE(render::build_saltflat_reference_scene(tris, mats));
  const auto env = render::soft_environment_at(18.7f);
  render::SoftCamera cam;
  const auto original =
      render::render_software(tris, mats, cam, env, 160, 90, 128);
  auto warm = original;
  REQUIRE(photo::apply_filter(warm, photo::preset_warm_sun()) ==
          photo::PhotoError::Ok);
  auto film_a = original, film_b = original;
  REQUIRE(photo::apply_filter(film_a, photo::preset_film()) ==
          photo::PhotoError::Ok);
  REQUIRE(photo::apply_filter(film_b, photo::preset_film()) ==
          photo::PhotoError::Ok);
  REQUIRE_FALSE(same_bytes(warm.rgb, original.rgb));
  REQUIRE(same_bytes(film_a.rgb, film_b.rgb));  // seeded grain deterministic
  REQUIRE_FALSE(same_bytes(film_a.rgb, original.rgb));
  // Warm preset lifts red relative to blue vs original.
  auto rb = [](const render::SoftImage& img) {
    double r = 0, b = 0;
    for (std::size_t i = 0; i + 2 < img.rgb.size(); i += 3) {
      r += img.rgb[i];
      b += img.rgb[i + 2];
    }
    return r - b;
  };
  REQUIRE(rb(warm) > rb(original));
}
