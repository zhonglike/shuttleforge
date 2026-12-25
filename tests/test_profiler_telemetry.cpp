// Profiler + telemetry/crash data-layer tests (2026-12-25).
// Deterministic injected clock; no network, no real user data,
// viewer compatibility and real-device numbers NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>

#include "weftforge/core/profiler_telemetry.h"

using namespace wf::diag;

namespace {
bool near(double a, double b, double eps = 1e-9) {
  return std::fabs(a - b) <= eps;
}
FrameProfiler manual_profiler(FrameProfiler::Config cfg = {}) {
  FrameProfiler p(cfg);
  p.set_manual_time_us(0.0);
  return p;
}
}  // namespace

TEST_CASE("profiler nested zones, budgets, counters, stats",
          "[profiler]") {
  FrameProfiler p = manual_profiler();
  p.set_budget_ms("render", 4.0);
  for (int frame = 0; frame < 20; ++frame) {
    REQUIRE(p.begin_frame() == ProfilerError::None);
    REQUIRE(p.begin_scope("frame") == ProfilerError::None);
    p.advance_manual_us(1000);  // 1ms
    REQUIRE(p.begin_scope("render") == ProfilerError::None);
    // render 3ms normally; last 3 frames 6ms so p95 (not just
    // max) exceeds the 4ms budget
    p.advance_manual_us(frame >= 17 ? 6000 : 3000);
    REQUIRE(p.begin_scope("shadow") == ProfilerError::None);
    p.advance_manual_us(500);
    REQUIRE(p.end_scope() == ProfilerError::None);
    REQUIRE(p.end_scope() == ProfilerError::None);
    REQUIRE(p.end_scope() == ProfilerError::None);
    p.add_counter("draw_calls", 120);
    p.add_counter("triangles", 50000);
    p.set_gauge("vram_mb", 512.0);
    REQUIRE(p.end_frame() == ProfilerError::None);
  }
  REQUIRE(p.frames().size() == 20);
  const FrameSummary& last = p.frames().back();
  REQUIRE(near(last.frame_ms, 7.5));
  REQUIRE(last.counters.at("draw_calls") == 120);
  REQUIRE(near(last.gauges.at("vram_mb"), 512.0));
  REQUIRE(last.over_budget_zones.size() == 1);
  REQUIRE(last.over_budget_zones[0] == "render");
  // Nesting depths recorded on the last frame.
  bool saw_depth2 = false;
  for (const ZoneRecord& z : p.last_frame_zones())
    if (z.name == "shadow") saw_depth2 = (z.depth == 2);
  REQUIRE(saw_depth2);
  // Zone stats: render present every frame, p95 over budget.
  bool checked = false;
  for (const ZoneStats& st : p.zone_stats()) {
    if (st.name == "render") {
      checked = true;
      REQUIRE(st.frames_present == 20);
      REQUIRE(near(st.min_ms, 3.5));
      REQUIRE(near(st.max_ms, 6.5));
      REQUIRE(st.p95_ms > 4.0);
      REQUIRE(st.over_budget);
    }
    if (st.name == "shadow") REQUIRE(!st.over_budget);
  }
  REQUIRE(checked);
  REQUIRE(near(p.frame_percentile_ms(0.5), 4.5));
  // Trace export shape.
  std::string trace = p.export_trace_json();
  REQUIRE(trace.find("\"ph\":\"X\"") != std::string::npos);
  REQUIRE(trace.find("\"name\":\"shadow\"") != std::string::npos);
  REQUIRE(trace.find("\"depth\":2") != std::string::npos);
}

TEST_CASE("profiler named errors and RAII zone", "[profiler]") {
  FrameProfiler p = manual_profiler();
  REQUIRE(p.begin_scope("x") == ProfilerError::NoOpenFrame);
  REQUIRE(p.end_frame() == ProfilerError::NoOpenFrame);
  REQUIRE(p.begin_frame() == ProfilerError::None);
  REQUIRE(p.begin_frame() == ProfilerError::FrameAlreadyOpen);
  REQUIRE(p.begin_scope("") == ProfilerError::InvalidName);
  REQUIRE(p.end_scope() == ProfilerError::ZoneStackEmpty);
  REQUIRE(p.begin_scope("open") == ProfilerError::None);
  REQUIRE(p.end_frame() == ProfilerError::ZonesStillOpen);
  REQUIRE(p.end_scope() == ProfilerError::None);
  {
    ScopedZone z(p, "raii");
    p.advance_manual_us(250);
  }
  REQUIRE(p.end_frame(16.0) == ProfilerError::None);
  REQUIRE(p.last_frame_zones().size() == 2);
  REQUIRE(near(p.frames().back().frame_ms, 16.0));
  // Overhead self-measurement returns a finite local number.
  double ns = measure_empty_zone_overhead_ns(2000);
  REQUIRE(std::isfinite(ns));
  REQUIRE(ns >= 0.0);
  INFO("empty zone overhead ns (this machine): " << ns);
}

TEST_CASE("frame ring eviction and spike capture window",
          "[profiler]") {
  FrameProfiler::Config cfg;
  cfg.frame_ring_capacity = 30;
  cfg.spike_threshold_ms = 50.0;
  cfg.spike_context_frames = 3;
  FrameProfiler p = manual_profiler(cfg);
  auto run_frame = [&p](double ms) {
    REQUIRE(p.begin_frame() == ProfilerError::None);
    REQUIRE(p.end_frame(ms) == ProfilerError::None);
  };
  for (int i = 0; i < 10; ++i) run_frame(16.0);
  run_frame(120.0);  // spike at index 10
  REQUIRE(p.spikes().empty());  // waiting for after-context
  for (int i = 0; i < 3; ++i) run_frame(16.0);
  REQUIRE(p.spikes().size() == 1);
  const SpikeCapture& cap = p.spikes()[0];
  REQUIRE(cap.spike_frame == 10);
  REQUIRE(near(cap.spike_ms, 120.0));
  REQUIRE(cap.window.size() == 7);  // 3 before + spike + 3 after
  REQUIRE(cap.window[3].index == 10);
  // Ring evicts oldest beyond capacity.
  for (int i = 0; i < 40; ++i) run_frame(16.0);
  REQUIRE(p.frames().size() == 30);
  REQUIRE(p.frames().front().index == 24);
}

TEST_CASE("telemetry validation, sensitive keys, redaction",
          "[telemetry]") {
  FrameProfiler p = manual_profiler();
  for (int i = 0; i < 10; ++i) {
    REQUIRE(p.begin_frame() == ProfilerError::None);
    REQUIRE(p.end_frame(10.0 + i) == ProfilerError::None);
  }
  TelemetryEvent e = make_frame_telemetry(
      "session_summary", "0.6.0", "linux-x86_64", 2, p,
      1500000000LL);
  REQUIRE(e.validate() == TelemetryError::None);
  REQUIRE(e.frame_p50_ms > 0.0);
  REQUIRE(e.frame_p99_ms >= e.frame_p95_ms);
  e.fields["scene"] = "saltflat";
  e.fields["save_path"] = "/home/alice/games/save1.json";
  e.fields["win_path"] = "C:\\Users\\bob\\AppData\\x.log";
  std::string json = e.to_json();
  REQUIRE(json.find("alice") == std::string::npos);
  REQUIRE(json.find("bob") == std::string::npos);
  REQUIRE(json.find("<redacted>") != std::string::npos);
  REQUIRE(json.find("saltflat") != std::string::npos);
  // Deterministic serialization.
  REQUIRE(e.to_json() == json);
  // Credential-looking keys rejected by name.
  for (const char* key :
       {"api_token", "Password", "client_secret", "session_id",
        "authorization", "aws_credential"}) {
    TelemetryEvent bad = e;
    bad.fields[key] = "x";
    std::string bad_key;
    REQUIRE(bad.validate(&bad_key) ==
            TelemetryError::SensitiveField);
    REQUIRE(bad_key == key);
  }
  TelemetryEvent missing;
  REQUIRE(missing.validate() == TelemetryError::MissingRequired);
  REQUIRE(redact_home_paths("<local-path>") ==
          "<local-path>");
  REQUIRE(redact_home_paths("/opt/engine/bin") == "/opt/engine/bin");
}

TEST_CASE("crash bundle serialize, verify, tamper, breadcrumbs",
          "[telemetry]") {
  BreadcrumbRing crumbs(3);
  crumbs.add("entered /home/dave/world");
  crumbs.add("loaded scene saltflat");
  crumbs.add("started capture");
  crumbs.add("resized window");  // evicts the first
  REQUIRE(crumbs.items().size() == 3);
  REQUIRE(crumbs.items()[0] == "loaded scene saltflat");

  CrashBundle b;
  b.signal_name = "SIGSEGV";
  b.breadcrumbs = crumbs.items();
  b.log_tail = {"[info] boot", "[warn] /home/dave/cache miss"};
  b.system_fields["os"] = "linux";
  b.system_fields["gpu"] = "unknown-not-verified";
  b.telemetry.event_name = "crash";
  b.telemetry.engine_version = "0.6.0";
  b.telemetry.platform = "linux-x86_64";
  REQUIRE(b.validate() == TelemetryError::None);
  std::string text = b.serialize();
  REQUIRE(verify_crash_bundle_text(text));
  REQUIRE(text.find("dave") == std::string::npos);
  REQUIRE(b.serialize() == text);  // deterministic
  std::string tampered = text;
  tampered[tampered.size() / 2] ^= 0x01;
  REQUIRE(!verify_crash_bundle_text(tampered));
  REQUIRE(!verify_crash_bundle_text("not a bundle"));
  // Sensitive system field rejected; empty cause rejected.
  CrashBundle bad = b;
  bad.system_fields["auth_token"] = "x";
  REQUIRE(bad.validate() == TelemetryError::SensitiveField);
  CrashBundle empty;
  empty.telemetry = b.telemetry;
  REQUIRE(empty.validate() == TelemetryError::MissingRequired);
}

TEST_CASE("upload queue backoff, retry cap, illegal transitions",
          "[telemetry]") {
  UploadQueue::Config cfg;
  cfg.base_backoff_s = 30.0;
  cfg.max_backoff_s = 200.0;
  cfg.max_attempts = 3;
  UploadQueue q(cfg);
  REQUIRE(q.enqueue("crash-1", 4096, 0.0) == UploadError::None);
  REQUIRE(q.enqueue("crash-1", 1, 0.0) == UploadError::DuplicateId);
  REQUIRE(q.due(0.0).size() == 1);
  REQUIRE(q.mark_success("crash-1") ==
          UploadError::IllegalTransition);
  REQUIRE(q.begin_attempt("nope", 0.0) == UploadError::UnknownId);
  REQUIRE(q.begin_attempt("crash-1", 0.0) == UploadError::None);
  REQUIRE(q.mark_failure("crash-1", 0.0) == UploadError::None);
  const UploadItem* it = q.find("crash-1");
  REQUIRE(it->state == UploadState::RetryWait);
  // Backoff: base 30 + deterministic jitter < 25%.
  REQUIRE(it->next_attempt_at_s >= 30.0);
  REQUIRE(it->next_attempt_at_s < 37.5);
  double retry_at = it->next_attempt_at_s;
  REQUIRE(q.due(retry_at - 1.0).empty());
  REQUIRE(q.begin_attempt("crash-1", retry_at - 1.0) ==
          UploadError::IllegalTransition);
  REQUIRE(q.begin_attempt("crash-1", retry_at) ==
          UploadError::None);
  REQUIRE(q.mark_failure("crash-1", retry_at) == UploadError::None);
  it = q.find("crash-1");
  // Second backoff doubles (60 + jitter), under cap.
  double second = it->next_attempt_at_s - retry_at;
  REQUIRE(second >= 60.0);
  REQUIRE(second < 75.0);
  REQUIRE(q.begin_attempt("crash-1", it->next_attempt_at_s) ==
          UploadError::None);
  REQUIRE(q.mark_failure("crash-1", 1000.0) == UploadError::None);
  REQUIRE(q.find("crash-1")->state ==
          UploadState::FailedPermanent);  // attempts == max
  // Success path on a fresh item; deterministic backoff values.
  UploadQueue q2(cfg);
  REQUIRE(q2.enqueue("crash-1", 4096, 0.0) == UploadError::None);
  REQUIRE(q2.begin_attempt("crash-1", 0.0) == UploadError::None);
  REQUIRE(q2.mark_failure("crash-1", 0.0) == UploadError::None);
  REQUIRE(near(q2.find("crash-1")->next_attempt_at_s, retry_at));
  REQUIRE(q.enqueue("tele-1", 512, 0.0) == UploadError::None);
  REQUIRE(q.begin_attempt("tele-1", 0.0) == UploadError::None);
  REQUIRE(q.mark_success("tele-1") == UploadError::None);
  REQUIRE(q.find("tele-1")->state == UploadState::Done);
}

TEST_CASE("quality advisor hysteresis, dwell, invalid samples",
          "[profiler]") {
  QualityAdvisor::Config cfg;
  cfg.initial_tier = 2;
  cfg.min_dwell_evals = 10;
  QualityAdvisor adv(cfg);
  // p95 well over target: downgrade once, then dwell blocks.
  QualityAdvice a = adv.evaluate(40.0, 33.3);
  REQUIRE(a.changed);
  REQUIRE(a.tier == 1);
  for (int i = 0; i < 9; ++i) {
    a = adv.evaluate(40.0, 33.3);
    REQUIRE(!a.changed);
    REQUIRE(a.tier == 1);  // already at min after dwell too
  }
  // Large headroom after dwell: upgrade one step only.
  a = adv.evaluate(10.0, 33.3);
  REQUIRE(a.changed);
  REQUIRE(a.tier == 2);
  // Inside hysteresis band: hold even after dwell.
  for (int i = 0; i < 15; ++i) a = adv.evaluate(30.0, 33.3);
  REQUIRE(!a.changed);
  REQUIRE(a.tier == 2);
  // Invalid samples hold and say so, never guess upward.
  a = adv.evaluate(-1.0, 33.3);
  REQUIRE(a.invalid_sample);
  REQUIRE(a.tier == 2);
  a = adv.evaluate(std::nan(""), 33.3);
  REQUIRE(a.invalid_sample);
  // Upgrade to max then stop.
  for (int i = 0; i < 15; ++i) a = adv.evaluate(10.0, 33.3);
  REQUIRE(a.tier == 3);
  for (int i = 0; i < 15; ++i) a = adv.evaluate(10.0, 33.3);
  REQUIRE(a.tier == 3);
  REQUIRE(!a.changed);
}
