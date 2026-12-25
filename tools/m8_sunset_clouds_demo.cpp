// M8 sunset volumetric-cloud reference frame demo.
// Renders 960x540 twice (determinism hash check), runs small
// numeric self-checks, writes PNG to argv[1].
// CPU software render only; real GPU NOT_VERIFIED.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>

#include "weftforge/render/volumetric_sunset.h"

using namespace wf::render;

int main(int argc, char** argv) {
  const std::string out =
      argc > 1 ? argv[1]
               : "docs/reports/m8-sunset-20261225/"
                 "m8_sunset_volumetric_clouds.png";
  SunsetCloudParams prm;
  if (argc > 2) prm.coverage = std::stof(argv[2]);
  if (argc > 3) prm.density_scale = std::stof(argv[3]);
  if (argc > 6) prm.field_offset = {std::stof(argv[4]), 0.0f, std::stof(argv[5])};
  if (argc > 6) { prm.width = std::stoi(argv[6]); prm.height = prm.width * 9 / 16; }

  // --- numeric self-checks ---
  int failures = 0;
  auto check = [&](bool ok, const char* name) {
    std::printf("check %-34s %s\n", name, ok ? "OK" : "FAIL");
    if (!ok) ++failures;
  };
  // Density range over a coarse 3D grid inside the slab.
  float dmin = 1e9f, dmax = -1e9f;
  int nonzero = 0, total = 0;
  for (int iz = 0; iz < 24; ++iz)
    for (int iy = 0; iy < 10; ++iy)
      for (int ix = 0; ix < 24; ++ix) {
        const wf::Vec3 p{-1400.0f + ix * 120.0f,
                         prm.cloud_base_m + (iy + 0.5f) * 28.0f,
                         -2600.0f + iz * 110.0f};
        const float d = sunset_detail::cloud_density(p, prm);
        dmin = std::min(dmin, d);
        dmax = std::max(dmax, d);
        if (d > 0.01f) ++nonzero;
        ++total;
      }
  std::printf("density grid min=%.4f max=%.4f nonzero=%d/%d\n", dmin, dmax,
              nonzero, total);
  check(dmin >= 0.0f && dmax <= prm.density_scale + 1e-6f, "density range");
  check(nonzero > total / 20 && nonzero < total * 9 / 10, "density coverage");
  // Density is zero outside the slab.
  check(sunset_detail::cloud_density({0, prm.cloud_base_m - 10, -500}, prm) ==
            0.0f,
        "below slab zero");
  check(sunset_detail::cloud_density({0, prm.cloud_top_m + 10, -500}, prm) ==
            0.0f,
        "above slab zero");
  // Light transmittance decreases monotonically with density scale.
  const wf::Vec3 sun = wf::Vec3{-0.24f, 0.063f, -0.97f}.normalized();
  float prev = 2.0f;
  bool mono = true;
  for (float s : {0.0f, 0.5f, 1.0f, 2.0f}) {
    SunsetCloudParams q = prm;
    q.density_scale = s;
    float acc = 0.0f;
    int n = 0;
    for (int i = 0; i < 40; ++i) {
      const wf::Vec3 p{-600.0f + i * 31.0f, 360.0f, -900.0f - i * 17.0f};
      acc += sunset_detail::light_transmittance(p, sun, q, nullptr);
      ++n;
    }
    const float mean = acc / n;
    std::printf("light T density_scale=%.1f mean=%.4f\n", s, mean);
    if (mean > prev + 1e-6f) mono = false;
    prev = mean;
  }
  check(mono, "light transmittance monotonic");

  // --- render twice, hash must match ---
  SunsetCloudStats stats;
  const auto t0 = std::chrono::steady_clock::now();
  SoftImage img = render_sunset_volumetric(prm, &stats);
  const auto t1 = std::chrono::steady_clock::now();
  SoftImage img2 = render_sunset_volumetric(prm, nullptr);
  const auto t2 = std::chrono::steady_clock::now();
  const double ms1 =
      std::chrono::duration<double, std::milli>(t1 - t0).count();
  const double ms2 =
      std::chrono::duration<double, std::milli>(t2 - t1).count();
  std::printf("render %dx%d march=%d light=%d threads=%d time=%.0f/%.0f ms\n",
              prm.width, prm.height, prm.march_steps, prm.light_steps,
              prm.threads, ms1, ms2);
  std::printf("density_samples=%llu light_samples=%llu cloud_pixels=%llu "
              "mean_transmittance=%.4f\n",
              (unsigned long long)stats.density_samples,
              (unsigned long long)stats.light_samples,
              (unsigned long long)stats.cloud_pixels,
              stats.mean_transmittance);
  std::printf("fnv1a=%016llx fnv1a2=%016llx\n",
              (unsigned long long)img.fnv1a(),
              (unsigned long long)img2.fnv1a());
  check(img.fnv1a() == img2.fnv1a(), "deterministic double render");
  check(stats.cloud_pixels > 20000, "clouds cover frame");

  // Sun disk: brightest pixel should be warm and near sun azimuth
  // (left of centre, above horizon row ~55% height).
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
  check(img.rgb[bi] > 200 && img.rgb[bi] > img.rgb[bi + 2], "sun disk warm");
  check(bx < img.width / 2 && by > img.height / 4 &&
            by < img.height * 3 / 4,
        "sun disk position");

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
