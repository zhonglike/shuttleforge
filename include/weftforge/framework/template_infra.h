#pragma once

// WEFTFORGE framework: M7 template infrastructure
// (WF-M7-008/010 groundwork; calibers WF-M7-BATCH1-REVIEW-001).
//
// Q1: template depth tiers deep/standard/basic; deep = GAL,
// FPS/TPS, RTS/TD, ARPG, 2D Platformer, Full 3D. Tier sets
// depth only — the five-loop gate (playable / editable /
// save / build / evidence) applies to every tier, no
// exemption. Remaining classes default to standard; basic
// is an explicit per-template declaration, never inferred.
// Q12: 7 official design templates, all delivered in M7;
// anime/modern/sci-fi deep, military/horror/retro-pixel/
// cinematic-minimal standard.
// Q11 = B: full prefabs deferred to M8+. M7 copy-reuse must
// still record copy source, content hash, duplicate
// detection, and a stable migration id so M8 does not
// inherit untracked copy-paste debt. This registry is that
// record; it is NOT a prefab system.

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/contract.h"

namespace wf::framework {

// Q1 adjudicated depth classification for the 17 classes.
TemplateDepthTier adjudicated_depth_tier(TemplateClass cls);
bool is_deep_template_class(TemplateClass cls);

enum class DesignTemplate : std::uint32_t {
  Anime = 0,             // 二次元 (deep)
  Modern = 1,            // 现代 (deep)
  SciFi = 2,             // 科幻 (deep)
  Military = 3,          // 军事 (standard)
  Horror = 4,            // 恐怖 (standard)
  RetroPixel = 5,        // 复古像素 (standard)
  CinematicMinimal = 6,  // 电影极简 (standard)
};
inline constexpr std::uint32_t kDesignTemplateCount = 7;
const char* to_string(DesignTemplate design);
Result<DesignTemplate> parse_design_template(const std::string& text);
TemplateDepthTier design_template_depth(DesignTemplate design);

// Five-loop evidence flags (admission package section 5).
// A template is deliverable only with all five; tier never
// exempts any loop.
struct FiveLoopEvidence {
  bool playable = false;
  bool editable = false;
  bool save = false;
  bool build = false;
  bool evidence = false;
  bool complete() const {
    return playable && editable && save && build && evidence;
  }
  // Names of missing loops, for named rejection messages.
  std::vector<std::string> missing() const;
};

// Q11 copy-reuse record. migration_id is stable across
// renames: derived from source identity + content hash, so
// M8 prefab migration can match copies to their origin.
struct CopySourceRecord {
  std::string source_template;   // template copied from ("" = original)
  std::string content_hash;      // hex FNV-1a 64 of content bytes
  std::string migration_id;      // stable id, see make_migration_id
};

std::string content_hash_hex(const std::string& content);
std::string make_migration_id(const std::string& source_template,
                              const std::string& content_hash);

struct RegisteredTemplate {
  TemplateManifest manifest;
  DesignTemplate design = DesignTemplate::Modern;
  CopySourceRecord copy;
  FiveLoopEvidence loops;
};

class TemplateRegistry {
 public:
  // Validates manifest against frozen contracts and the
  // adjudicated depth tier (declared tier must match Q1
  // classification unless declared basic explicitly), and
  // rejects duplicate names / duplicate migration ids.
  // Duplicate content under a different name is reported
  // via duplicate_content_of, not silently accepted.
  Status register_template(RegisteredTemplate entry,
                           std::string* duplicate_content_of);
  const RegisteredTemplate* find(const std::string& name) const;
  std::size_t size() const { return entries_.size(); }
  // Delivery gate: all five loops, any tier.
  Status check_deliverable(const std::string& name) const;
  // Coverage report: per-class presence + design-template
  // presence, for WF-M7-017 matrix evidence.
  std::string coverage_text() const;

 private:
  std::vector<RegisteredTemplate> entries_;
};

}  // namespace wf::framework
