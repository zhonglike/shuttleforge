#include "weftforge/framework/contract.h"

#include <array>
#include <cctype>

namespace wf::framework {
namespace {

std::string trim(const std::string& text) {
  std::size_t begin = 0;
  std::size_t end = text.size();
  while (begin < end &&
         std::isspace(static_cast<unsigned char>(text[begin])) != 0) {
    ++begin;
  }
  while (end > begin &&
         std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
    --end;
  }
  return text.substr(begin, end - begin);
}

Error parse_error(const std::string& message) {
  return Error{ErrorCode::ParseError, message};
}

constexpr std::array<const char*, kSharedInterfaceCount> kInterfaceNames = {
    "assets", "input", "save", "observatory_accounting", "template_metadata",
};

constexpr std::array<const char*, kTemplateClassCount> kClassNames = {
    "gal_vn",
    "fps_tps",
    "arpg",
    "rts_td",
    "racing",
    "survival_horror",
    "stealth_puzzle",
    "mmorpg_open_world_rpg",
    "simulation_city_builder",
    "sandbox_voxel",
    "card_turn_based_tactical",
    "sports_flight_drone",
    "platformer_2d",
    "top_down_2d",
    "two_point_five_d",
    "full_3d",
    "hybrid_2d_3d",
};

}  // namespace

bool contract_compatible(ContractVersion provider, ContractVersion required) {
  if (provider.major == 0 || required.major == 0) return false;
  return provider.major == required.major && provider.minor >= required.minor;
}

Result<ContractVersion> parse_contract_version(const std::string& text) {
  const std::string trimmed = trim(text);
  const std::size_t dot = trimmed.find('.');
  if (dot == std::string::npos) {
    return parse_error("contract version must be major.minor: '" + text + "'");
  }
  auto parse_part = [&text](const std::string& part) -> Result<std::uint32_t> {
    if (part.empty()) {
      return parse_error("empty contract version part in '" + text + "'");
    }
    std::uint64_t value = 0;
    for (char c : part) {
      if (std::isdigit(static_cast<unsigned char>(c)) == 0) {
        return parse_error("non-numeric contract version part in '" + text +
                           "'");
      }
      value = value * 10 + static_cast<std::uint64_t>(c - '0');
      if (value > 0xFFFFFFFFull) {
        return parse_error("contract version part out of range in '" + text +
                           "'");
      }
    }
    return static_cast<std::uint32_t>(value);
  };
  auto major = parse_part(trimmed.substr(0, dot));
  if (!major.ok()) return major.error();
  auto minor = parse_part(trimmed.substr(dot + 1));
  if (!minor.ok()) return minor.error();
  return ContractVersion{major.value(), minor.value()};
}

std::string to_string(ContractVersion version) {
  return std::to_string(version.major) + "." + std::to_string(version.minor);
}

const char* to_string(SharedInterface iface) {
  const auto index = static_cast<std::uint32_t>(iface);
  if (index >= kSharedInterfaceCount) return "unknown_interface";
  return kInterfaceNames[index];
}

Result<SharedInterface> parse_shared_interface(const std::string& text) {
  const std::string trimmed = trim(text);
  for (std::uint32_t i = 0; i < kSharedInterfaceCount; ++i) {
    if (trimmed == kInterfaceNames[i]) {
      return static_cast<SharedInterface>(i);
    }
  }
  return parse_error("unknown shared interface: '" + text + "'");
}

ContractVersion engine_contract_version(SharedInterface iface) {
  switch (iface) {
    case SharedInterface::Assets:
      return kAssetsContract;
    case SharedInterface::Input:
      return kInputContract;
    case SharedInterface::Save:
      return kSaveContract;
    case SharedInterface::ObservatoryAccounting:
      return kObservatoryAccountingContract;
    case SharedInterface::TemplateMetadata:
      return kTemplateMetadataContract;
  }
  return ContractVersion{};
}

const char* to_string(TemplateClass cls) {
  const auto index = static_cast<std::uint32_t>(cls);
  if (index >= kTemplateClassCount) return "unknown_class";
  return kClassNames[index];
}

Result<TemplateClass> parse_template_class(const std::string& text) {
  const std::string trimmed = trim(text);
  for (std::uint32_t i = 0; i < kTemplateClassCount; ++i) {
    if (trimmed == kClassNames[i]) return static_cast<TemplateClass>(i);
  }
  return parse_error("unknown template class: '" + text + "'");
}

const char* to_string(TemplateDepthTier tier) {
  switch (tier) {
    case TemplateDepthTier::Deep:
      return "deep";
    case TemplateDepthTier::Standard:
      return "standard";
    case TemplateDepthTier::Basic:
      return "basic";
  }
  return "unknown_tier";
}

Result<TemplateDepthTier> parse_template_depth_tier(const std::string& text) {
  const std::string trimmed = trim(text);
  if (trimmed == "deep") return TemplateDepthTier::Deep;
  if (trimmed == "standard") return TemplateDepthTier::Standard;
  if (trimmed == "basic") return TemplateDepthTier::Basic;
  return parse_error("unknown template depth tier: '" + text + "'");
}

Result<TemplateManifest> parse_template_manifest(const std::string& text) {
  TemplateManifest manifest;
  bool have_name = false;
  bool have_class = false;
  bool have_tier = false;
  bool have_entry = false;
  bool have_save_schema = false;
  std::size_t pos = 0;
  while (pos <= text.size()) {
    const std::size_t newline = text.find('\n', pos);
    const std::string line = trim(text.substr(
        pos, newline == std::string::npos ? std::string::npos : newline - pos));
    pos = newline == std::string::npos ? text.size() + 1 : newline + 1;
    if (line.empty() || line[0] == '#') continue;
    const std::size_t eq = line.find('=');
    if (eq == std::string::npos) {
      return parse_error("manifest line without '=': '" + line + "'");
    }
    const std::string key = trim(line.substr(0, eq));
    const std::string value = trim(line.substr(eq + 1));
    if (key == "requires") {
      const std::size_t ge = value.find(">=");
      if (ge == std::string::npos) {
        return parse_error("requires must be interface>=major.minor: '" +
                           value + "'");
      }
      auto iface = parse_shared_interface(value.substr(0, ge));
      if (!iface.ok()) return iface.error();
      auto version = parse_contract_version(value.substr(ge + 2));
      if (!version.ok()) return version.error();
      for (const ContractRequirement& existing : manifest.requirements) {
        if (existing.iface == iface.value()) {
          return parse_error(std::string("duplicate requirement for ") +
                             to_string(iface.value()));
        }
      }
      manifest.requirements.push_back(
          ContractRequirement{iface.value(), version.value()});
      continue;
    }
    auto claim = [&key](bool& flag) -> Result<bool> {
      if (flag) return parse_error("duplicate manifest key: '" + key + "'");
      flag = true;
      return true;
    };
    if (key == "name") {
      auto claimed = claim(have_name);
      if (!claimed.ok()) return claimed.error();
      if (value.empty()) return parse_error("manifest name is empty");
      manifest.name = value;
    } else if (key == "class") {
      auto claimed = claim(have_class);
      if (!claimed.ok()) return claimed.error();
      auto cls = parse_template_class(value);
      if (!cls.ok()) return cls.error();
      manifest.template_class = cls.value();
    } else if (key == "depth_tier") {
      auto claimed = claim(have_tier);
      if (!claimed.ok()) return claimed.error();
      auto tier = parse_template_depth_tier(value);
      if (!tier.ok()) return tier.error();
      manifest.depth_tier = tier.value();
    } else if (key == "entry_scene") {
      auto claimed = claim(have_entry);
      if (!claimed.ok()) return claimed.error();
      if (value.empty()) return parse_error("manifest entry_scene is empty");
      manifest.entry_scene = value;
    } else if (key == "save_schema_version") {
      auto claimed = claim(have_save_schema);
      if (!claimed.ok()) return claimed.error();
      auto version = parse_contract_version(value + ".0");
      if (!version.ok() || version.value().major == 0) {
        return parse_error("save_schema_version must be a positive integer: '" +
                           value + "'");
      }
      manifest.save_schema_version = version.value().major;
    } else {
      return parse_error("unknown manifest key: '" + key + "'");
    }
  }
  if (!have_name) return parse_error("manifest missing required key: name");
  if (!have_class) return parse_error("manifest missing required key: class");
  if (!have_tier) {
    return parse_error("manifest missing required key: depth_tier");
  }
  if (!have_entry) {
    return parse_error("manifest missing required key: entry_scene");
  }
  if (!have_save_schema) {
    return parse_error("manifest missing required key: save_schema_version");
  }
  if (manifest.requirements.empty()) {
    return parse_error(
        "manifest declares no contract requirements (requires = ...)");
  }
  return manifest;
}

std::string serialize_template_manifest(const TemplateManifest& manifest) {
  std::string out;
  out += "name = " + manifest.name + "\n";
  out += std::string("class = ") + to_string(manifest.template_class) + "\n";
  out += std::string("depth_tier = ") + to_string(manifest.depth_tier) + "\n";
  out += "entry_scene = " + manifest.entry_scene + "\n";
  out += "save_schema_version = " +
         std::to_string(manifest.save_schema_version) + "\n";
  for (const ContractRequirement& req : manifest.requirements) {
    out += std::string("requires = ") + to_string(req.iface) +
           ">=" + to_string(req.minimum) + "\n";
  }
  return out;
}

Status validate_template_manifest(const TemplateManifest& manifest) {
  if (manifest.requirements.empty()) {
    return Error{ErrorCode::InvalidArgument,
                 "template '" + manifest.name +
                     "' declares no contract requirements"};
  }
  for (const ContractRequirement& req : manifest.requirements) {
    const ContractVersion provider = engine_contract_version(req.iface);
    if (!contract_compatible(provider, req.minimum)) {
      return Error{ErrorCode::DependencyMissing,
                   std::string("template '") + manifest.name + "' requires " +
                       to_string(req.iface) + ">=" + to_string(req.minimum) +
                       " but engine provides " + to_string(provider)};
    }
  }
  return Status{};
}

}  // namespace wf::framework
