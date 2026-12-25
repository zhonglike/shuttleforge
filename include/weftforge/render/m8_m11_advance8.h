// Shuttleforge M10+/M11+ advance, eighth cut (2026-12-25
// late, based on advance7). M8 v6 sky/cloud look and the
// M9 real-capture-frame chain live in the generator /
// preset v4 / tools (see report section 8); this header
// carries the data-layer pieces:
//
//  M10+: Sequencer playback clock driving the advance7
//      dissolve blend execution. The clock owns play /
//      pause / seek / rate / loop-or-clamp end policy and
//      maps wall-clock dt to a frame index; sampling a
//      frame blends the shot streams at that frame's
//      evaluated weight. A scripted op sequence (advance,
//      pause, seek, rate change) hashes deterministically
//      over (frame, weight, pixels), so pause truly
//      freezes, seek lands exactly, and rate scales the
//      frame advance -- all asserted in tests. No audio
//      clock, no vsync, no GPU presentation (NOT_VERIFIED
//      beyond this data layer).
//  M11+: ice material editor data layer over the
//      advance7 IceMaterialParams: named parameter fields
//      (range / step / unit) for a future panel, set with
//      named rejection (unknown field, out of range,
//      non-finite -- never silent clamp), undo/redo
//      stacks, and text serialization round-trip. Every
//      accepted edit rebuilds the material-graph binding
//      so the graph absorption term tracks the edit.
//      No GUI panel, no RHI (NOT_VERIFIED).
//      Plus the Diamond Beach formal-asset requirement
//      list as data: every asset the anchor needs, with
//      spec (format / poly budget / texture budget /
//      LODs) and a licence route (download CC0/CC-BY with
//      attribution, commission, or owner-supplied).
//      Nothing here is an asset; formal_assets stays 0
//      and every entry is status REQUIRED_NOT_PRESENT
//      until a real file passes the asset pipeline gate.
//
// CPU software layer only. Real GPU NOT_VERIFIED;
// carrier 0/4, template 0/7, READY NONE, M7 gate
// untouched (canonical excepted; memory gate closed).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance7.h"

namespace wf::milestone {

// ============================ M10+ ==========================
// Playback clock over a dissolve document. Frame states
// are evaluated once (evaluate_dissolve_document); the
// clock then only moves a fractional frame position, so
// sampling is O(1) state + one blend.
enum class ClockEndPolicy { Clamp, Loop };

struct ClockSample {
  std::string error;
  int frame = 0;
  double t_s = 0.0;
  std::string shot_a;
  std::string shot_b;
  float weight_b = 0.0f;
  bool dissolving = false;
  std::vector<std::string> events;
  RgbFrame pixels;
  std::uint64_t pixel_hash = 0;
  bool ok() const { return error.empty(); }
};

class SequencerClock {
 public:
  SequencerClock() = default;
  SequencerClock(const DissolveDocument& doc, double fps,
                 int frame_count, const std::string& initial_shot,
                 std::vector<ShotFrameStream> streams,
                 ClockEndPolicy end = ClockEndPolicy::Clamp)
      : fps_(fps),
        frame_count_(frame_count),
        streams_(std::move(streams)),
        end_(end) {
    if (!(fps > 0.0) || !std::isfinite(fps)) {
      error_ = "CLOCK_FPS_INVALID";
      return;
    }
    if (frame_count <= 0) {
      error_ = "CLOCK_FRAME_COUNT_INVALID";
      return;
    }
    DissolvePlayback pb =
        evaluate_dissolve_document(doc, fps, frame_count,
                                   initial_shot);
    if (!pb.ok()) {
      error_ = pb.error;
      return;
    }
    states_ = std::move(pb.frames);
  }

  bool ok() const { return error_.empty(); }
  const std::string& error() const { return error_; }
  bool playing() const { return playing_; }
  double rate() const { return rate_; }
  double position_frames() const { return pos_; }
  int frame_count() const { return frame_count_; }
  double fps() const { return fps_; }
  bool ended() const {
    return end_ == ClockEndPolicy::Clamp && frame_count_ > 0 &&
           pos_ >= static_cast<double>(frame_count_ - 1) &&
           !playing_;
  }
  int current_frame() const {
    if (frame_count_ <= 0) return 0;
    long f = static_cast<long>(std::floor(pos_));
    if (end_ == ClockEndPolicy::Loop) {
      f %= frame_count_;
      if (f < 0) f += frame_count_;
      return static_cast<int>(f);
    }
    return static_cast<int>(
        std::clamp<long>(f, 0, frame_count_ - 1));
  }

  std::string play() {
    if (!ok()) return error_;
    // Restart from the top when play is pressed at the
    // clamped end (standard transport behaviour, stated).
    if (end_ == ClockEndPolicy::Clamp && frame_count_ > 0 &&
        pos_ >= static_cast<double>(frame_count_ - 1))
      pos_ = 0.0;
    playing_ = true;
    return "";
  }
  std::string pause() {
    if (!ok()) return error_;
    playing_ = false;
    return "";
  }
  // Seek to an absolute frame (fractional allowed).
  // Out-of-range is a named refusal, never a silent clamp,
  // except Loop policy wraps by whole timelines.
  std::string seek_frames(double frame) {
    if (!ok()) return error_;
    if (!std::isfinite(frame)) return "CLOCK_SEEK_NON_FINITE";
    if (end_ == ClockEndPolicy::Loop) {
      double wrapped = std::fmod(frame, frame_count_);
      if (wrapped < 0.0) wrapped += frame_count_;
      pos_ = wrapped;
      return "";
    }
    if (frame < 0.0 ||
        frame > static_cast<double>(frame_count_ - 1))
      return "CLOCK_SEEK_OUT_OF_RANGE";
    pos_ = frame;
    return "";
  }
  std::string seek_seconds(double t_s) {
    if (!ok()) return error_;
    if (!std::isfinite(t_s)) return "CLOCK_SEEK_NON_FINITE";
    return seek_frames(t_s * fps_);
  }
  // Rate: 1 = realtime, 0.5 = half, 2 = double, negative
  // = reverse playback. Zero is pause's job (named).
  std::string set_rate(double rate) {
    if (!ok()) return error_;
    if (!std::isfinite(rate) || rate == 0.0 ||
        std::abs(rate) > 16.0)
      return "CLOCK_RATE_INVALID";
    rate_ = rate;
    return "";
  }
  // Advance by wall-clock seconds. Paused: position is
  // bit-identical afterwards (asserted). Returns the
  // frame now current, or -1 with error() set on misuse.
  int advance(double wall_dt_s) {
    if (!ok()) return -1;
    if (!std::isfinite(wall_dt_s) || wall_dt_s < 0.0) {
      error_ = "CLOCK_DT_INVALID";
      return -1;
    }
    if (!playing_) return current_frame();
    pos_ += wall_dt_s * rate_ * fps_;
    if (end_ == ClockEndPolicy::Loop) {
      double wrapped = std::fmod(pos_, frame_count_);
      if (wrapped < 0.0) wrapped += frame_count_;
      pos_ = wrapped;
    } else if (pos_ >= static_cast<double>(frame_count_ - 1)) {
      pos_ = static_cast<double>(frame_count_ - 1);
      playing_ = false;  // clamped end stops transport
    } else if (pos_ < 0.0) {
      pos_ = 0.0;
      playing_ = false;  // reverse into the start stops
    }
    return current_frame();
  }

  // Blend the shot streams at the current frame.
  ClockSample sample() const {
    ClockSample out;
    if (!ok()) {
      out.error = error_;
      return out;
    }
    const int f = current_frame();
    const DissolveFrameState& st =
        states_[static_cast<std::size_t>(f)];
    out.frame = f;
    out.t_s = st.t_s;
    out.shot_a = st.shot_a;
    out.shot_b = st.shot_b;
    out.weight_b = st.weight_b;
    out.dissolving = st.dissolving;
    out.events = st.events;
    auto find = [&](const std::string& shot)
        -> const ShotFrameStream* {
      for (const ShotFrameStream& s : streams_)
        if (s.shot == shot) return &s;
      return nullptr;
    };
    const ShotFrameStream* sa = find(st.shot_a);
    if (sa == nullptr) {
      out.error = "BLEND_SHOT_MISSING:" + st.shot_a;
      return out;
    }
    if (sa->frames.empty()) {
      out.error = "BLEND_SHOT_EMPTY:" + st.shot_a;
      return out;
    }
    const RgbFrame& fa =
        sa->frames[static_cast<std::size_t>(f) % sa->frames.size()];
    if (st.dissolving && st.weight_b > 0.0f) {
      const ShotFrameStream* sb = find(st.shot_b);
      if (sb == nullptr) {
        out.error = "BLEND_SHOT_MISSING:" + st.shot_b;
        return out;
      }
      if (sb->frames.empty()) {
        out.error = "BLEND_SHOT_EMPTY:" + st.shot_b;
        return out;
      }
      const RgbFrame& fb =
          sb->frames[static_cast<std::size_t>(f) % sb->frames.size()];
      BlendResult br = blend_frames_linear(fa, fb, st.weight_b);
      if (!br.ok()) {
        out.error = br.error;
        return out;
      }
      out.pixels = std::move(br.frame);
    } else {
      if (!fa.valid()) {
        out.error = "BLEND_FRAME_SIZE_INVALID";
        return out;
      }
      out.pixels = fa;
    }
    out.pixel_hash = rgb_frame_hash(out.pixels);
    return out;
  }

 private:
  double fps_ = 24.0;
  int frame_count_ = 0;
  std::vector<DissolveFrameState> states_;
  std::vector<ShotFrameStream> streams_;
  ClockEndPolicy end_ = ClockEndPolicy::Clamp;
  std::string error_;
  bool playing_ = false;
  double rate_ = 1.0;
  double pos_ = 0.0;  // fractional frame position
};

// One scripted transport op, for deterministic replay of
// an editing session (pause / seek / rate included).
struct ClockOp {
  enum class Kind { Play, Pause, Advance, SeekFrame, SetRate };
  Kind kind = Kind::Advance;
  double value = 0.0;  // dt s / frame / rate by kind
};
struct ClockReplayResult {
  std::string error;
  std::vector<int> frames;          // frame after each op
  std::vector<std::uint64_t> hashes;  // sample hash per op
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};
inline ClockReplayResult replay_clock_ops(
    SequencerClock clock, const std::vector<ClockOp>& ops) {
  ClockReplayResult out;
  if (!clock.ok()) {
    out.error = clock.error();
    return out;
  }
  std::uint64_t h = 1469598103934665603ull;
  for (const ClockOp& op : ops) {
    std::string err;
    switch (op.kind) {
      case ClockOp::Kind::Play: err = clock.play(); break;
      case ClockOp::Kind::Pause: err = clock.pause(); break;
      case ClockOp::Kind::Advance:
        if (clock.advance(op.value) < 0) err = clock.error();
        break;
      case ClockOp::Kind::SeekFrame:
        err = clock.seek_frames(op.value);
        break;
      case ClockOp::Kind::SetRate:
        err = clock.set_rate(op.value);
        break;
    }
    if (!err.empty()) {
      out.error = err;
      return out;
    }
    ClockSample s = clock.sample();
    if (!s.ok()) {
      out.error = s.error;
      return out;
    }
    out.frames.push_back(s.frame);
    out.hashes.push_back(s.pixel_hash);
    h ^= s.pixel_hash + 0x9e3779b97f4a7c15ull + (h << 6) +
         (h >> 2);
    h ^= static_cast<std::uint64_t>(s.frame) *
             0xbf58476d1ce4e5b9ull +
         static_cast<std::uint64_t>(
             std::llround(s.weight_b * 100000.0f));
  }
  out.hash = h;
  return out;
}

// ============================ M11+ ==========================
// Ice material editor data layer.
struct IceParamField {
  const char* name;
  float lo;
  float hi;
  float step;
  const char* unit;
};
inline const std::vector<IceParamField>& ice_param_fields() {
  static const std::vector<IceParamField> fields = {
      {"thickness_m", 0.0f, 3.0f, 0.01f, "m"},
      {"sigma_r", 0.0f, 8.0f, 0.01f, "1/m"},
      {"sigma_g", 0.0f, 8.0f, 0.01f, "1/m"},
      {"sigma_b", 0.0f, 8.0f, 0.01f, "1/m"},
      {"albedo_r", 0.0f, 1.0f, 0.01f, ""},
      {"albedo_g", 0.0f, 1.0f, 0.01f, ""},
      {"albedo_b", 0.0f, 1.0f, 0.01f, ""},
      {"roughness", 0.0f, 1.0f, 0.01f, ""},
      {"transmission_strength", 0.0f, 4.0f, 0.01f, ""},
      {"wrap", 0.0f, 1.0f, 0.01f, ""},
  };
  return fields;
}
inline bool ice_param_get(const IceMaterialParams& p,
                          const std::string& name, float& value) {
  if (name == "thickness_m") value = p.thickness_m;
  else if (name == "sigma_r") value = p.sigma_per_m.x;
  else if (name == "sigma_g") value = p.sigma_per_m.y;
  else if (name == "sigma_b") value = p.sigma_per_m.z;
  else if (name == "albedo_r") value = p.base_albedo.x;
  else if (name == "albedo_g") value = p.base_albedo.y;
  else if (name == "albedo_b") value = p.base_albedo.z;
  else if (name == "roughness") value = p.roughness;
  else if (name == "transmission_strength")
    value = p.transmission_strength;
  else if (name == "wrap") value = p.wrap;
  else return false;
  return true;
}
inline bool ice_param_set_raw(IceMaterialParams& p,
                              const std::string& name, float value) {
  if (name == "thickness_m") p.thickness_m = value;
  else if (name == "sigma_r") p.sigma_per_m.x = value;
  else if (name == "sigma_g") p.sigma_per_m.y = value;
  else if (name == "sigma_b") p.sigma_per_m.z = value;
  else if (name == "albedo_r") p.base_albedo.x = value;
  else if (name == "albedo_g") p.base_albedo.y = value;
  else if (name == "albedo_b") p.base_albedo.z = value;
  else if (name == "roughness") p.roughness = value;
  else if (name == "transmission_strength")
    p.transmission_strength = value;
  else if (name == "wrap") p.wrap = value;
  else return false;
  return true;
}

class IceMaterialEditor {
 public:
  explicit IceMaterialEditor(IceMaterialParams initial = {})
      : params_(initial) {}

  const IceMaterialParams& params() const { return params_; }
  bool can_undo() const { return !undo_.empty(); }
  bool can_redo() const { return !redo_.empty(); }
  std::size_t undo_depth() const { return undo_.size(); }
  std::size_t redo_depth() const { return redo_.size(); }

  // Named rejection, never silent clamp: a panel slider
  // bug must surface, not quietly change the material.
  std::string set(const std::string& name, float value) {
    const IceParamField* field = nullptr;
    for (const IceParamField& f : ice_param_fields())
      if (name == f.name) field = &f;
    if (field == nullptr) return "ICE_EDITOR_UNKNOWN_FIELD:" + name;
    if (!std::isfinite(value))
      return "ICE_EDITOR_VALUE_NON_FINITE:" + name;
    if (value < field->lo || value > field->hi)
      return "ICE_EDITOR_VALUE_OUT_OF_RANGE:" + name;
    float current = 0.0f;
    ice_param_get(params_, name, current);
    if (current == value) return "";  // no-op, no undo entry
    undo_.push_back(params_);
    redo_.clear();
    ice_param_set_raw(params_, name, value);
    return params_.validate();
  }
  std::string undo() {
    if (undo_.empty()) return "ICE_EDITOR_NOTHING_TO_UNDO";
    redo_.push_back(params_);
    params_ = undo_.back();
    undo_.pop_back();
    return "";
  }
  std::string redo() {
    if (redo_.empty()) return "ICE_EDITOR_NOTHING_TO_REDO";
    undo_.push_back(params_);
    params_ = redo_.back();
    redo_.pop_back();
    return "";
  }
  // Material-graph binding rebuilt from current params;
  // absorption term tracks edits (asserted in tests).
  IceMaterialBinding binding() const {
    return make_ice_material_binding(params_);
  }

  // Line format: "wf-ice-material 1" then name=value per
  // editable field (sun/ambient ride along unedited).
  std::string serialize() const {
    std::string out = "wf-ice-material 1\n";
    char buf[128];
    for (const IceParamField& f : ice_param_fields()) {
      float v = 0.0f;
      ice_param_get(params_, f.name, v);
      std::snprintf(buf, sizeof(buf), "%s=%.9g\n", f.name,
                    static_cast<double>(v));
      out += buf;
    }
    const struct {
      const char* name;
      Vec3 v;
    } vecs[] = {{"sun_color", params_.sun_color},
                {"ambient", params_.ambient}};
    for (const auto& e : vecs) {
      std::snprintf(buf, sizeof(buf), "%s=%.9g,%.9g,%.9g\n",
                    e.name, static_cast<double>(e.v.x),
                    static_cast<double>(e.v.y),
                    static_cast<double>(e.v.z));
      out += buf;
    }
    return out;
  }
  // Parse into a fresh editor state; any malformed line,
  // unknown field or out-of-range value is a named
  // refusal and the editor is left untouched. A load is
  // one undo step.
  std::string deserialize(const std::string& text) {
    IceMaterialParams next = params_;
    bool header = false;
    std::size_t pos = 0;
    while (pos < text.size()) {
      std::size_t nl = text.find('\n', pos);
      std::string line = text.substr(
          pos, nl == std::string::npos ? std::string::npos
                                       : nl - pos);
      pos = nl == std::string::npos ? text.size() : nl + 1;
      if (line.empty()) continue;
      if (!header) {
        if (line != "wf-ice-material 1")
          return "ICE_EDITOR_BAD_HEADER";
        header = true;
        continue;
      }
      std::size_t eq = line.find('=');
      if (eq == std::string::npos)
        return "ICE_EDITOR_BAD_LINE:" + line;
      const std::string name = line.substr(0, eq);
      const std::string rest = line.substr(eq + 1);
      if (name == "sun_color" || name == "ambient") {
        float x = 0, y = 0, z = 0;
        if (std::sscanf(rest.c_str(), "%f,%f,%f", &x, &y, &z) != 3)
          return "ICE_EDITOR_BAD_LINE:" + line;
        Vec3& dst =
            name == "sun_color" ? next.sun_color : next.ambient;
        dst = {x, y, z};
        continue;
      }
      const IceParamField* field = nullptr;
      for (const IceParamField& f : ice_param_fields())
        if (name == f.name) field = &f;
      if (field == nullptr)
        return "ICE_EDITOR_UNKNOWN_FIELD:" + name;
      char* end = nullptr;
      const float v = std::strtof(rest.c_str(), &end);
      if (end == rest.c_str() || *end != '\0' ||
          !std::isfinite(v))
        return "ICE_EDITOR_BAD_VALUE:" + name;
      if (v < field->lo || v > field->hi)
        return "ICE_EDITOR_VALUE_OUT_OF_RANGE:" + name;
      ice_param_set_raw(next, name, v);
    }
    if (!header) return "ICE_EDITOR_BAD_HEADER";
    const std::string valid = next.validate();
    if (!valid.empty()) return valid;
    undo_.push_back(params_);
    redo_.clear();
    params_ = next;
    return "";
  }

 private:
  IceMaterialParams params_;
  std::vector<IceMaterialParams> undo_;
  std::vector<IceMaterialParams> redo_;
};

// ---- Diamond Beach formal-asset requirements (data) ----
// The anchor scene cannot be called formal until every
// REQUIRED entry exists as a real file that passed the
// asset pipeline licence gate. Licence routes are the
// only acceptable sources; "generate a placeholder and
// call it formal" is explicitly not a route.
enum class AssetLicenceRoute {
  DownloadCc0,        // public-domain style, record source
  DownloadCcBy,       // attribution in NOTICE required
  Commission,         // paid/original work, owner decision
  OwnerSupplied,      // owner provides the file
  ProceduralOwned,    // our own generator, parameters owned
};
inline const char* asset_licence_route_name(AssetLicenceRoute r) {
  switch (r) {
    case AssetLicenceRoute::DownloadCc0: return "DOWNLOAD_CC0";
    case AssetLicenceRoute::DownloadCcBy: return "DOWNLOAD_CC_BY";
    case AssetLicenceRoute::Commission: return "COMMISSION";
    case AssetLicenceRoute::OwnerSupplied: return "OWNER_SUPPLIED";
    case AssetLicenceRoute::ProceduralOwned:
      return "PROCEDURAL_OWNED";
  }
  return "?";
}
struct FormalAssetRequirement {
  std::string id;            // stable, unique
  std::string role;          // what it is in the scene
  std::string format;        // glb / png / wav / hdr ...
  int max_triangles = 0;     // 0 = not geometry
  int texture_px = 0;        // longest edge budget, 0 = none
  int lod_levels = 0;        // required LOD count incl. LOD0
  AssetLicenceRoute route = AssetLicenceRoute::DownloadCc0;
  bool required = true;      // false = nice-to-have
  std::string status = "REQUIRED_NOT_PRESENT";
  std::string note;
};
inline std::vector<FormalAssetRequirement>
diamond_beach_formal_requirements() {
  using R = AssetLicenceRoute;
  return {
      {"ice_chunk_hero", "hero translucent ice chunk (close-up)",
       "glb", 60000, 2048, 3, R::DownloadCc0, true,
       "REQUIRED_NOT_PRESENT",
       "real scanned/sculpted ice, not an icosphere; PBR "
       "albedo+normal+roughness, thickness map preferred"},
      {"ice_chunk_set", "scattered ice chunks, 6-10 variants",
       "glb", 20000, 1024, 3, R::DownloadCc0, true,
       "REQUIRED_NOT_PRESENT",
       "variants must differ in silhouette; instanced"},
      {"black_sand_albedo", "volcanic black sand ground texture",
       "png", 0, 4096, 1, R::DownloadCc0, true,
       "REQUIRED_NOT_PRESENT",
       "tileable albedo+normal+roughness set, wet/dry blend "
       "masks; grain scale ~1mm at close range"},
      {"basalt_rock_set", "basalt boulders / cliff rocks",
       "glb", 40000, 2048, 3, R::DownloadCcBy, true,
       "REQUIRED_NOT_PRESENT",
       "CC-BY attribution into NOTICE; columnar basalt "
       "preferred for the Iceland read"},
      {"ocean_foam_texture", "shore foam / swash lace texture",
       "png", 0, 2048, 1, R::ProceduralOwned, true,
       "REQUIRED_NOT_PRESENT",
       "our generator, parameters recorded; must tile along "
       "shore direction"},
      {"sky_hdri_sunset", "sunset sky HDRI for IBL + reflection",
       "hdr", 0, 8192, 1, R::DownloadCc0, true,
       "REQUIRED_NOT_PRESENT",
       "sun elevation matched to preset 2.6deg family or "
       "documented mismatch; clouds in HDRI must not fight "
       "the volumetric slab"},
      {"grass_tuft", "dune grass tuft cards (wind-blown)",
       "glb", 4000, 512, 2, R::ProceduralOwned, false,
       "REQUIRED_NOT_PRESENT",
       "alpha cards, wind via advance7 periodic weather"},
      {"driftwood", "weathered driftwood pieces",
       "glb", 15000, 1024, 2, R::DownloadCc0, false,
       "REQUIRED_NOT_PRESENT", "set dressing, 2-3 variants"},
      {"wave_audio_loop", "shore wave ambience loop",
       "wav", 0, 0, 1, R::DownloadCc0, false,
       "REQUIRED_NOT_PRESENT",
       "48kHz stereo, seamless loop, licence recorded; "
       "owner listening verdict required before use"},
      {"gull_audio", "distant gull calls (sparse)",
       "wav", 0, 0, 1, R::DownloadCcBy, false,
       "REQUIRED_NOT_PRESENT",
       "attribution; owner listening verdict required"},
  };
}
// Structural validation of a requirement list: unique
// ids, budgets sane, every entry still honestly marked.
// Returns "" or a named error. This validates the LIST,
// never the presence of assets (formal_assets stays 0
// until files pass the pipeline gate).
inline std::string validate_formal_requirements(
    const std::vector<FormalAssetRequirement>& reqs) {
  if (reqs.empty()) return "FORMAL_REQ_EMPTY";
  for (std::size_t i = 0; i < reqs.size(); ++i) {
    const FormalAssetRequirement& r = reqs[i];
    if (r.id.empty() || r.role.empty() || r.format.empty())
      return "FORMAL_REQ_FIELD_EMPTY:" + r.id;
    if (r.max_triangles < 0 || r.texture_px < 0 ||
        r.lod_levels < 1)
      return "FORMAL_REQ_BUDGET_INVALID:" + r.id;
    if (r.format == "glb" && r.max_triangles <= 0)
      return "FORMAL_REQ_GEOMETRY_BUDGET_MISSING:" + r.id;
    if (r.status != "REQUIRED_NOT_PRESENT" &&
        r.status != "PRESENT_GATE_PASSED")
      return "FORMAL_REQ_STATUS_UNKNOWN:" + r.id;
    for (std::size_t j = i + 1; j < reqs.size(); ++j)
      if (reqs[j].id == r.id)
        return "FORMAL_REQ_DUPLICATE_ID:" + r.id;
  }
  return "";
}
inline int formal_assets_present(
    const std::vector<FormalAssetRequirement>& reqs) {
  int n = 0;
  for (const FormalAssetRequirement& r : reqs)
    if (r.status == "PRESENT_GATE_PASSED") ++n;
  return n;
}

}  // namespace wf::milestone
