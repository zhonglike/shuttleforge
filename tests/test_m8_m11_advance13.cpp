// M8-M11 advance thirteenth-cut tests (2026-12-25): M10
// dissolve+audio joint presentation report + JSON export,
// AICL panel live-row poll diff, M11 Model Forge
// .wmfproj pack interop validation (toy fixture,
// formal_assets_present stays 0). CPU software layer
// only; real GPU / vsync / audio device NOT_VERIFIED,
// carrier 0/4, template 0/7, READY NONE.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance13.h"

using namespace wf::milestone;

namespace {

DissolveDocument doc_ab() {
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
  DissolveTrack t;
  t.from_shot = "saltflat_wide";
  t.to_shot = "beach_anchor";
  t.keys = {{2.0, 0.0f}, {2.5, 0.35f}, {3.0, 1.0f}};
  doc.tracks = {t};
  return doc;
}

DissolveAlignResult run_sim(double drift_ppm) {
  DissolveAlignConfig cfg;
  cfg.initial_shot = "saltflat_wide";
  cfg.align.refresh_hz = 60.0;
  cfg.align.fps = 24.0;
  cfg.align.duration_s = 7.0;
  cfg.align.drift_ppm = drift_ppm;
  return simulate_dissolve_align(doc_ab(), cfg);
}

AiclPanelRow row(const std::string& id,
                 const std::string& status,
                 AiclPanelStatusClass cls,
                 const std::string& detail = "",
                 const std::string& error = "") {
  AiclPanelRow r;
  r.id = id;
  r.kind = id.rfind("pkg:", 0) == 0
               ? AiclPanelRowKind::Package
               : AiclPanelRowKind::Script;
  r.title = id.substr(id.find(':') + 1);
  r.status = status;
  r.status_class = cls;
  r.detail = detail;
  r.error = error;
  r.jump = aicl_parse_error_jump(error);
  return r;
}

// Stored-entry ZIP builder matching Model Forge zip_write
// shape (local file headers only are read by the engine
// validator; central directory appended for realism).
std::vector<std::uint8_t> make_wmfproj(
    const std::string& manifest,
    const std::string& project,
    std::uint16_t method = 0,
    bool include_manifest = true,
    bool include_project = true) {
  std::vector<std::uint8_t> out;
  auto put16 = [&out](std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v));
    out.push_back(static_cast<std::uint8_t>(v >> 8));
  };
  auto put32 = [&out](std::uint32_t v) {
    for (int i = 0; i < 4; ++i)
      out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
  };
  auto entry = [&](const std::string& name,
                   const std::string& body) {
    put32(0x04034b50u);
    put16(20); put16(0); put16(method);
    put16(0); put16(0x21);  // time/date fixed
    put32(0);               // crc (validator does not read)
    put32(static_cast<std::uint32_t>(body.size()));
    put32(static_cast<std::uint32_t>(body.size()));
    put16(static_cast<std::uint16_t>(name.size()));
    put16(0);
    out.insert(out.end(), name.begin(), name.end());
    out.insert(out.end(), body.begin(), body.end());
  };
  if (include_manifest) entry("manifest.json", manifest);
  if (include_project) entry("project.json", project);
  return out;
}

std::string toy_project(const std::string& name = "toy_rock",
                        const std::string& schema =
                            "wmf.project.v1") {
  return "{\"schema_version\":\"" + schema +
         "\",\"name\":\"" + name +
         "\",\"license\":{\"spdx\":\"CC0-1.0\","
         "\"commercial_use\":\"allowed\"},\"meshes\":[],"
         "\"materials\":[]}";
}

std::string toy_manifest(const std::string& project,
                         const std::string& name = "toy_rock",
                         const std::string& sha_override = "") {
  const std::string sha = sha_override.empty()
      ? formal_asset_sha256_hex(project)
      : sha_override;
  return "{\"format\":\"wmfproj\",\"schema_version\":"
         "\"wmf.project.v1\",\"project_name\":\"" + name +
         "\",\"content_sha256\":\"" + sha +
         "\",\"producer\":{\"name\":\"WEFT MODEL FORGE\","
         "\"version\":\"0.1.0\"},\"versions\":{"
         "\"knowledge_version\":\"kb-2026-12-10.1\","
         "\"skill_version\":\"1\",\"validation_rules_"
         "version\":\"1\"}}";
}

}  // namespace

TEST_CASE("advance13 M10 av presentation report",
          "[advance13][m10]") {
  const DissolveAlignResult sim = run_sim(0.0);
  REQUIRE(sim.ok());
  const AvPresentationReport r = av_presentation_report(sim);
  REQUIRE(r.ok());
  CHECK(r.ticks ==
        static_cast<std::int64_t>(sim.ticks.size()));
  CHECK(r.overall.count == r.ticks);
  CHECK(r.dissolve.count == sim.dissolve_ticks);
  CHECK(r.dissolve.count > 0);
  // Percentiles ordered and bounded by max (advance12:
  // per-tick max 41.67ms = 1 frame pulldown quantum).
  CHECK(r.overall.p50_abs_ms <= r.overall.p90_abs_ms);
  CHECK(r.overall.p90_abs_ms <= r.overall.p95_abs_ms);
  CHECK(r.overall.p95_abs_ms <= r.overall.p99_abs_ms);
  CHECK(r.overall.p99_abs_ms <= r.overall.max_abs_ms);
  CHECK(r.overall.max_abs_ms <= 41.68);
  CHECK(r.dissolve.max_abs_ms <= 41.68);
  // Histogram sums to count, both distributions.
  std::int64_t hsum = 0;
  for (std::int64_t n : r.overall.histogram) hsum += n;
  CHECK(hsum == r.overall.count);
  hsum = 0;
  for (std::int64_t n : r.dissolve.histogram) hsum += n;
  CHECK(hsum == r.dissolve.count);
  // First-presentation stats carried through (advance12
  // measured mean -12.32ms / max 16.67ms at zero drift).
  CHECK(r.dissolve_first_presentations == 23);
  CHECK(r.dissolve_first_offset_max_abs_ms <= 16.68);
  CHECK(r.dissolve_frames_skipped == 0);
  CHECK(r.source_hash == sim.hash);
  // Deterministic: same sim, same report hash + JSON.
  const AvPresentationReport r2 = av_presentation_report(sim);
  CHECK(r2.hash == r.hash);
  const std::string json =
      av_presentation_report_json(r, "zero-drift \"quoted\"");
  CHECK(json == av_presentation_report_json(r2,
                                            "zero-drift \"quoted\""));
  CHECK(json.find("\"format\":\"wf-av-presentation-report\"") !=
        std::string::npos);
  CHECK(json.find("\\\"quoted\\\"") != std::string::npos);
  CHECK(json.find("\"histogram_abs_ms\":[") !=
        std::string::npos);
  CHECK(json.find("\"dissolve_frames_skipped\":0") !=
        std::string::npos);
  // Drift changes the report hash.
  const AvPresentationReport rd =
      av_presentation_report(run_sim(5000.0));
  REQUIRE(rd.ok());
  CHECK(rd.hash != r.hash);
  // Failed / empty source: named refusal, error-only JSON.
  DissolveAlignResult bad;
  bad.error = "DISSOLVE_ALIGN_FPS_INVALID";
  const AvPresentationReport rb = av_presentation_report(bad);
  CHECK_FALSE(rb.ok());
  CHECK(rb.error ==
        "AV_REPORT_SOURCE_FAILED:DISSOLVE_ALIGN_FPS_INVALID");
  const std::string bad_json = av_presentation_report_json(rb);
  CHECK(bad_json.find("AV_REPORT_SOURCE_FAILED") !=
        std::string::npos);
  CHECK(bad_json.find("\"ticks\"") == std::string::npos);
  DissolveAlignResult empty;
  CHECK(av_presentation_report(empty).error ==
        "AV_REPORT_NO_TICKS");
}

TEST_CASE("advance13 AICL panel poll diff",
          "[advance13][aicl]") {
  AiclPanelPollDiffer differ;
  const std::vector<AiclPanelRow> snap1 = {
      row("pkg:game", "PARTIAL", AiclPanelStatusClass::Warn,
          "loaded=1/2", "BAD:hud.aicl:12:3"),
      row("script:good", "OK", AiclPanelStatusClass::Ok,
          "good.aicl v1 active"),
      row("script:old", "OK", AiclPanelStatusClass::Ok,
          "old.aicl v3 active"),
  };
  const AiclPanelPollDiff d1 = differ.poll(snap1);
  REQUIRE(d1.ok());
  CHECK(d1.sequence == 1);
  CHECK(d1.added.size() == 3);
  CHECK(d1.removed.empty());
  CHECK(d1.changed.empty());
  CHECK(d1.unchanged == 0);
  CHECK_FALSE(d1.empty());
  // Identical re-poll: empty diff, all unchanged.
  const AiclPanelPollDiff d2 = differ.poll(snap1);
  REQUIRE(d2.ok());
  CHECK(d2.sequence == 2);
  CHECK(d2.empty());
  CHECK(d2.unchanged == 3);
  // Hot-reload fix + removal + addition in one poll.
  const std::vector<AiclPanelRow> snap3 = {
      row("pkg:game", "ALL_LOADED", AiclPanelStatusClass::Ok,
          "loaded=2/2"),
      row("script:good", "OK", AiclPanelStatusClass::Ok,
          "good.aicl v1 active"),
      row("script:new", "OK", AiclPanelStatusClass::Ok,
          "new.aicl v1 active"),
  };
  const AiclPanelPollDiff d3 = differ.poll(snap3);
  REQUIRE(d3.ok());
  CHECK(d3.sequence == 3);
  REQUIRE(d3.added.size() == 1);
  CHECK(d3.added[0].id == "script:new");
  REQUIRE(d3.removed.size() == 1);
  CHECK(d3.removed[0] == "script:old");
  REQUIRE(d3.changed.size() == 1);
  CHECK(d3.changed[0].id == "pkg:game");
  const auto& fields = d3.changed[0].fields;
  CHECK(std::find(fields.begin(), fields.end(), "status") !=
        fields.end());
  CHECK(std::find(fields.begin(), fields.end(),
                  "status_class") != fields.end());
  CHECK(std::find(fields.begin(), fields.end(), "error") !=
        fields.end());
  CHECK(std::find(fields.begin(), fields.end(), "jump") !=
        fields.end());
  CHECK(d3.changed[0].before.jump.valid);
  CHECK_FALSE(d3.changed[0].after.jump.valid);
  CHECK(d3.unchanged == 1);
  CHECK(differ.tracked_rows() == 3);
  // Duplicate id: named refusal, snapshot/sequence intact.
  std::vector<AiclPanelRow> dup = snap3;
  dup.push_back(snap3[0]);
  const AiclPanelPollDiff dd = differ.poll(dup);
  CHECK_FALSE(dd.ok());
  CHECK(dd.error == "AICL_PANEL_DIFF_DUPLICATE_ROW:pkg:game");
  CHECK(differ.sequence() == 3);
  const AiclPanelPollDiff d4 = differ.poll(snap3);
  REQUIRE(d4.ok());
  CHECK(d4.sequence == 4);
  CHECK(d4.empty());
  // Empty id refused; reset diffs against empty again.
  CHECK(differ.poll({row("", "OK",
                         AiclPanelStatusClass::Ok)})
            .error == "AICL_PANEL_DIFF_EMPTY_ROW_ID");
  differ.reset();
  const AiclPanelPollDiff d5 = differ.poll(snap3);
  REQUIRE(d5.ok());
  CHECK(d5.sequence == 1);
  CHECK(d5.added.size() == 3);
  // Hash deterministic across identical differ histories.
  AiclPanelPollDiffer other;
  CHECK(other.poll(snap1).hash == d1.hash);
}

TEST_CASE("advance13 M11 wmfproj interop validation",
          "[advance13][m11]") {
  const std::string project = toy_project();
  const std::string manifest = toy_manifest(project);
  const WmfprojValidation v =
      validate_wmfproj(make_wmfproj(manifest, project));
  REQUIRE(v.ok());
  CHECK(v.project_name == "toy_rock");
  CHECK(v.schema_version == "wmf.project.v1");
  CHECK(v.producer_name == "WEFT MODEL FORGE");
  CHECK(v.producer_version == "0.1.0");
  CHECK(v.content_sha256 ==
        formal_asset_sha256_hex(project));
  CHECK(v.content_hash_verified);
  CHECK(v.entry_count == 2);
  CHECK(v.project_bytes == project.size());
  CHECK(v.formal_assets_present == 0);

  // Named refusals, each shape separately.
  CHECK(validate_wmfproj({}).error == "WMFPROJ_NOT_ZIP");
  CHECK(validate_wmfproj({'n', 'o', 'p', 'e'}).error ==
        "WMFPROJ_NOT_ZIP");
  std::vector<std::uint8_t> truncated =
      make_wmfproj(manifest, project);
  truncated.resize(truncated.size() - 5);
  CHECK(validate_wmfproj(truncated).error ==
        "WMFPROJ_ENTRY_TRUNCATED");
  CHECK(validate_wmfproj(make_wmfproj(manifest, project, 8))
            .error ==
        "WMFPROJ_UNSUPPORTED_METHOD:manifest.json:8");
  CHECK(validate_wmfproj(make_wmfproj(manifest, project, 0,
                                      false, true))
            .error == "WMFPROJ_MANIFEST_MISSING");
  CHECK(validate_wmfproj(make_wmfproj(manifest, project, 0,
                                      true, false))
            .error == "WMFPROJ_PROJECT_MISSING");
  // Tampered project body: hash mismatch named.
  CHECK(validate_wmfproj(make_wmfproj(
            manifest, toy_project("toy_rock2")))
            .error == "WMFPROJ_PROJECT_NAME_MISMATCH:"
                      "manifest=toy_rock project=toy_rock2");
  std::string tampered = project;
  tampered[tampered.size() - 2] = ' ';
  CHECK(validate_wmfproj(make_wmfproj(manifest, tampered))
            .error == "WMFPROJ_CONTENT_SHA_MISMATCH");
  // Bad sha shape / wrong format / missing field.
  CHECK(validate_wmfproj(make_wmfproj(
            toy_manifest(project, "toy_rock", "xyz"), project))
            .error == "WMFPROJ_CONTENT_SHA_NOT_HEX64");
  std::string wrong_format = manifest;
  wrong_format.replace(wrong_format.find("wmfproj"), 7,
                       "zipproj");
  CHECK(validate_wmfproj(make_wmfproj(wrong_format, project))
            .error == "WMFPROJ_FORMAT_NOT_WMFPROJ:zipproj");
  CHECK(validate_wmfproj(make_wmfproj("{\"format\":"
                                      "\"wmfproj\"}",
                                      project))
            .error ==
        "WMFPROJ_MANIFEST_FIELD_MISSING:schema_version");
  // Unsupported project schema (manifest sha recomputed so
  // only the schema gate can refuse).
  const std::string future =
      toy_project("toy_rock", "wmf.project.v2");
  CHECK(validate_wmfproj(make_wmfproj(
            toy_manifest(future), future))
            .error ==
        "WMFPROJ_PROJECT_SCHEMA_UNSUPPORTED:wmf.project.v2");
  // Every refusal keeps formal count at zero.
  CHECK(validate_wmfproj({}).formal_assets_present == 0);
}
