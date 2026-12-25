// Skin render integration (B13-02). See header and
// docs/design/M7_SKIN_RENDER_CONTRACT.md.
#include "weftforge/framework/skin_render.h"

#include <algorithm>
#include <cmath>
#include <sstream>

#include "weftforge/core/filesystem.h"
#include "weftforge/core/serialization.h"

namespace wf::framework {
namespace {
Status bad(const std::string& m) {
  return make_error(ErrorCode::InvalidArgument, m);
}
std::uint64_t fnv1a(const std::uint8_t* data, std::size_t n) {
  std::uint64_t h = 1469598103934665603ull;
  for (std::size_t i = 0; i < n; ++i) {
    h ^= data[i];
    h *= 1099511628211ull;
  }
  return h;
}
float srgb_to_linear(float c) {
  return c <= 0.04045f ? c / 12.92f
                       : std::pow((c + 0.055f) / 1.055f, 2.4f);
}
float linear_to_srgb(float c) {
  c = std::max(0.0f, std::min(1.0f, c));
  return c <= 0.0031308f ? c * 12.92f
                         : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
}
// Minimal manifest field extraction for the frozen
// wf-skin v1 shape (flat tokens object). Unknown-token
// detection scans quoted keys inside the tokens object.
bool extract_string(const std::string& text, const std::string& key,
                    std::string* out) {
  const std::string needle = "\"" + key + "\"";
  std::size_t pos = text.find(needle);
  if (pos == std::string::npos) return false;
  pos = text.find(':', pos + needle.size());
  if (pos == std::string::npos) return false;
  pos = text.find('"', pos);
  if (pos == std::string::npos) return false;
  const std::size_t end = text.find('"', pos + 1);
  if (end == std::string::npos) return false;
  *out = text.substr(pos + 1, end - pos - 1);
  return true;
}
bool extract_number(const std::string& text, const std::string& key,
                    double* out) {
  const std::string needle = "\"" + key + "\"";
  std::size_t pos = text.find(needle);
  if (pos == std::string::npos) return false;
  pos = text.find(':', pos + needle.size());
  if (pos == std::string::npos) return false;
  try {
    std::size_t used = 0;
    *out = std::stod(text.substr(pos + 1), &used);
    return used > 0;
  } catch (...) {
    return false;
  }
}
Result<UiColor> parse_hex_color(const std::string& token,
                                const std::string& value) {
  auto hex = [](char c) -> int {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
  };
  if (value.size() != 7 || value[0] != '#')
    return make_error(ErrorCode::InvalidArgument,
                      "skin token not #RRGGBB: " + token);
  int v[6];
  for (int i = 0; i < 6; ++i) {
    v[i] = hex(value[1 + i]);
    if (v[i] < 0)
      return make_error(ErrorCode::InvalidArgument,
                        "skin token not #RRGGBB: " + token);
  }
  auto channel = [&](int i) {
    return srgb_to_linear(static_cast<float>(v[i] * 16 + v[i + 1]) /
                          255.0f);
  };
  return UiColor{channel(0), channel(2), channel(4), 1.0f};
}
const char* kTokens[] = {"palette.background", "palette.surface",
                         "palette.text",       "palette.accent",
                         "font.family",        "font.size_body",
                         "layout.corner_radius", "layout.spacing"};
}  // namespace

UiMaterial SkinRenderBinding::surface_material() const {
  UiMaterial m;
  m.kind = UiMaterialKind::Flat;
  m.tint = surface;
  m.corner_radius_px = corner_radius_px;
  m.border_width_px = 1.0f;
  m.border_color = accent;
  return m;
}

Result<SkinRenderBinding> bind_skin_manifest(
    const std::string& manifest_text, const std::string& source,
    const SkinBindOptions& options) {
  std::string schema;
  if (!extract_string(manifest_text, "schema", &schema) ||
      schema != "wf-skin v1")
    return bad("skin schema/version mismatch").error();
  std::string design_name;
  if (!extract_string(manifest_text, "design_template", &design_name))
    return bad("skin design_template missing").error();
  auto design = parse_design_template(design_name);
  if (!design.ok())
    return bad("skin design_template unknown: " + design_name).error();
  // Unknown-token rejection: every quoted key containing
  // a dot inside the manifest must be a frozen token.
  for (std::size_t i = 0; i < manifest_text.size(); ++i) {
    if (manifest_text[i] != '"') continue;
    const std::size_t end = manifest_text.find('"', i + 1);
    if (end == std::string::npos) break;
    const std::string key = manifest_text.substr(i + 1, end - i - 1);
    if (key.find('.') != std::string::npos) {
      bool known = false;
      for (const char* t : kTokens) known = known || key == t;
      // A value like a font file name also contains a
      // dot; only treat as key when followed by ':'.
      std::size_t after = manifest_text.find_first_not_of(
          " \t\r\n", end + 1);
      if (!known && after != std::string::npos &&
          manifest_text[after] == ':')
        return bad("skin token unknown: " + key).error();
    }
    i = end;
  }
  SkinRenderBinding binding;
  binding.design = design.value();
  binding.source = source;
  auto color = [&](const char* token, UiColor* out) -> Status {
    std::string value;
    if (!extract_string(manifest_text, token, &value))
      return bad(std::string("skin token missing: ") + token);
    auto parsed = parse_hex_color(token, value);
    if (!parsed.ok()) return parsed.error();
    *out = parsed.value();
    return ok_status();
  };
  if (auto s = color("palette.background", &binding.background); !s)
    return s.error();
  if (auto s = color("palette.surface", &binding.surface); !s)
    return s.error();
  if (auto s = color("palette.text", &binding.text); !s)
    return s.error();
  if (auto s = color("palette.accent", &binding.accent); !s)
    return s.error();
  if (ui_contrast_ratio(binding.text, binding.background) <
      options.min_text_contrast)
    return bad("skin text/background contrast below floor").error();
  if (!extract_string(manifest_text, "font.family",
                      &binding.font_family) ||
      binding.font_family.empty())
    return bad("skin token missing: font.family").error();
  if (std::find(options.known_fonts.begin(), options.known_fonts.end(),
                binding.font_family) == options.known_fonts.end())
    return bad("skin font not resolvable: " + binding.font_family).error();
  double number = 0;
  auto num = [&](const char* token, float* out, bool allow_zero) {
    if (!extract_number(manifest_text, token, &number))
      return bad(std::string("skin token missing: ") + token);
    if (!std::isfinite(number) || number < 0 ||
        (!allow_zero && number == 0))
      return bad(std::string("skin token invalid: ") + token);
    *out = static_cast<float>(number);
    return ok_status();
  };
  if (auto s = num("font.size_body", &binding.font_size_body_px,
                   false);
      !s)
    return s.error();
  if (auto s = num("layout.corner_radius", &binding.corner_radius_px,
                   true);
      !s)
    return s.error();
  if (auto s = num("layout.spacing", &binding.spacing_px, false); !s)
    return s.error();
  return binding;
}

SkinRenderBinding builtin_default_skin() {
  auto bound = bind_skin_manifest(
      R"({"schema":"wf-skin v1","design_template":"modern","tokens":{)"
      R"("palette.background":"#101418","palette.surface":"#1a2027",)"
      R"("palette.text":"#e8edf2","palette.accent":"#4da3ff",)"
      R"("font.family":"MiSans","font.size_body":14,)"
      R"("layout.corner_radius":8,"layout.spacing":8}})",
      "builtin:modern");
  return bound.value();
}

SkinRenderSession::SkinRenderSession()
    : binding_(builtin_default_skin()) {}

void SkinRenderSession::commit(SkinRenderBinding next) {
  binding_ = std::move(next);
  ++generation_;  // material/text/layout caches invalidate
  ++released_;    // previous binding resources released
}

Status SkinRenderSession::apply_manifest(
    const std::string& manifest_text, const std::string& source,
    const SkinBindOptions& options) {
  auto bound = bind_skin_manifest(manifest_text, source, options);
  if (!bound.ok()) return bound.error();  // retained, no commit
  commit(bound.value());
  return ok_status();
}

Status SkinRenderSession::fallback_default_skin(
    const std::string& reason) {
  if (reason.empty())
    return bad("skin fallback requires an explicit reason");
  commit(builtin_default_skin());
  ++fallbacks_;
  last_fallback_reason_ = reason;
  return ok_status();
}

std::vector<std::uint8_t> SkinRenderSession::serialize_state() const {
  BinaryWriter w;
  w.write_header(kStateMagic, kStateVersion);
  w.write_u32(static_cast<std::uint32_t>(binding_.design));
  for (UiColor c :
       {binding_.background, binding_.surface, binding_.text, binding_.accent}) {
    w.write_f64(c.r);
    w.write_f64(c.g);
    w.write_f64(c.b);
    w.write_f64(c.a);
  }
  w.write_string(binding_.font_family);
  w.write_f64(binding_.font_size_body_px);
  w.write_f64(binding_.corner_radius_px);
  w.write_f64(binding_.spacing_px);
  w.write_string(binding_.source);
  w.write_u64(generation_);
  w.write_u64(released_);
  w.write_u64(fallbacks_);
  w.write_string(last_fallback_reason_);
  w.finalize_with_crc();
  return w.bytes();
}

Status SkinRenderSession::restore_state(
    const std::vector<std::uint8_t>& bytes) {
  BinaryReader r(bytes);
  if (auto s = r.verify_crc(); !s) return s;
  auto header = r.read_header(kStateMagic, kStateVersion, kStateVersion);
  if (!header) return header.error();
  SkinRenderBinding next;
  auto design = r.read_u32();
  if (!design) return design.error();
  if (design.value() >= kDesignTemplateCount)
    return bad("skin state design template unknown");
  next.design = static_cast<DesignTemplate>(design.value());
  UiColor* colors[] = {&next.background, &next.surface, &next.text,
                       &next.accent};
  for (UiColor* c : colors) {
    double v[4];
    for (double& x : v) {
      auto got = r.read_f64();
      if (!got) return got.error();
      x = got.value();
      if (!std::isfinite(x) || x < 0.0 || x > 1.0)
        return bad("skin state color channel out of range");
    }
    *c = UiColor{static_cast<float>(v[0]), static_cast<float>(v[1]),
                 static_cast<float>(v[2]), static_cast<float>(v[3])};
  }
  auto font = r.read_string();
  if (!font) return font.error();
  if (font.value().empty()) return bad("skin state font missing");
  next.font_family = font.value();
  auto number = [&](float* out, bool allow_zero, const char* name) -> Status {
    auto got = r.read_f64();
    if (!got) return got.error();
    if (!std::isfinite(got.value()) || got.value() < 0 ||
        (!allow_zero && got.value() == 0))
      return bad(std::string("skin state invalid: ") + name);
    *out = static_cast<float>(got.value());
    return ok_status();
  };
  if (auto s = number(&next.font_size_body_px, false, "font.size_body"); !s)
    return s;
  if (auto s = number(&next.corner_radius_px, true, "layout.corner_radius");
      !s)
    return s;
  if (auto s = number(&next.spacing_px, true, "layout.spacing"); !s) return s;
  auto source = r.read_string();
  if (!source) return source.error();
  next.source = source.value();
  auto generation = r.read_u64();
  if (!generation) return generation.error();
  auto released = r.read_u64();
  if (!released) return released.error();
  auto fallbacks = r.read_u64();
  if (!fallbacks) return fallbacks.error();
  auto reason = r.read_string();
  if (!reason) return reason.error();
  if (!r.at_end()) return bad("skin state trailing bytes");
  if (ui_contrast_ratio(next.text, next.background) < 4.5f)
    return bad("skin state text/background contrast below floor");
  binding_ = std::move(next);
  generation_ = generation.value();
  released_ = released.value();
  fallbacks_ = fallbacks.value();
  last_fallback_reason_ = reason.value();
  return ok_status();
}

// Atomic write/read via the core helper (dedup
// 2026-12-17: temp+fsync+rename and read live in
// wf::fs, shared by all session persistence).
Status SkinRenderSession::save_state(const std::string& path) const {
  if (path.empty()) return bad("skin state path empty");
  return fs::write_binary_file_atomic(path, serialize_state());
}

Status SkinRenderSession::load_state(const std::string& path) {
  auto bytes = fs::read_binary_file(path);
  if (!bytes) return bytes.error();
  return restore_state(bytes.value());
}

Result<SkinHudPreview> render_skin_hud_preview(
    const SkinRenderBinding& binding, int width, int height,
    std::int64_t collected, std::int64_t total) {
  if (width < 16 || height < 16 || total < 0 || collected < 0 ||
      collected > total)
    return bad("skin hud preview arguments invalid").error();
  SkinHudPreview preview;
  preview.width = width;
  preview.height = height;
  preview.rgb.assign(static_cast<std::size_t>(width) * height * 3, 0);
  auto put = [&](int x, int y, UiColor c) {
    if (x < 0 || y < 0 || x >= width || y >= height) return;
    std::size_t i = (static_cast<std::size_t>(y) * width + x) * 3;
    preview.rgb[i] = static_cast<std::uint8_t>(
        linear_to_srgb(c.r) * 255.0f + 0.5f);
    preview.rgb[i + 1] = static_cast<std::uint8_t>(
        linear_to_srgb(c.g) * 255.0f + 0.5f);
    preview.rgb[i + 2] = static_cast<std::uint8_t>(
        linear_to_srgb(c.b) * 255.0f + 0.5f);
  };
  const int margin = static_cast<int>(binding.spacing_px);
  const int radius = static_cast<int>(binding.corner_radius_px);
  const int panel_x0 = margin, panel_y0 = margin;
  const int panel_x1 = width - margin, panel_y1 = height - margin;
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      UiColor c = binding.background;
      const bool in_panel = x >= panel_x0 && x < panel_x1 &&
                            y >= panel_y0 && y < panel_y1;
      // Rounded corners: outside the corner circle the
      // panel does not paint (background shows).
      bool corner_cut = false;
      if (in_panel && radius > 0) {
        const int cx = x < panel_x0 + radius ? panel_x0 + radius
                       : x >= panel_x1 - radius ? panel_x1 - radius - 1
                                                : x;
        const int cy = y < panel_y0 + radius ? panel_y0 + radius
                       : y >= panel_y1 - radius ? panel_y1 - radius - 1
                                                : y;
        const int dx = x - cx, dy = y - cy;
        corner_cut = dx * dx + dy * dy > radius * radius;
      }
      if (in_panel && !corner_cut) {
        const bool border = x == panel_x0 || y == panel_y0 ||
                            x == panel_x1 - 1 || y == panel_y1 - 1;
        c = border ? binding.accent : binding.surface;
      }
      put(x, y, c);
    }
  }
  // Text bar sized by body font (glyph rasterization is
  // text_layout's evidence, not claimed here).
  const int text_h = std::max(2, static_cast<int>(
                                     binding.font_size_body_px / 2));
  for (int y = panel_y0 + margin; y < panel_y0 + margin + text_h; ++y)
    for (int x = panel_x0 + margin; x < panel_x1 - margin; ++x)
      put(x, y, binding.text);
  // Scene progress pips: collected accent, rest surface
  // outlined by background gap.
  const int pip = std::max(4, margin);
  const int pip_y = panel_y1 - margin - pip;
  for (std::int64_t i = 0; i < total; ++i) {
    const int pip_x = panel_x0 + margin +
                      static_cast<int>(i) * (pip + margin);
    const UiColor c = i < collected ? binding.accent
                                    : binding.background;
    for (int y = pip_y; y < pip_y + pip; ++y)
      for (int x = pip_x; x < pip_x + pip; ++x) put(x, y, c);
  }
  preview.hash = fnv1a(preview.rgb.data(), preview.rgb.size());
  return preview;
}

const char* to_string(SkinEvidenceGrade grade) {
  switch (grade) {
    case SkinEvidenceGrade::CpuSoftware: return "cpu_software";
    case SkinEvidenceGrade::Gpu: return "gpu";
  }
  return "unknown";
}

SkinBaseMaterial skin_base_material(const SkinRenderBinding& binding) {
  SkinBaseMaterial m;
  m.albedo = binding.surface;
  m.accent = binding.accent;
  m.emissive = {binding.accent.r * 0.15f, binding.accent.g * 0.15f,
                binding.accent.b * 0.15f, 1.0f};
  // Frozen design-template material constants (contract
  // mapping table extension, B14-04): deep templates get
  // distinct finishes; standard templates share matte.
  switch (binding.design) {
    case DesignTemplate::Anime: m.roughness = 0.45f; m.metallic = 0.0f; break;
    case DesignTemplate::Modern: m.roughness = 0.35f; m.metallic = 0.1f; break;
    case DesignTemplate::SciFi: m.roughness = 0.25f; m.metallic = 0.6f; break;
    default: m.roughness = 0.7f; m.metallic = 0.0f; break;
  }
  m.grade = SkinEvidenceGrade::CpuSoftware;
  m.gpu_verified = false;
  return m;
}

Result<SkinStaticModelPreview> render_skin_static_model_preview(
    const SkinRenderBinding& binding, int width, int height,
    double yaw_radians) {
  if (width < 16 || height < 16 || !std::isfinite(yaw_radians))
    return bad("skin static model preview arguments invalid").error();
  const SkinBaseMaterial mat = skin_base_material(binding);
  SkinStaticModelPreview preview;
  preview.width = width;
  preview.height = height;
  preview.rgb.assign(static_cast<std::size_t>(width) * height * 3, 0);
  std::vector<double> depth(
      static_cast<std::size_t>(width) * height, 1e30);
  auto put = [&](int x, int y, UiColor c) {
    std::size_t i = (static_cast<std::size_t>(y) * width + x) * 3;
    preview.rgb[i] = static_cast<std::uint8_t>(
        linear_to_srgb(c.r) * 255.0f + 0.5f);
    preview.rgb[i + 1] = static_cast<std::uint8_t>(
        linear_to_srgb(c.g) * 255.0f + 0.5f);
    preview.rgb[i + 2] = static_cast<std::uint8_t>(
        linear_to_srgb(c.b) * 255.0f + 0.5f);
  };
  for (int y = 0; y < height; ++y)
    for (int x = 0; x < width; ++x) put(x, y, binding.background);

  // Unit cube static mesh: 6 faces, per-face normal,
  // top face uses accent trim, sides albedo, bottom dim.
  struct Face { double n[3]; double v[4][3]; int kind; };
  const double h = 0.5;
  const Face faces[6] = {
      {{0, 1, 0}, {{-h, h, -h}, {h, h, -h}, {h, h, h}, {-h, h, h}}, 1},
      {{0, -1, 0}, {{-h, -h, h}, {h, -h, h}, {h, -h, -h}, {-h, -h, -h}}, 2},
      {{0, 0, 1}, {{-h, -h, h}, {h, -h, h}, {h, h, h}, {-h, h, h}}, 0},
      {{0, 0, -1}, {{h, -h, -h}, {-h, -h, -h}, {-h, h, -h}, {h, h, -h}}, 0},
      {{1, 0, 0}, {{h, -h, h}, {h, -h, -h}, {h, h, -h}, {h, h, h}}, 0},
      {{-1, 0, 0}, {{-h, -h, -h}, {-h, -h, h}, {-h, h, h}, {-h, h, -h}}, 0},
  };
  const double cy = std::cos(yaw_radians), sy = std::sin(yaw_radians);
  const double pitch = 0.6;  // fixed presentation tilt
  const double cp = std::cos(pitch), sp = std::sin(pitch);
  auto project = [&](double x, double y, double z, double& sx,
                     double& syy, double& sz) {
    const double rx = x * cy + z * sy;
    const double rz = -x * sy + z * cy;
    const double ry = y * cp - rz * sp;
    sz = y * sp + rz * cp;
    const double scale = std::min(width, height) * 0.55;
    sx = width / 2.0 + rx * scale;
    syy = height / 2.0 - ry * scale;
  };
  // Fixed directional light, normalized-ish.
  const double lx = 0.4, ly = 0.8, lz = 0.45;
  const double llen = std::sqrt(lx * lx + ly * ly + lz * lz);
  for (const Face& f : faces) {
    // Rotate normal the same way (yaw then pitch).
    const double nx0 = f.n[0] * cy + f.n[2] * sy;
    const double nz0 = -f.n[0] * sy + f.n[2] * cy;
    const double ny0 = f.n[1] * cp - nz0 * sp;
    const double nz1 = f.n[1] * sp + nz0 * cp;
    if (nz1 <= 0.0) continue;  // backface cull
    const double ndl = std::max(
        0.0, (nx0 * lx + ny0 * ly + nz1 * lz) / llen);
    const double shade = 0.25 + 0.75 * ndl * (1.0 - 0.5 * mat.roughness);
    UiColor base = f.kind == 1 ? mat.accent : mat.albedo;
    if (f.kind == 2) base = {base.r * 0.4f, base.g * 0.4f,
                             base.b * 0.4f, 1.0f};
    UiColor c{static_cast<float>(base.r * shade + mat.emissive.r),
              static_cast<float>(base.g * shade + mat.emissive.g),
              static_cast<float>(base.b * shade + mat.emissive.b), 1.0f};
    double px[4], py[4], pz[4];
    for (int i = 0; i < 4; ++i)
      project(f.v[i][0], f.v[i][1], f.v[i][2], px[i], py[i], pz[i]);
    const int tris[2][3] = {{0, 1, 2}, {0, 2, 3}};
    for (const auto& tri : tris) {
      ++preview.triangles_drawn;
      const double x0 = px[tri[0]], y0 = py[tri[0]];
      const double x1 = px[tri[1]], y1 = py[tri[1]];
      const double x2 = px[tri[2]], y2 = py[tri[2]];
      const double area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
      if (std::abs(area) < 1e-9) continue;
      const int minx = std::max(0, static_cast<int>(std::floor(
                                       std::min({x0, x1, x2}))));
      const int maxx = std::min(width - 1, static_cast<int>(std::ceil(
                                                std::max({x0, x1, x2}))));
      const int miny = std::max(0, static_cast<int>(std::floor(
                                       std::min({y0, y1, y2}))));
      const int maxy = std::min(height - 1, static_cast<int>(std::ceil(
                                                 std::max({y0, y1, y2}))));
      for (int y = miny; y <= maxy; ++y) {
        for (int x = minx; x <= maxx; ++x) {
          const double w0 = ((x1 - x) * (y2 - y) - (x2 - x) * (y1 - y)) / area;
          const double w1 = ((x2 - x) * (y0 - y) - (x0 - x) * (y2 - y)) / area;
          const double w2 = 1.0 - w0 - w1;
          if (w0 < 0.0 || w1 < 0.0 || w2 < 0.0) continue;
          const double z = w0 * pz[tri[0]] + w1 * pz[tri[1]] +
                           w2 * pz[tri[2]];
          std::size_t di = static_cast<std::size_t>(y) * width + x;
          if (z >= depth[di]) continue;
          if (depth[di] > 1e29) ++preview.pixels_covered;
          depth[di] = z;
          put(x, y, c);
        }
      }
    }
  }
  preview.hash = fnv1a(preview.rgb.data(), preview.rgb.size());
  preview.grade = SkinEvidenceGrade::CpuSoftware;
  preview.gpu_verified = false;
  return preview;
}

Result<SkinSkeletalPreview> render_skin_skeletal_preview(
    const SkinRenderBinding& binding, int width, int height,
    double phase_radians) {
  if (width < 16 || height < 16 || !std::isfinite(phase_radians))
    return bad("skin skeletal preview arguments invalid").error();
  const SkinBaseMaterial mat = skin_base_material(binding);
  SkinSkeletalPreview preview;
  preview.width = width;
  preview.height = height;
  preview.rgb.assign(static_cast<std::size_t>(width) * height * 3, 0);
  auto put = [&](int x, int y, UiColor c) {
    if (x < 0 || y < 0 || x >= width || y >= height) return;
    std::size_t i = (static_cast<std::size_t>(y) * width + x) * 3;
    preview.rgb[i] = static_cast<std::uint8_t>(
        linear_to_srgb(c.r) * 255.0f + 0.5f);
    preview.rgb[i + 1] = static_cast<std::uint8_t>(
        linear_to_srgb(c.g) * 255.0f + 0.5f);
    preview.rgb[i + 2] = static_cast<std::uint8_t>(
        linear_to_srgb(c.b) * 255.0f + 0.5f);
  };
  for (int y = 0; y < height; ++y)
    for (int x = 0; x < width; ++x) put(x, y, binding.background);

  // FK in the sagittal plane (x forward, y up), root
  // at origin; lateral offsets separate L/R limbs.
  struct Joint { double x, y, z; };
  const double ph = phase_radians;
  const double swing = std::sin(ph) * 0.55;
  auto limb = [&](double hip_x, double hip_y, double z,
                  double a1, double len1, double bend, double len2,
                  Joint& mid, Joint& end) {
    // a1 from straight-down, positive forward.
    mid = {hip_x + std::sin(a1) * len1, hip_y - std::cos(a1) * len1, z};
    const double a2 = a1 - bend;
    end = {mid.x + std::sin(a2) * len2, mid.y - std::cos(a2) * len2, z};
  };
  const Joint root{0.0, 0.0, 0.0};
  const Joint spine{0.03 * std::sin(ph * 2.0), 0.42, 0.0};
  const Joint head{spine.x + 0.02, 0.78, 0.0};
  Joint sh_l{spine.x, 0.36, 0.22}, sh_r{spine.x, 0.36, -0.22};
  Joint el_l, ha_l, el_r, ha_r, kn_l, ft_l, kn_r, ft_r;
  // Arms swing opposite to same-side legs; elbows bend.
  limb(sh_l.x, sh_l.y, sh_l.z, -swing, 0.30,
       0.5 + 0.3 * std::sin(ph), 0.28, el_l, ha_l);
  limb(sh_r.x, sh_r.y, sh_r.z, swing, 0.30,
       0.5 - 0.3 * std::sin(ph), 0.28, el_r, ha_r);
  const Joint hip_l{0.0, -0.02, 0.11}, hip_r{0.0, -0.02, -0.11};
  limb(hip_l.x, hip_l.y, hip_l.z, swing, 0.44,
       std::max(0.0, -std::sin(ph)) * 0.9, 0.44, kn_l, ft_l);
  limb(hip_r.x, hip_r.y, hip_r.z, -swing, 0.44,
       std::max(0.0, std::sin(ph)) * 0.9, 0.44, kn_r, ft_r);
  const Joint joints[] = {root, spine, head, sh_l, el_l, ha_l,
                          sh_r, el_r, ha_r, hip_l, kn_l, ft_l,
                          hip_r, kn_r, ft_r};
  preview.joints = 15;
  struct Bone { int a, b; int kind; };  // kind 0 albedo 1 accent
  const Bone bones[] = {{0, 1, 0}, {1, 2, 1}, {1, 3, 0}, {3, 4, 0},
                        {4, 5, 1}, {1, 6, 0}, {6, 7, 0}, {7, 8, 1},
                        {0, 9, 0}, {9, 10, 0}, {10, 11, 1},
                        {0, 12, 0}, {12, 13, 0}, {13, 14, 1}};
  const double scale = std::min(width, height) * 0.52;
  auto project = [&](const Joint& j, double& sx, double& sy) {
    // Slight yaw so L/R limbs separate on screen.
    const double rx = j.x * 0.92 + j.z * 0.39;
    sx = width / 2.0 + rx * scale;
    sy = height / 2.0 - j.y * scale;
  };
  std::vector<char> covered(
      static_cast<std::size_t>(width) * height, 0);
  auto disc = [&](double cx, double cy, double r, UiColor c) {
    const int x0 = static_cast<int>(std::floor(cx - r));
    const int x1 = static_cast<int>(std::ceil(cx + r));
    const int y0 = static_cast<int>(std::floor(cy - r));
    const int y1 = static_cast<int>(std::ceil(cy + r));
    for (int y = y0; y <= y1; ++y)
      for (int x = x0; x <= x1; ++x) {
        const double dx = x - cx, dy = y - cy;
        if (dx * dx + dy * dy > r * r) continue;
        if (x >= 0 && y >= 0 && x < width && y < height &&
            !covered[static_cast<std::size_t>(y) * width + x]) {
          covered[static_cast<std::size_t>(y) * width + x] = 1;
          ++preview.pixels_covered;
        }
        put(x, y, c);
      }
  };
  const double bone_r = std::max(2.0, scale * 0.045);
  for (const Bone& b : bones) {
    double ax, ay, bx, by;
    project(joints[b.a], ax, ay);
    project(joints[b.b], bx, by);
    UiColor base = b.kind == 1 ? mat.accent : mat.albedo;
    const double shade = 0.55 + 0.45 * (1.0 - 0.5 * mat.roughness);
    UiColor c{static_cast<float>(base.r * shade + mat.emissive.r),
              static_cast<float>(base.g * shade + mat.emissive.g),
              static_cast<float>(base.b * shade + mat.emissive.b),
              1.0f};
    const double len = std::sqrt((bx - ax) * (bx - ax) +
                                 (by - ay) * (by - ay));
    const int steps = std::max(1, static_cast<int>(len));
    for (int i = 0; i <= steps; ++i) {
      const double t = static_cast<double>(i) / steps;
      disc(ax + (bx - ax) * t, ay + (by - ay) * t, bone_r, c);
    }
    ++preview.bones_drawn;
  }
  // Joint discs in text color on top; head larger.
  for (int i = 0; i < 15; ++i) {
    double sx, sy;
    project(joints[i], sx, sy);
    disc(sx, sy, i == 2 ? bone_r * 2.2 : bone_r * 0.9, binding.text);
  }
  preview.hash = fnv1a(preview.rgb.data(), preview.rgb.size());
  preview.grade = SkinEvidenceGrade::CpuSoftware;
  preview.gpu_verified = false;
  return preview;
}

}  // namespace wf::framework
