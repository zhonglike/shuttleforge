#include "weftforge/framework/template_infra.h"

#include <cstdio>

namespace wf::framework {

bool is_deep_template_class(TemplateClass cls) {
  switch (cls) {
    case TemplateClass::GalVn:
    case TemplateClass::FpsTps:
    case TemplateClass::Arpg:
    case TemplateClass::RtsTd:
    case TemplateClass::Platformer2d:
    case TemplateClass::Full3d:
      return true;
    default:
      return false;
  }
}

TemplateDepthTier adjudicated_depth_tier(TemplateClass cls) {
  return is_deep_template_class(cls) ? TemplateDepthTier::Deep
                                     : TemplateDepthTier::Standard;
}

const char* to_string(DesignTemplate design) {
  switch (design) {
    case DesignTemplate::Anime: return "anime";
    case DesignTemplate::Modern: return "modern";
    case DesignTemplate::SciFi: return "sci_fi";
    case DesignTemplate::Military: return "military";
    case DesignTemplate::Horror: return "horror";
    case DesignTemplate::RetroPixel: return "retro_pixel";
    case DesignTemplate::CinematicMinimal: return "cinematic_minimal";
  }
  return "unknown";
}

Result<DesignTemplate> parse_design_template(const std::string& text) {
  for (std::uint32_t i = 0; i < kDesignTemplateCount; ++i) {
    const DesignTemplate design = static_cast<DesignTemplate>(i);
    if (text == to_string(design)) return design;
  }
  return make_error(ErrorCode::ParseError,
                    "unknown design template: " + text);
}

TemplateDepthTier design_template_depth(DesignTemplate design) {
  switch (design) {
    case DesignTemplate::Anime:
    case DesignTemplate::Modern:
    case DesignTemplate::SciFi:
      return TemplateDepthTier::Deep;
    default:
      return TemplateDepthTier::Standard;
  }
}

std::vector<std::string> FiveLoopEvidence::missing() const {
  std::vector<std::string> out;
  if (!playable) out.push_back("playable");
  if (!editable) out.push_back("editable");
  if (!save) out.push_back("save");
  if (!build) out.push_back("build");
  if (!evidence) out.push_back("evidence");
  return out;
}

std::string content_hash_hex(const std::string& content) {
  std::uint64_t hash = 1469598103934665603ull;  // FNV-1a 64 offset
  for (unsigned char c : content) {
    hash ^= c;
    hash *= 1099511628211ull;
  }
  char buf[17];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(hash));
  return buf;
}

std::string make_migration_id(const std::string& source_template,
                              const std::string& content_hash) {
  const std::string origin =
      source_template.empty() ? "original" : source_template;
  return "mig_" + content_hash_hex(origin + ":" + content_hash).substr(0, 12);
}

Status TemplateRegistry::register_template(RegisteredTemplate entry,
                                           std::string* duplicate_content_of) {
  if (duplicate_content_of) duplicate_content_of->clear();
  Status valid = validate_template_manifest(entry.manifest);
  if (!valid.ok()) return valid;
  const TemplateDepthTier adjudicated =
      adjudicated_depth_tier(entry.manifest.template_class);
  if (entry.manifest.depth_tier != adjudicated &&
      entry.manifest.depth_tier != TemplateDepthTier::Basic) {
    return make_error(ErrorCode::InvalidArgument,
                      "template " + entry.manifest.name +
                          " declares depth tier contradicting Q1 "
                          "classification for its class");
  }
  if (entry.copy.content_hash.empty()) {
    return make_error(ErrorCode::InvalidArgument,
                      "template " + entry.manifest.name +
                          " missing content hash (Q11 copy record)");
  }
  if (entry.copy.migration_id.empty()) {
    entry.copy.migration_id =
        make_migration_id(entry.copy.source_template, entry.copy.content_hash);
  }
  for (const RegisteredTemplate& existing : entries_) {
    if (existing.manifest.name == entry.manifest.name) {
      return make_error(ErrorCode::AlreadyExists,
                        "template already registered: " + entry.manifest.name);
    }
    if (existing.copy.migration_id == entry.copy.migration_id) {
      return make_error(ErrorCode::AlreadyExists,
                        "duplicate migration id: " + entry.copy.migration_id);
    }
    if (existing.copy.content_hash == entry.copy.content_hash &&
        duplicate_content_of) {
      *duplicate_content_of = existing.manifest.name;
    }
  }
  entries_.push_back(std::move(entry));
  return Status{};
}

const RegisteredTemplate* TemplateRegistry::find(const std::string& name) const {
  for (const RegisteredTemplate& entry : entries_) {
    if (entry.manifest.name == name) return &entry;
  }
  return nullptr;
}

Status TemplateRegistry::check_deliverable(const std::string& name) const {
  const RegisteredTemplate* entry = find(name);
  if (!entry) {
    return make_error(ErrorCode::NotFound, "unknown template: " + name);
  }
  if (!entry->loops.complete()) {
    std::string missing;
    for (const std::string& loop : entry->loops.missing()) {
      if (!missing.empty()) missing += ",";
      missing += loop;
    }
    return make_error(ErrorCode::InvalidArgument,
                      "template " + name +
                          " not deliverable, five-loop missing: " + missing +
                          " (tier never exempts)");
  }
  return Status{};
}

std::string TemplateRegistry::coverage_text() const {
  std::string out = "template_registry entries=" +
                    std::to_string(entries_.size()) + "\n";
  for (std::uint32_t i = 0; i < kTemplateClassCount; ++i) {
    const TemplateClass cls = static_cast<TemplateClass>(i);
    std::size_t count = 0;
    for (const RegisteredTemplate& entry : entries_) {
      if (entry.manifest.template_class == cls) count += 1;
    }
    out += std::string("  class ") + to_string(cls) + " tier=" +
           to_string(adjudicated_depth_tier(cls)) +
           " registered=" + std::to_string(count) + "\n";
  }
  for (std::uint32_t i = 0; i < kDesignTemplateCount; ++i) {
    const DesignTemplate design = static_cast<DesignTemplate>(i);
    std::size_t count = 0;
    for (const RegisteredTemplate& entry : entries_) {
      if (entry.design == design) count += 1;
    }
    out += std::string("  design ") + to_string(design) + " depth=" +
           to_string(design_template_depth(design)) +
           " registered=" + std::to_string(count) + "\n";
  }
  return out;
}

}  // namespace wf::framework
