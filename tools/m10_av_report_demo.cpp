// M10 dissolve+audio joint presentation report demo
// (2026-12-25, thirteenth cut). Runs the advance12
// dissolve-align simulation (24fps content on a 60Hz
// vsync grid, audio master clock with optional drift)
// and prints the advance13 distribution report as JSON.
//
// Usage: m10_av_report_demo [drift_ppm] [duration_s]
// Build: g++ -std=c++20 -O1 -Wall -Wextra -I include
//          tools/m10_av_report_demo.cpp -o /tmp/m10_av_report
// Model only: real vsync / GPU / audio device
// NOT_VERIFIED.
#include <cstdio>
#include <cstdlib>

#include "weftforge/render/m8_m11_advance13.h"

using namespace wf::milestone;

int main(int argc, char** argv) {
  const double drift_ppm =
      argc > 1 ? std::atof(argv[1]) : 0.0;
  const double duration_s =
      argc > 2 ? std::atof(argv[2]) : 7.0;
  DissolveDocument doc;
  CameraCut hard0;
  hard0.at_s = 0.0;
  hard0.shot = "saltflat_wide";
  hard0.transition = CutTransition::Hard;
  doc.cuts = {hard0};
  CameraCut dis;
  dis.at_s = 2.0;
  dis.shot = "beach_anchor";
  dis.transition = CutTransition::Dissolve;
  dis.dissolve_s = 1.0;
  doc.cuts.push_back(dis);
  CameraCut hard5;
  hard5.at_s = 5.0;
  hard5.shot = "diamond";
  hard5.transition = CutTransition::Hard;
  doc.cuts.push_back(hard5);
  DissolveTrack track;
  track.from_shot = "saltflat_wide";
  track.to_shot = "beach_anchor";
  track.keys = {{2.0, 0.0f}, {2.5, 0.35f}, {3.0, 1.0f}};
  doc.tracks = {track};

  DissolveAlignConfig cfg;
  cfg.initial_shot = "saltflat_wide";
  cfg.align.refresh_hz = 60.0;
  cfg.align.fps = 24.0;
  cfg.align.drift_ppm = drift_ppm;
  cfg.align.duration_s = duration_s;
  const DissolveAlignResult sim =
      simulate_dissolve_align(doc, cfg);
  const AvPresentationReport report =
      av_presentation_report(sim);
  char label[96];
  std::snprintf(label, sizeof(label),
                "24fps@60Hz drift=%.0fppm duration=%.1fs",
                drift_ppm, duration_s);
  std::printf("%s\n",
              av_presentation_report_json(report, label)
                  .c_str());
  return report.ok() ? 0 : 1;
}
