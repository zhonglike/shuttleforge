// M8 flagship ocean + volumetric-cloud sunset frame demo.
// Renders twice (determinism hash), numeric self-checks,
// writes PNG to argv[1]. CPU software render only; real GPU
// NOT_VERIFIED. Optional argv: [2]=wave_amp_scale
// [3]=foam_gain [4]=exposure [5]=field_offset_x
// [6]=field_offset_z [7]=width
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>

#include "weftforge/render/ocean_flagship.h"

using namespace wf::render;

int main(int argc, char** argv) {
  const std::string out =
      argc > 1 ? argv[1]
               : "docs/reports/m8-ocean-flagship-20261225/"
                 "m8_ocean_volumetric_flagship.png";
  OceanFlagshipParams prm;
  if (argc > 2) prm.wave_amp_scale = std::stof(argv[2]);
  if (argc > 3) prm.foam_gain = std::stof(argv[3]);
  if (argc > 4) prm.exposure = std::stof(argv[4]);
  if (argc > 6)
    prm.field_offset = {std::stof(argv[5]), 0.0f, std::stof(argv[6])};
  if (argc > 7) {
    prm.width = std::stoi(argv[7]);
    prm.height = prm.width * 9 / 16;
  }
  if (argc > 8) prm.samples_per_pixel = std::stoi(argv[8]);
  const bool single = argc > 9 && std::stoi(argv[9]) != 0;
  // argv[10] = raw tile output path (8K mode): stream tiles
  // to a raw RGB file instead of holding the whole frame.
  const std::string raw_out = argc > 10 ? argv[10] : "";

  int failures = 0;
  auto check = [&](bool ok, const char* name) {
    std::printf("check %-36s %s\n", name, ok ? "OK" : "FAIL");
    if (!ok) ++failures;
  };

  // Gerstner spectrum sanity: height range over a grid, and
  // fast height path agrees with OceanSpectrum::sample.
  {
    const auto spec =
        ocean_flagship_detail::flagship_spectrum(prm.wave_amp_scale);
    const ocean_flagship_detail::HeightField field(spec);
    float hmin = 1e9f, hmax = -1e9f, max_err = 0.0f;
    for (int iz = 0; iz < 40; ++iz)
      for (int ix = 0; ix < 40; ++ix) {
        const float x = -300.0f + ix * 15.0f;
        const float z = -600.0f + iz * 15.0f;
        const float h = field.height(x, z, prm.time_s, 10.0f);
        const float hs = spec.sample(x, z, prm.time_s).height_m;
        hmin = std::min(hmin, h);
        hmax = std::max(hmax, h);
        max_err = std::max(max_err, std::abs(h - hs));
      }
    std::printf("gerstner height range [%.3f, %.3f] amp_total=%.3f "
                "fast-vs-sample max_err=%.2e\n",
                hmin, hmax, field.amp_total, max_err);
    check(spec.valid() && spec.waves.size() == 8, "spectrum 8 waves valid");
    check(hmax - hmin > 0.8f && hmax <= field.amp_total + 1e-4f,
          "wave height range");
    check(max_err < 1e-4f, "height fast path matches sample");
  }
  // Fresnel monotonic toward grazing.
  check(schlick_fresnel(1.0f, 0.02f) < schlick_fresnel(0.3f, 0.02f) &&
            schlick_fresnel(0.3f, 0.02f) < schlick_fresnel(0.02f, 0.02f),
        "fresnel grazing monotonic");

  OceanFlagshipStats stats;
  SoftImage img;
  double tile_ms_total = 0.0;
  int tile_count = 0;
  std::uint64_t raw_fnv = 1469598103934665603ull;
  const auto t0 = std::chrono::steady_clock::now();
  if (!raw_out.empty()) {
    std::ofstream raw(raw_out, std::ios::binary);
    if (!raw) { std::printf("FAIL cannot open raw %s\n", raw_out.c_str()); return 1; }
    render_ocean_flagship_tiled(
        prm, &stats, [&](int tile_y0, const SoftImage& tile) {
          const auto tt0 = std::chrono::steady_clock::now();
          raw.write(reinterpret_cast<const char*>(tile.rgb.data()),
                    static_cast<std::streamsize>(tile.rgb.size()));
          raw.flush();
          for (std::uint8_t byte : tile.rgb) {
            raw_fnv ^= byte;
            raw_fnv *= 1099511628211ull;
          }
          ++tile_count;
          const double ms = std::chrono::duration<double, std::milli>(
                                std::chrono::steady_clock::now() - tt0)
                                .count();
          tile_ms_total += ms;
          std::printf("tile %d y0=%d h=%d fnv=%016llx\n", tile_count,
                      tile_y0, tile.height,
                      (unsigned long long)tile.fnv1a());
          std::fflush(stdout);
        });
    img.width = prm.width;
    img.height = prm.height;
  } else {
    img = render_ocean_flagship(prm, &stats);
  }
  const auto t1 = std::chrono::steady_clock::now();
  SoftImage img2;
  if (!single && raw_out.empty()) img2 = render_ocean_flagship(prm, nullptr);
  const auto t2 = std::chrono::steady_clock::now();
  const double ms1 =
      std::chrono::duration<double, std::milli>(t1 - t0).count();
  const double ms2 =
      std::chrono::duration<double, std::milli>(t2 - t1).count();
  const double npix = static_cast<double>(prm.width) * prm.height *
                      std::max(1, stats.samples_per_pixel);
  std::printf("render %dx%d cloud_march=%d light=%d threads=%d "
              "time=%.0f/%.0f ms\n",
              prm.width, prm.height, prm.march_steps, prm.light_steps,
              prm.threads, ms1, ms2);
  std::printf("density_samples=%llu light_samples=%llu height_samples=%llu\n",
              (unsigned long long)stats.density_samples,
              (unsigned long long)stats.light_samples,
              (unsigned long long)stats.height_samples);
  std::printf("cloud_pixels=%llu (%.1f%%) ocean_pixels=%llu (%.1f%%) "
              "foam_pixels=%llu mean_transmittance=%.4f\n",
              (unsigned long long)stats.cloud_pixels,
              100.0 * stats.cloud_pixels / npix,
              (unsigned long long)stats.ocean_pixels,
              100.0 * stats.ocean_pixels / npix,
              (unsigned long long)stats.foam_pixels,
              stats.mean_transmittance);
  std::printf("sand_pixels=%llu (%.1f%%) rock_pixels=%llu\n",
              (unsigned long long)stats.sand_pixels,
              100.0 * stats.sand_pixels / npix,
              (unsigned long long)stats.rock_pixels);
  std::printf("ocean height in frame [%.3f, %.3f] glitter near=%.1f "
              "away=%.1f ratio=%.2f\n",
              stats.ocean_height_min, stats.ocean_height_max,
              stats.glitter_near_sun, stats.glitter_away,
              stats.glitter_away > 0
                  ? stats.glitter_near_sun / stats.glitter_away
                  : 0.0);
  if (!raw_out.empty()) {
    std::printf("raw tiles=%d tile_write_ms=%.0f raw_fnv1a=%016llx\n",
                tile_count, tile_ms_total, (unsigned long long)raw_fnv);
  } else {
    std::printf("fnv1a=%016llx fnv1a2=%016llx\n",
                (unsigned long long)img.fnv1a(),
                (unsigned long long)img2.fnv1a());
    if (!single)
      check(img.fnv1a() == img2.fnv1a(), "deterministic double render");
  }
  check(stats.cloud_pixels > 40000, "clouds cover frame");
  check(stats.ocean_pixels > npix * 0.25 &&
            stats.ocean_pixels < npix * 0.70,
        "ocean fraction sane");
  check(stats.sand_pixels > npix * 0.03, "beach foreground present");
  check(stats.foam_pixels > 300, "crest foam present");
  check(stats.glitter_near_sun > stats.glitter_away * 2.0,
        "glitter path aligned to sun");

  if (!raw_out.empty()) {
    std::printf(failures ? "SELFTEST FAILURES=%d\n" : "SELFTEST ALL OK\n",
                failures);
    return failures ? 1 : 0;
  }
  int best = -1, bx = 0, by = 0;
  for (int y = 0; y < img.height; ++y)
    for (int x = 0; x < img.width; ++x) {
      const std::size_t i = static_cast<std::size_t>(y * img.width + x) * 3;
      const int lum = img.rgb[i] * 2 + img.rgb[i + 1] + img.rgb[i + 2] / 2;
      if (lum > best) { best = lum; bx = x; by = y; }
    }
  const std::size_t bi = static_cast<std::size_t>(by * img.width + bx) * 3;
  std::printf("brightest pixel at (%d,%d) rgb=%d,%d,%d\n", bx, by,
              img.rgb[bi], img.rgb[bi + 1], img.rgb[bi + 2]);
  check(img.rgb[bi] > 200 && img.rgb[bi] >= img.rgb[bi + 1] &&
            img.rgb[bi + 1] > img.rgb[bi + 2],
        "sun disk warm");
  check(bx < img.width / 2 && by > img.height / 6 &&
            by < img.height / 2,
        "sun disk position upper-left");

  const auto png = soft_encode_png(img);
  std::ofstream f(out, std::ios::binary);
  if (!f) {
    std::printf("FAIL cannot open %s\n", out.c_str());
    return 1;
  }
  f.write(reinterpret_cast<const char*>(png.data()),
          static_cast<std::streamsize>(png.size()));
  std::printf("wrote %s (%zu bytes)\n", out.c_str(), png.size());
  std::printf(failures ? "SELFTEST FAILURES=%d\n" : "SELFTEST ALL OK\n",
              failures);
  return failures ? 1 : 0;
}
