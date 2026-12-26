#pragma once

// Shuttleforge editor step 10 (sixtieth cut,
// 2026-12-26): audio panel, data layer. Mixer buses
// form a tree under one master root (parent references
// checked for dangling/self/cycle, depth capped), each
// with a volume in dB, mute/solo flags and a bounded
// effect chain. Spatial sources carry an attenuation
// model with monotone min/max distances, an HRTF flag,
// a voice priority and a bus route; the panel caps the
// number of simultaneous voices. Every illegal value
// is refused by name with the entry id and the
// offending field, never clamped silently, and panel
// mutations are transactional: a refused add/update/
// remove leaves the document untouched. Header-only;
// real-window panel rendering and audio device output
// NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace wf::editor::audio60 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kAudioDeviceVerified = false;
inline constexpr std::size_t kMaxBuses = 128;
inline constexpr std::size_t kMaxSources = 4096;
inline constexpr std::size_t kMaxEffectSlotsPerBus = 8;
inline constexpr std::size_t kMaxBusDepth = 16;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr double kMinVolumeDb = -80.0;  // ~silence
inline constexpr double kMaxVolumeDb = 12.0;
inline constexpr double kMaxDistance = 10000.0;  // metres
inline constexpr std::uint32_t kMaxPriority = 255;
inline constexpr std::uint32_t kMaxVoicesCap = 256;

enum class EffectKind {
  Reverb,
  Delay,
  Compressor,
  Equalizer,
  Chorus,
  Distortion,
  LowPass,
  HighPass
};

inline const char* effect_kind_name(EffectKind kind) {
  switch (kind) {
    case EffectKind::Reverb: return "reverb";
    case EffectKind::Delay: return "delay";
    case EffectKind::Compressor: return "compressor";
    case EffectKind::Equalizer: return "equalizer";
    case EffectKind::Chorus: return "chorus";
    case EffectKind::Distortion: return "distortion";
    case EffectKind::LowPass: return "low_pass";
    case EffectKind::HighPass: return "high_pass";
  }
  return "?";
}

struct EffectSlot {
  EffectKind kind = EffectKind::Reverb;
  bool enabled = true;
  double wet_mix = 0.5;  // 0 dry .. 1 fully wet
  bool operator==(const EffectSlot& o) const {
    return kind == o.kind && enabled == o.enabled &&
           wet_mix == o.wet_mix;
  }
};

struct MixerBus {
  std::string id;
  // Empty parent_id marks the master root; a non-empty
  // panel has exactly one root.
  std::string parent_id;
  double volume_db = 0.0;
  bool muted = false;
  bool solo = false;
  std::vector<EffectSlot> effects;
  bool operator==(const MixerBus& o) const {
    return id == o.id && parent_id == o.parent_id &&
           volume_db == o.volume_db && muted == o.muted &&
           solo == o.solo && effects == o.effects;
  }
};

enum class AttenuationModel { None, Linear, Inverse, Exponential };

inline const char* attenuation_model_name(
    AttenuationModel model) {
  switch (model) {
    case AttenuationModel::None: return "none";
    case AttenuationModel::Linear: return "linear";
    case AttenuationModel::Inverse: return "inverse";
    case AttenuationModel::Exponential: return "exponential";
  }
  return "?";
}

struct SpatialSource {
  std::string id;
  // Bus this source routes into; must exist.
  std::string bus_id;
  AttenuationModel attenuation = AttenuationModel::Inverse;
  // Full volume inside min_distance, silent at/after
  // max_distance; 0 < min < max (monotone).
  double min_distance = 1.0;
  double max_distance = 50.0;
  bool hrtf = false;
  // Voice priority 0 (first stolen) .. 255 (kept last).
  std::uint32_t priority = 128;
  double volume_db = 0.0;
  bool operator==(const SpatialSource& o) const {
    return id == o.id && bus_id == o.bus_id &&
           attenuation == o.attenuation &&
           min_distance == o.min_distance &&
           max_distance == o.max_distance && hrtf == o.hrtf &&
           priority == o.priority &&
           volume_db == o.volume_db;
  }
};

struct AudioPanel {
  std::vector<MixerBus> buses;
  std::vector<SpatialSource> sources;
  // Simultaneous voice cap; lowest-priority sources are
  // culled first when candidates exceed it.
  std::uint32_t max_voices = 64;
  // Panel-wide HRTF switch; a source asking for HRTF
  // while this is off is refused by name.
  bool hrtf_enabled = true;
  const MixerBus* find_bus(const std::string& id) const {
    for (const MixerBus& bus : buses)
      if (bus.id == id) return &bus;
    return nullptr;
  }
  const SpatialSource* find_source(const std::string& id) const {
    for (const SpatialSource& source : sources)
      if (source.id == id) return &source;
    return nullptr;
  }
  bool operator==(const AudioPanel& o) const {
    return buses == o.buses && sources == o.sources &&
           max_voices == o.max_voices &&
           hrtf_enabled == o.hrtf_enabled;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string num(double v) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%.6g", v);
  return buf;
}
inline std::string check_volume_db(double value,
                                   const std::string& where) {
  if (!std::isfinite(value))
    return "AudioVolumeNotFinite:" + where;
  if (value < kMinVolumeDb || value > kMaxVolumeDb)
    return "AudioVolumeOutOfRange:" + where + ":value=" +
           num(value) + ":range=" + num(kMinVolumeDb) +
           ".." + num(kMaxVolumeDb);
  return "";
}
}  // namespace detail

// Validate one bus in isolation (tree integrity is a
// panel-level check).
inline std::string validate_bus(const MixerBus& bus) {
  if (!detail::valid_id(bus.id))
    return "AudioBusIdInvalid:id=" + bus.id;
  const std::string where = "id=" + bus.id;
  if (!bus.parent_id.empty() &&
      !detail::valid_id(bus.parent_id))
    return "AudioBusParentInvalid:" + where +
           ":parent_id=" + bus.parent_id;
  if (bus.parent_id == bus.id)
    return "AudioBusParentSelf:" + where;
  const std::string volume_err =
      detail::check_volume_db(bus.volume_db, where);
  if (!volume_err.empty()) return volume_err;
  if (bus.effects.size() > kMaxEffectSlotsPerBus)
    return "AudioEffectSlotCountInvalid:" + where +
           ":count=" + std::to_string(bus.effects.size()) +
           ":max=" + std::to_string(kMaxEffectSlotsPerBus);
  for (std::size_t i = 0; i < bus.effects.size(); ++i) {
    const EffectSlot& slot = bus.effects[i];
    if (!std::isfinite(slot.wet_mix))
      return "AudioEffectWetMixNotFinite:" + where +
             ":slot=" + std::to_string(i);
    if (slot.wet_mix < 0.0 || slot.wet_mix > 1.0)
      return "AudioEffectWetMixOutOfRange:" + where +
             ":slot=" + std::to_string(i) +
             ":value=" + detail::num(slot.wet_mix) +
             ":range=0..1";
  }
  return "";
}

// Validate one spatial source in isolation (bus route
// and the panel HRTF switch are panel-level checks).
inline std::string validate_source(const SpatialSource& source) {
  if (!detail::valid_id(source.id))
    return "AudioSourceIdInvalid:id=" + source.id;
  const std::string where = "id=" + source.id;
  if (!detail::valid_id(source.bus_id))
    return "AudioSourceBusInvalid:" + where +
           ":bus_id=" + source.bus_id;
  const std::string volume_err =
      detail::check_volume_db(source.volume_db, where);
  if (!volume_err.empty()) return volume_err;
  if (!std::isfinite(source.min_distance) ||
      !std::isfinite(source.max_distance))
    return "AudioDistanceNotFinite:" + where;
  if (source.min_distance <= 0.0 ||
      source.min_distance > kMaxDistance)
    return "AudioMinDistanceOutOfRange:" + where +
           ":value=" + detail::num(source.min_distance) +
           ":range=(0.." + detail::num(kMaxDistance) + "]";
  if (source.max_distance <= source.min_distance ||
      source.max_distance > kMaxDistance)
    return "AudioMaxDistanceOutOfRange:" + where +
           ":min=" + detail::num(source.min_distance) +
           ":max=" + detail::num(source.max_distance) +
           ":range=(min.." + detail::num(kMaxDistance) + "]";
  if (source.priority > kMaxPriority)
    return "AudioPriorityOutOfRange:" + where +
           ":priority=" + std::to_string(source.priority) +
           ":range=0.." + std::to_string(kMaxPriority);
  return "";
}

// Whole-panel validation: caps, duplicate ids, the bus
// tree (exactly one root when non-empty, parents exist,
// acyclic with the cycle path named, depth capped),
// source routes and the HRTF switch, voice cap.
inline std::string validate_panel(const AudioPanel& panel) {
  if (panel.buses.size() > kMaxBuses)
    return "AudioBusCountInvalid:count=" +
           std::to_string(panel.buses.size()) + ":max=" +
           std::to_string(kMaxBuses);
  if (panel.sources.size() > kMaxSources)
    return "AudioSourceCountInvalid:count=" +
           std::to_string(panel.sources.size()) + ":max=" +
           std::to_string(kMaxSources);
  if (panel.max_voices < 1 || panel.max_voices > kMaxVoicesCap)
    return "AudioMaxVoicesOutOfRange:value=" +
           std::to_string(panel.max_voices) + ":range=1.." +
           std::to_string(kMaxVoicesCap);
  std::size_t roots = 0;
  for (std::size_t i = 0; i < panel.buses.size(); ++i) {
    const MixerBus& bus = panel.buses[i];
    const std::string err = validate_bus(bus);
    if (!err.empty()) return err;
    if (bus.parent_id.empty()) ++roots;
    for (std::size_t j = i + 1; j < panel.buses.size(); ++j)
      if (panel.buses[j].id == bus.id)
        return "AudioBusIdDuplicate:id=" + bus.id;
  }
  if (!panel.buses.empty() && roots != 1)
    return "AudioBusRootCountInvalid:roots=" +
           std::to_string(roots);
  for (const MixerBus& bus : panel.buses) {
    if (!bus.parent_id.empty() &&
        panel.find_bus(bus.parent_id) == nullptr)
      return "AudioBusParentDangling:id=" + bus.id +
             ":parent_id=" + bus.parent_id;
    // Walk to the root, naming any cycle with its path.
    std::vector<std::string> path;
    const MixerBus* cur = &bus;
    while (cur != nullptr && !cur->parent_id.empty()) {
      path.push_back(cur->id);
      const MixerBus* parent = panel.find_bus(cur->parent_id);
      if (parent == nullptr) break;  // dangling named above
      bool revisits = parent->id == bus.id;
      for (const std::string& step : path)
        if (step == parent->id) revisits = true;
      if (revisits) {
        std::string cycle = bus.id;
        for (std::size_t k = 1; k < path.size(); ++k)
          cycle += "->" + path[k];
        cycle += "->" + parent->id;
        return "AudioBusParentCycle:path=" + cycle;
      }
      cur = parent;
      if (path.size() > kMaxBusDepth)
        return "AudioBusTooDeep:id=" + bus.id + ":depth>" +
               std::to_string(kMaxBusDepth);
    }
  }
  for (std::size_t i = 0; i < panel.sources.size(); ++i) {
    const SpatialSource& source = panel.sources[i];
    const std::string err = validate_source(source);
    if (!err.empty()) return err;
    if (panel.find_bus(source.bus_id) == nullptr)
      return "AudioSourceBusDangling:id=" + source.id +
             ":bus_id=" + source.bus_id;
    if (source.hrtf && !panel.hrtf_enabled)
      return "AudioSourceHrtfDisabled:id=" + source.id;
    for (std::size_t j = i + 1; j < panel.sources.size(); ++j)
      if (panel.sources[j].id == source.id)
        return "AudioSourceIdDuplicate:id=" + source.id;
  }
  return "";
}

// Transactional mutations: validate the would-be panel
// first; on refusal the document is left untouched.
inline std::string add_bus(AudioPanel* panel,
                           const MixerBus& bus) {
  AudioPanel next = *panel;
  next.buses.push_back(bus);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_source(AudioPanel* panel,
                              const SpatialSource& source) {
  AudioPanel next = *panel;
  next.sources.push_back(source);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_bus(AudioPanel* panel,
                              const MixerBus& bus) {
  AudioPanel next = *panel;
  bool found = false;
  for (MixerBus& entry : next.buses)
    if (entry.id == bus.id) {
      entry = bus;
      found = true;
    }
  if (!found) return "AudioBusUnknown:id=" + bus.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_source(AudioPanel* panel,
                                 const SpatialSource& source) {
  AudioPanel next = *panel;
  bool found = false;
  for (SpatialSource& entry : next.sources)
    if (entry.id == source.id) {
      entry = source;
      found = true;
    }
  if (!found) return "AudioSourceUnknown:id=" + source.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
// Reparenting is the cycle-prone edit, so it gets its
// own transactional entry point (empty parent = root,
// refused while another root exists).
inline std::string set_bus_parent(AudioPanel* panel,
                                  const std::string& id,
                                  const std::string& parent_id) {
  const MixerBus* bus = panel->find_bus(id);
  if (bus == nullptr) return "AudioBusUnknown:id=" + id;
  MixerBus moved = *bus;
  moved.parent_id = parent_id;
  return update_bus(panel, moved);
}
// Removing a bus with children or routed sources is
// refused by name; reparent/reroute first.
inline std::string remove_bus(AudioPanel* panel,
                              const std::string& id) {
  if (panel->find_bus(id) == nullptr)
    return "AudioBusUnknown:id=" + id;
  for (const MixerBus& bus : panel->buses)
    if (bus.parent_id == id)
      return "AudioBusInUse:id=" + id + ":child=" + bus.id;
  for (const SpatialSource& source : panel->sources)
    if (source.bus_id == id)
      return "AudioBusInUse:id=" + id +
             ":routed_source=" + source.id;
  AudioPanel next = *panel;
  std::vector<MixerBus> kept;
  for (const MixerBus& bus : next.buses)
    if (bus.id != id) kept.push_back(bus);
  next.buses = kept;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_source(AudioPanel* panel,
                                 const std::string& id) {
  if (panel->find_source(id) == nullptr)
    return "AudioSourceUnknown:id=" + id;
  AudioPanel next = *panel;
  std::vector<SpatialSource> kept;
  for (const SpatialSource& source : next.sources)
    if (source.id != id) kept.push_back(source);
  next.sources = kept;
  *panel = next;
  return "";
}

inline double db_to_linear(double db) {
  if (!std::isfinite(db)) return -1.0;
  return std::pow(10.0, db / 20.0);
}

// Depth of a bus (root = 0); -1 for an unknown id or a
// broken tree.
inline int bus_depth(const AudioPanel& panel,
                     const std::string& id) {
  const MixerBus* cur = panel.find_bus(id);
  if (cur == nullptr) return -1;
  int depth = 0;
  while (!cur->parent_id.empty()) {
    cur = panel.find_bus(cur->parent_id);
    if (cur == nullptr) return -1;
    if (++depth > static_cast<int>(kMaxBuses)) return -1;
  }
  return depth;
}

// Audibility under mute/solo: a muted bus or ancestor
// silences the branch; when any bus is soloed, only
// soloed buses, their ancestors (the path to master)
// and their descendants stay audible.
inline bool bus_audible(const AudioPanel& panel,
                        const std::string& id) {
  const MixerBus* bus = panel.find_bus(id);
  if (bus == nullptr) return false;
  bool any_solo = false;
  for (const MixerBus& entry : panel.buses)
    if (entry.solo) any_solo = true;
  const MixerBus* cur = bus;
  bool self_or_ancestor_solo = false;
  while (cur != nullptr) {
    if (cur->muted) return false;
    if (cur->solo) self_or_ancestor_solo = true;
    if (cur->parent_id.empty()) break;
    cur = panel.find_bus(cur->parent_id);
  }
  if (!any_solo || self_or_ancestor_solo) return true;
  // Ancestor of a soloed bus: some solo bus's chain
  // passes through this one.
  for (const MixerBus& entry : panel.buses) {
    if (!entry.solo) continue;
    const MixerBus* walk = &entry;
    while (walk != nullptr && !walk->parent_id.empty()) {
      walk = panel.find_bus(walk->parent_id);
      if (walk != nullptr && walk->id == id) return true;
    }
  }
  return false;
}

struct EffectiveGain {
  std::string error;
  bool audible = false;
  // Summed dB from the bus up to the master root;
  // meaningful only when audible.
  double gain_db = 0.0;
  bool ok() const { return error.empty(); }
};

inline EffectiveGain effective_gain(const AudioPanel& panel,
                                    const std::string& id) {
  EffectiveGain out;
  const MixerBus* bus = panel.find_bus(id);
  if (bus == nullptr) {
    out.error = "AudioBusUnknown:id=" + id;
    return out;
  }
  out.audible = bus_audible(panel, id);
  const MixerBus* cur = bus;
  while (cur != nullptr) {
    out.gain_db += cur->volume_db;
    if (cur->parent_id.empty()) break;
    cur = panel.find_bus(cur->parent_id);
    if (cur == nullptr) {
      out.error = "AudioBusParentDangling:id=" + id;
      out.audible = false;
      out.gain_db = 0.0;
      return out;
    }
  }
  return out;
}

// Distance attenuation gain 0..1 for a source. Inside
// min_distance the gain is 1, at/after max_distance it
// is 0 (except the None model, which never attenuates).
// Negative/non-finite distances yield -1 (caller error).
inline double attenuation_gain(const SpatialSource& source,
                               double distance) {
  if (!std::isfinite(distance) || distance < 0.0) return -1.0;
  if (source.attenuation == AttenuationModel::None)
    return 1.0;
  if (distance <= source.min_distance) return 1.0;
  if (distance >= source.max_distance) return 0.0;
  const double span = source.max_distance - source.min_distance;
  switch (source.attenuation) {
    case AttenuationModel::Linear:
      return 1.0 - (distance - source.min_distance) / span;
    case AttenuationModel::Inverse:
      return source.min_distance / distance;
    case AttenuationModel::Exponential: {
      const double t =
          (distance - source.min_distance) / span;
      return std::pow(1.0 - t, 2.0);
    }
    case AttenuationModel::None:
      return 1.0;
  }
  return -1.0;
}

struct VoiceSelection {
  std::string error;
  // Kept source ids, highest priority first (ties keep
  // candidate order); culled ids in the same order.
  std::vector<std::string> kept;
  std::vector<std::string> culled;
  bool ok() const { return error.empty(); }
};

// Preview voice stealing: from the candidate source ids
// keep at most max_voices, highest priority first.
inline VoiceSelection select_voices(
    const AudioPanel& panel,
    const std::vector<std::string>& candidate_ids) {
  VoiceSelection out;
  std::vector<const SpatialSource*> candidates;
  for (const std::string& id : candidate_ids) {
    const SpatialSource* source = panel.find_source(id);
    if (source == nullptr) {
      out.error = "AudioSourceUnknown:id=" + id;
      return out;
    }
    for (const SpatialSource* seen : candidates)
      if (seen->id == id) {
        out.error = "AudioVoiceCandidateDuplicate:id=" + id;
        return out;
      }
    candidates.push_back(source);
  }
  std::stable_sort(candidates.begin(), candidates.end(),
                   [](const SpatialSource* a,
                      const SpatialSource* b) {
                     return a->priority > b->priority;
                   });
  for (std::size_t i = 0; i < candidates.size(); ++i) {
    if (i < panel.max_voices)
      out.kept.push_back(candidates[i]->id);
    else
      out.culled.push_back(candidates[i]->id);
  }
  return out;
}

inline std::string describe_panel(const AudioPanel& panel) {
  std::size_t effects = 0;
  for (const MixerBus& bus : panel.buses)
    effects += bus.effects.size();
  return "AudioPanel buses=" +
         std::to_string(panel.buses.size()) +
         " sources=" + std::to_string(panel.sources.size()) +
         " effect_slots=" + std::to_string(effects) +
         " max_voices=" + std::to_string(panel.max_voices) +
         " hrtf=" + (panel.hrtf_enabled ? "enabled" : "disabled") +
         " real_window=NOT_VERIFIED"
         " audio_device=NOT_VERIFIED";
}

}  // namespace wf::editor::audio60
