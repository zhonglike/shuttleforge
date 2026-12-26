// Seventy-first cut B group: editor step 21 data
// layers -- telemetry / crash panel data (opt-in
// default off, category sampling / retention,
// sensitive property keys refused by name without
// storing or echoing them, crash-report spec and
// draft checks, collected=false uploaded=false),
// hot-update panel data (semver, delta manifest
// checksum, rollback point, apply window / restart
// flag, missing signature refused by name,
// applied=false), mod panel data (manifest checks,
// dependency topology / missing / version conflict
// refused by name, deterministic load order,
// deny-by-default permissions, loaded=false). Each
// panel serialises deterministically and
// deserialises strictly and transactionally. Own
// main, single TU, header-only. Real-window GUI /
// real collection / real upload / real download /
// real hot update / real mod loading NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party -O0
//   -Wall -Wextra tests/test_editor71.cpp
//   -o ~/.cache/wf71/t71editor
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_hotreload71.h"
#include "weftforge/editor/editor_mod71.h"
#include "weftforge/editor/editor_telemetry71.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, from.size(), to);
  return text;
}
const float kNan = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// ---- Telemetry ---------------------------------------------
namespace tel = wf::editor::telemetry71;

void test_telemetry_defaults() {
  check(!tel::kRealWindowVerified &&
            !tel::kRealCollectionVerified &&
            !tel::kRealUploadVerified,
        "telemetry caliber flags false");
  const tel::TelemetryPanel panel = tel::default_panel();
  check(tel::validate_panel(panel).empty(),
        "default telemetry panel valid");
  check(!panel.collected && !panel.uploaded,
        "default collected uploaded false");
  check(!panel.consent.opt_in &&
            !panel.consent.crash_reports_opt_in &&
            !panel.consent.share_anonymous_id,
        "opt-in defaults off");
  const tel::TelemetryReport report = tel::report_telemetry(panel);
  check(report.ok() && !report.collected && !report.uploaded,
        "telemetry report plain caliber");
  check(report.category_count == 6 &&
            report.enabled_category_count == 5 &&
            report.event_count == 2 && report.crash_enabled,
        "telemetry report counts");
  check(report.effective_category_count == 0,
        "no effective categories before opt-in");
  check(report.max_retention_days == 180,
        "telemetry max retention");
  check(contains(tel::describe_panel(panel), "collected=false") &&
            contains(tel::describe_panel(panel),
                     "uploaded=false") &&
            contains(tel::describe_panel(panel), "opt_in=false") &&
            contains(tel::describe_panel(panel), "NOT_VERIFIED"),
        "telemetry describe plain caliber");
  check(contains(tel::record_event(panel, "session_started"),
                 "TelemetryCollectionRefused") &&
            contains(tel::record_event(panel, "session_started"),
                     "collected=false"),
        "record refused named");
  check(contains(tel::upload_reports(panel),
                 "TelemetryUploadRefused") &&
            contains(tel::upload_reports(panel),
                     "uploaded=false"),
        "upload refused named");
  tel::TelemetryPanel opted = panel;
  tel::ConsentSettings consent;
  consent.opt_in = true;
  consent.crash_reports_opt_in = true;
  consent.share_anonymous_id = true;
  check(tel::set_consent(&opted, consent).empty() &&
            tel::report_telemetry(opted)
                    .effective_category_count == 5,
        "opt-in makes categories effective");
  check(contains(tel::record_event(opted, "session_started"),
                 "TelemetryCollectionRefused"),
        "record still refused after opt-in");
}

void test_telemetry_consent_and_categories() {
  tel::TelemetryPanel panel = tel::default_panel();
  const tel::TelemetryPanel before = panel;
  tel::ConsentSettings bad;
  bad.crash_reports_opt_in = true;
  check(contains(tel::set_consent(&panel, bad),
                 "TelemetryCrashOptInWithoutOptIn") &&
            panel == before,
        "crash opt-in without opt-in refused transactional");
  bad = tel::ConsentSettings{};
  bad.share_anonymous_id = true;
  check(contains(tel::set_consent(&panel, bad),
                 "TelemetryAnonymousIdWithoutOptIn") &&
            panel == before,
        "anonymous id without opt-in refused transactional");
  tel::CategoryRule rule;
  rule.category = tel::EventCategory::Editor;
  rule.enabled = true;
  rule.sample_rate = 0.5f;
  rule.retention_days = 400;
  check(contains(tel::set_category(&panel, rule),
                 "TelemetryRetentionOutOfRange") &&
            panel == before,
        "retention over limit refused transactional");
  rule.retention_days = 0;
  check(contains(tel::set_category(&panel, rule),
                 "TelemetryRetentionOutOfRange"),
        "retention zero refused");
  rule.retention_days = 30;
  rule.sample_rate = 1.5f;
  check(contains(tel::set_category(&panel, rule),
                 "TelemetrySampleRateOutOfRange"),
        "sample rate over one refused");
  rule.sample_rate = kNan;
  check(contains(tel::set_category(&panel, rule),
                 "TelemetrySampleRateOutOfRange"),
        "sample rate nan refused");
  rule.sample_rate = kInf;
  check(contains(tel::set_category(&panel, rule),
                 "TelemetrySampleRateOutOfRange"),
        "sample rate inf refused");
  rule.sample_rate = 0.0f;
  check(contains(tel::set_category(&panel, rule),
                 "TelemetryEnabledCategoryZeroSample"),
        "enabled zero sample refused");
  rule.enabled = false;
  rule.sample_rate = 0.25f;
  check(contains(tel::set_category(&panel, rule),
                 "TelemetryDisabledCategorySamples") &&
            panel == before,
        "disabled category sampling refused transactional");
  rule.enabled = true;
  rule.sample_rate = 0.5f;
  check(tel::set_category(&panel, rule).empty() &&
            panel.find_category(tel::EventCategory::Editor)
                    ->enabled,
        "editor category enables cleanly");
  panel = before;
  tel::CategoryRule crash;
  crash.category = tel::EventCategory::Crash;
  crash.enabled = true;
  crash.sample_rate = 0.5f;
  crash.retention_days = 180;
  check(contains(tel::set_category(&panel, crash),
                 "TelemetryCrashSampleRateNotFull") &&
            panel == before,
        "crash sampling below full refused transactional");
  crash.enabled = false;
  crash.sample_rate = 0.0f;
  check(contains(tel::set_category(&panel, crash),
                 "TelemetryCrashSpecWithoutCrashCategory") &&
            panel == before,
        "crash category off under crash spec refused");
}

void test_telemetry_sensitive_keys() {
  const char* sensitive[] = {
      "password",       "user_password_hash", "passwd_field",
      "auth_token",     "token",              "client_secret",
      "api_key",        "private_key",        "session_id",
      "cookie_value",   "credential_id",      "apikey",
      "user_pin",       "ssn_last4"};
  for (const char* key : sensitive)
    check(tel::is_sensitive_key(key), "sensitive key detected");
  const char* clean[] = {"level_id", "duration_sec",
                         "keyboard_layout", "platform_kind",
                         "build_channel", "monkey_count",
                         "won", "frame_ms"};
  for (const char* key : clean)
    check(!tel::is_sensitive_key(key), "clean key passes");
  tel::TelemetryPanel panel = tel::default_panel();
  const tel::TelemetryPanel before = panel;
  tel::EventSchema event;
  event.event_id = "login_attempt";
  event.category = tel::EventCategory::Session;
  event.property_keys = {"result", "user_password_hash"};
  const std::string err = tel::add_event(&panel, event);
  check(contains(err, "TelemetrySensitiveKeyRefused") &&
            contains(err, "sensitive_kind=password") &&
            contains(err, "stored=false") &&
            contains(err, "echoed=false"),
        "sensitive key refused by name");
  check(!contains(err, "user_password_hash") &&
            !contains(err, "_hash"),
        "sensitive key not echoed back");
  check(panel == before &&
            panel.find_event("login_attempt") == nullptr,
        "sensitive event not stored transactional");
  event.property_keys = {"api_token", "result"};
  const std::string err2 = tel::add_event(&panel, event);
  check(contains(err2, "sensitive_kind=token") &&
            !contains(err2, "api_token") && panel == before,
        "token key refused without echo transactional");
  event.property_keys = {"result", "result"};
  check(contains(tel::add_event(&panel, event),
                 "TelemetryPropertyKeysNotSortedUnique"),
        "duplicate property keys refused");
  event.property_keys = {"won", "duration_sec"};
  check(contains(tel::add_event(&panel, event),
                 "TelemetryPropertyKeysNotSortedUnique"),
        "unsorted property keys refused");
  event.property_keys = {"Bad-Key"};
  check(contains(tel::add_event(&panel, event),
                 "TelemetryPropertyKeyInvalid"),
        "malformed property key refused");
  event.event_id = "session_started";
  event.property_keys = {"result"};
  check(contains(tel::add_event(&panel, event),
                 "TelemetryEventIdDuplicate"),
        "duplicate event id refused");
  event.event_id = "editor_opened";
  event.category = tel::EventCategory::Editor;
  check(contains(tel::add_event(&panel, event),
                 "TelemetryEventCategoryDisabled") &&
            panel == before,
        "event in disabled category refused transactional");
  event.event_id = "level_started";
  event.category = tel::EventCategory::Gameplay;
  event.property_keys = {"level_id"};
  check(tel::add_event(&panel, event).empty() &&
            panel.events.size() == 3 &&
            panel.events[1].event_id == "level_started",
        "clean event added in sorted place");
  check(contains(tel::remove_event(&panel, "nope_event"),
                 "TelemetryEventNotFound"),
        "remove missing event refused");
  check(tel::remove_event(&panel, "level_started").empty() &&
            panel == before,
        "remove event restores panel");
}

void test_telemetry_crash_and_queue() {
  tel::TelemetryPanel panel = tel::default_panel();
  const tel::TelemetryPanel before = panel;
  tel::CrashReportDraft draft;
  draft.crash_id = "crash_0001";
  draft.build_version = "1.5.0";
  draft.exception_kind = "null_deref";
  draft.stack_frames = 24;
  draft.breadcrumb_count = 8;
  draft.property_keys = {"level_id"};
  check(contains(tel::validate_crash_report(panel, draft),
                 "TelemetryCrashReportWithoutOptIn"),
        "crash draft without opt-in refused");
  check(contains(tel::capture_crash(panel, draft),
                 "TelemetryCrashReportWithoutOptIn"),
        "crash capture without opt-in refused");
  tel::ConsentSettings consent;
  consent.opt_in = true;
  consent.crash_reports_opt_in = true;
  check(tel::set_consent(&panel, consent).empty(),
        "crash opt-in accepted");
  check(tel::validate_crash_report(panel, draft).empty(),
        "clean crash draft validates");
  check(contains(tel::capture_crash(panel, draft),
                 "TelemetryCrashCaptureRefused") &&
            contains(tel::capture_crash(panel, draft),
                     "collected=false"),
        "crash capture refused in data layer");
  tel::CrashReportDraft bad = draft;
  bad.has_screenshot = true;
  check(contains(tel::validate_crash_report(panel, bad),
                 "TelemetryCrashScreenshotRefused"),
        "crash screenshot refused");
  bad = draft;
  bad.stack_frames = 129;
  check(contains(tel::validate_crash_report(panel, bad),
                 "TelemetryCrashStackFramesOverSpec"),
        "crash stack frames over spec refused");
  bad = draft;
  bad.breadcrumb_count = 51;
  check(contains(tel::validate_crash_report(panel, bad),
                 "TelemetryCrashBreadcrumbsOverSpec"),
        "crash breadcrumbs over spec refused");
  bad = draft;
  bad.property_keys = {"auth_token"};
  const std::string err = tel::validate_crash_report(panel, bad);
  check(contains(err, "TelemetrySensitiveKeyRefused") &&
            !contains(err, "auth_token"),
        "crash sensitive key refused without echo");
  bad = draft;
  bad.crash_id = "Bad Id";
  check(contains(tel::validate_crash_report(panel, bad),
                 "TelemetryCrashIdInvalid"),
        "crash id invalid refused");
  panel = before;
  tel::CrashReportSpec spec = panel.crash;
  spec.include_screenshots = true;
  check(contains(tel::set_crash_spec(&panel, spec),
                 "TelemetryCrashScreenshotsRefused") &&
            panel == before,
        "crash spec screenshots refused transactional");
  spec = panel.crash;
  spec.include_stack_trace = false;
  check(contains(tel::set_crash_spec(&panel, spec),
                 "TelemetryCrashWithoutStackTrace"),
        "crash spec without stack trace refused");
  spec = panel.crash;
  spec.max_stack_frames = 9999;
  check(contains(tel::set_crash_spec(&panel, spec),
                 "TelemetryFieldOutOfRange"),
        "crash spec frames over limit refused");
  spec = panel.crash;
  spec.include_breadcrumbs = false;
  check(contains(tel::set_crash_spec(&panel, spec),
                 "TelemetryBreadcrumbsBudgetWithoutBreadcrumbs"),
        "breadcrumb budget without breadcrumbs refused");
  tel::QueueSettings queue = panel.queue;
  queue.max_events = 0;
  check(contains(tel::set_queue(&panel, queue),
                 "TelemetryFieldOutOfRange") &&
            panel == before,
        "queue zero events refused transactional");
  queue = panel.queue;
  queue.max_event_bytes = 128;
  check(contains(tel::set_queue(&panel, queue),
                 "TelemetryFieldOutOfRange"),
        "queue event bytes too small refused");
  queue = panel.queue;
  queue.flush_interval_sec = 7200;
  check(contains(tel::set_queue(&panel, queue),
                 "TelemetryFieldOutOfRange"),
        "queue flush interval too large refused");
  tel::TelemetryPanel tampered = before;
  tampered.collected = true;
  check(contains(tel::validate_panel(tampered),
                 "TelemetryCollectedInDataLayer"),
        "collected true refused");
  tampered = before;
  tampered.uploaded = true;
  check(contains(tel::validate_panel(tampered),
                 "TelemetryUploadedInDataLayer"),
        "uploaded true refused");
}

void test_telemetry_serialize() {
  const tel::TelemetryPanel panel = tel::default_panel();
  const tel::SerializeResult first = tel::serialize_panel(panel);
  const tel::SerializeResult second = tel::serialize_panel(panel);
  check(first.ok() && !first.collected && !first.uploaded,
        "telemetry serialize plain caliber");
  check(first.text == second.text,
        "telemetry serialize deterministic");
  check(contains(first.text, "collected=false") &&
            contains(first.text, "uploaded=false") &&
            contains(first.text, "opt_in=0"),
        "telemetry serialize plain fields");
  tel::TelemetryPanel restored;
  check(tel::deserialize_panel(first.text, &restored).empty() &&
            restored == panel,
        "telemetry round trip exact");
  tel::TelemetryPanel target = panel;
  check(contains(tel::deserialize_panel(
                     replaced(first.text, "collected=false",
                              "collected=true"),
                     &target),
                 "collected_not_false") &&
            target == panel,
        "telemetry collected tamper refused transactional");
  check(contains(tel::deserialize_panel(
                     replaced(first.text, "uploaded=false",
                              "uploaded=true"),
                     &target),
                 "uploaded_not_false") &&
            target == panel,
        "telemetry uploaded tamper refused transactional");
  const std::string injected =
      tel::deserialize_panel(replaced(first.text, "platform_kind",
                                      "api_token"),
                             &target);
  check(contains(injected, "TelemetrySensitiveKeyRefused") &&
            !contains(injected, "api_token") && target == panel,
        "telemetry sensitive key in text refused no echo");
  check(contains(tel::deserialize_panel(
                     replaced(first.text, "sample_rate=0.100000001",
                              "sample_rate=2"),
                     &target),
                 "TelemetrySampleRateOutOfRange") &&
            target == panel,
        "telemetry sample tamper refused transactional");
  check(contains(tel::deserialize_panel(first.text + "extra\n",
                                        &target),
                 "trailing_lines") &&
            target == panel,
        "telemetry trailing lines refused transactional");
  check(contains(tel::deserialize_panel("nope\n", &target),
                 "reason=header") &&
            target == panel,
        "telemetry bad header refused transactional");
}

// ---- Hot reload --------------------------------------------
namespace hot = wf::editor::hotreload71;

hot::SemVer ver(int major, int minor, int patch,
                const char* pre = "") {
  return hot::SemVer{major, minor, patch, pre};
}

void test_hotreload_semver_defaults() {
  check(!hot::kRealWindowVerified && !hot::kRealDownloadVerified &&
            !hot::kRealHotUpdateVerified,
        "hotreload caliber flags false");
  hot::SemVer parsed;
  check(hot::parse_semver("1.5.0", &parsed) &&
            parsed == ver(1, 5, 0),
        "semver parse release");
  check(hot::parse_semver("2.0.0-beta.2", &parsed) &&
            parsed == ver(2, 0, 0, "beta.2") &&
            hot::semver_text(parsed) == "2.0.0-beta.2",
        "semver parse prerelease round trip");
  check(!hot::parse_semver("1.5", &parsed), "semver two parts refused");
  check(!hot::parse_semver("01.5.0", &parsed),
        "semver leading zero refused");
  check(!hot::parse_semver("1.5.0+build", &parsed),
        "semver build metadata refused");
  check(!hot::parse_semver("1.5.x", &parsed),
        "semver non numeric refused");
  check(!hot::parse_semver("1.5.0-", &parsed),
        "semver empty prerelease refused");
  check(hot::semver_compare(ver(1, 5, 0), ver(1, 4, 9)) > 0 &&
            hot::semver_compare(ver(1, 5, 0, "beta.1"),
                                ver(1, 5, 0)) < 0 &&
            hot::semver_compare(ver(1, 5, 0), ver(1, 5, 0)) == 0,
        "semver ordering");
  const hot::HotReloadPanel panel = hot::default_panel();
  check(hot::validate_panel(panel).empty(),
        "default hotreload panel valid");
  check(!panel.applied, "default hotreload applied false");
  const hot::HotReloadReport report = hot::report_hotreload(panel);
  check(report.ok() && !report.applied &&
            report.signature_present,
        "hotreload report plain caliber");
  check(report.current_version == "1.4.2" &&
            report.target_version == "1.5.0" &&
            report.add_count == 1 && report.modify_count == 1 &&
            report.delete_count == 1,
        "hotreload report versions and counts");
  check(report.total_bytes == 9437184ull,
        "hotreload report total bytes");
  check(panel.manifest_checksum ==
            hot::compute_manifest_checksum(panel.deltas),
        "manifest checksum matches deltas");
  check(contains(hot::describe_panel(panel), "applied=false") &&
            contains(hot::describe_panel(panel), "NOT_VERIFIED") &&
            contains(hot::describe_panel(panel),
                     "requires_restart=false"),
        "hotreload describe plain caliber");
  check(contains(hot::apply_update(panel),
                 "HotReloadApplyRefused") &&
            contains(hot::apply_update(panel), "applied=false"),
        "apply refused named");
  check(contains(hot::rollback_now(panel),
                 "HotReloadRollbackRefused") &&
            contains(hot::rollback_now(panel), "pre_1_5_0"),
        "rollback refused named");
}

void test_hotreload_versions_policy() {
  hot::HotReloadPanel panel = hot::default_panel();
  const hot::HotReloadPanel before = panel;
  check(contains(hot::set_versions(&panel, ver(1, 4, 2),
                                   ver(1, 4, 2),
                                   hot::Channel::Stable),
                 "HotReloadTargetNotAhead") &&
            panel == before,
        "equal target refused transactional");
  check(contains(hot::set_versions(&panel, ver(1, 4, 2),
                                   ver(1, 4, 1),
                                   hot::Channel::Stable),
                 "HotReloadTargetNotAhead"),
        "downgrade target refused");
  check(contains(hot::set_versions(&panel, ver(1, 4, 2),
                                   ver(1, 5, 0, "beta.1"),
                                   hot::Channel::Stable),
                 "HotReloadPrereleaseOnStableChannel") &&
            panel == before,
        "prerelease on stable refused transactional");
  check(contains(hot::set_versions(&panel, ver(1, 4, 2),
                                   ver(1, 5, 0), hot::Channel::Beta),
                 "HotReloadReleaseOnPrereleaseChannel"),
        "release on beta refused");
  check(hot::set_versions(&panel, ver(1, 4, 2),
                          ver(1, 5, 0, "beta.2"), hot::Channel::Beta)
                .empty() &&
            panel.rollback.from_version == ver(1, 4, 2),
        "beta prerelease accepted rollback pin kept");
  panel = before;
  check(contains(hot::set_versions(&panel, ver(1, 4, 2),
                                   ver(2, 0, 0),
                                   hot::Channel::Stable),
                 "HotReloadMajorBumpWithoutRestart") &&
            panel == before,
        "major bump without restart refused transactional");
  check(contains(hot::set_apply_policy(&panel, hot::PackageKind::Code,
                                       hot::ApplyWindow::OnRestart,
                                       false),
                 "HotReloadCodePackageWithoutRestart"),
        "code package without restart refused");
  check(contains(hot::set_apply_policy(
                     &panel, hot::PackageKind::Mixed,
                     hot::ApplyWindow::Immediate, true),
                 "HotReloadImmediateWindowUnsafe"),
        "immediate mixed package refused");
  check(contains(hot::set_apply_policy(
                     &panel, hot::PackageKind::Content,
                     hot::ApplyWindow::OnRestart, false),
                 "HotReloadRestartWindowWithoutRestartFlag") &&
            panel == before,
        "restart window without flag refused transactional");
  check(hot::set_apply_policy(&panel, hot::PackageKind::Content,
                              hot::ApplyWindow::Immediate, false)
            .empty(),
        "immediate content window accepted");
  panel = before;
  check(hot::set_apply_policy(&panel, hot::PackageKind::Code,
                              hot::ApplyWindow::OnRestart, true)
            .empty() &&
            panel.requires_restart,
        "code package with restart accepted");
}

void test_hotreload_deltas_signature_rollback() {
  hot::HotReloadPanel panel = hot::default_panel();
  const hot::HotReloadPanel before = panel;
  hot::DeltaEntry entry;
  entry.path = "content/levels/harbor_intro.wflevel";
  entry.action = hot::DeltaAction::Modify;
  entry.size_bytes = 10;
  entry.checksum = 42;
  check(contains(hot::add_delta(&panel, entry),
                 "HotReloadDeltaPathDuplicate") &&
            panel == before,
        "duplicate delta path refused transactional");
  entry.path = "../escape.bin";
  check(contains(hot::add_delta(&panel, entry),
                 "HotReloadDeltaPathInvalid"),
        "parent escape path refused");
  entry.path = "/absolute/file.bin";
  check(contains(hot::add_delta(&panel, entry),
                 "HotReloadDeltaPathInvalid"),
        "absolute path refused");
  entry.path = "content\\windows.bin";
  check(contains(hot::add_delta(&panel, entry),
                 "HotReloadDeltaPathInvalid"),
        "backslash path refused");
  entry.path = "content/new_area.wflevel";
  entry.action = hot::DeltaAction::Delete;
  check(contains(hot::add_delta(&panel, entry),
                 "HotReloadDeleteDeltaCarriesPayload"),
        "delete with payload refused");
  entry.action = hot::DeltaAction::Add;
  entry.size_bytes = 0;
  entry.checksum = 7;
  check(contains(hot::add_delta(&panel, entry),
                 "HotReloadDeltaEmptyPayload"),
        "add empty payload refused");
  entry.size_bytes = 100;
  entry.checksum = 0;
  check(contains(hot::add_delta(&panel, entry),
                 "HotReloadDeltaChecksumMissing") &&
            panel == before,
        "add without checksum refused transactional");
  entry.checksum = 12345;
  check(hot::add_delta(&panel, entry).empty() &&
            panel.deltas.size() == 4 &&
            panel.manifest_checksum ==
                hot::compute_manifest_checksum(panel.deltas),
        "delta added sorted checksum recomputed");
  check(contains(hot::remove_delta(&panel, "content/nope.bin"),
                 "HotReloadDeltaNotFound"),
        "remove missing delta refused");
  check(hot::remove_delta(&panel, "content/new_area.wflevel")
                .empty() &&
            panel == before,
        "remove delta restores panel");
  std::vector<hot::DeltaEntry> unsorted = before.deltas;
  const hot::DeltaEntry swap = unsorted[0];
  unsorted[0] = unsorted[1];
  unsorted[1] = swap;
  check(contains(hot::set_deltas(&panel, unsorted),
                 "HotReloadDeltasNotSortedUnique") &&
            panel == before,
        "unsorted manifest refused transactional");
  check(contains(hot::set_deltas(&panel, {}),
                 "HotReloadEmptyManifest"),
        "empty manifest refused");
  hot::HotReloadPanel tampered = before;
  tampered.deltas[0].size_bytes += 1;
  check(contains(hot::validate_panel(tampered),
                 "HotReloadManifestChecksumMismatch"),
        "manifest tamper caught by checksum");
  hot::SignatureSpec signature = before.signature;
  signature.algorithm.clear();
  check(contains(hot::set_signature(&panel, signature),
                 "HotReloadSignatureMissing") &&
            contains(hot::set_signature(&panel, signature),
                     "field=algorithm") &&
            panel == before,
        "missing signature algorithm refused transactional");
  signature = before.signature;
  signature.key_id.clear();
  check(contains(hot::set_signature(&panel, signature),
                 "field=key_id"),
        "missing signature key id refused");
  signature = before.signature;
  signature.signature_ref.clear();
  check(contains(hot::set_signature(&panel, signature),
                 "field=signature_ref"),
        "missing signature ref refused");
  signature = before.signature;
  signature.algorithm = "md5";
  check(contains(hot::set_signature(&panel, signature),
                 "HotReloadSignatureAlgorithmUnsupported"),
        "weak signature algorithm refused");
  hot::RollbackPoint rollback = before.rollback;
  rollback.from_version = ver(1, 4, 1);
  check(contains(hot::set_rollback(&panel, rollback),
                 "HotReloadRollbackVersionMismatch") &&
            panel == before,
        "rollback pin mismatch refused transactional");
  rollback = before.rollback;
  rollback.snapshot_bytes = 0;
  check(contains(hot::set_rollback(&panel, rollback),
                 "HotReloadRollbackSnapshotEmpty"),
        "rollback empty snapshot refused");
  rollback = before.rollback;
  rollback.retain_days = 91;
  check(contains(hot::set_rollback(&panel, rollback),
                 "HotReloadRollbackRetainOutOfRange"),
        "rollback retain over limit refused");
  tampered = before;
  tampered.applied = true;
  check(contains(hot::validate_panel(tampered),
                 "HotReloadAppliedInDataLayer"),
        "applied true refused");
}

void test_hotreload_serialize() {
  const hot::HotReloadPanel panel = hot::default_panel();
  const hot::SerializeResult first = hot::serialize_panel(panel);
  const hot::SerializeResult second = hot::serialize_panel(panel);
  check(first.ok() && !first.applied,
        "hotreload serialize plain caliber");
  check(first.text == second.text,
        "hotreload serialize deterministic");
  check(contains(first.text, "applied=false") &&
            contains(first.text, "current=1.4.2") &&
            contains(first.text, "target=1.5.0"),
        "hotreload serialize plain fields");
  hot::HotReloadPanel restored;
  check(hot::deserialize_panel(first.text, &restored).empty() &&
            restored == panel,
        "hotreload round trip exact");
  hot::HotReloadPanel target = panel;
  check(contains(hot::deserialize_panel(
                     replaced(first.text, "applied=false",
                              "applied=true"),
                     &target),
                 "applied_not_false") &&
            target == panel,
        "hotreload applied tamper refused transactional");
  check(contains(hot::deserialize_panel(
                     replaced(first.text, "size_bytes=1048576",
                              "size_bytes=1048577"),
                     &target),
                 "HotReloadManifestChecksumMismatch") &&
            target == panel,
        "hotreload manifest tamper refused transactional");
  check(contains(hot::deserialize_panel(
                     replaced(first.text,
                              "signature_ref=sigref_1_5_0_stable",
                              "signature_ref=~"),
                     &target),
                 "HotReloadSignatureMissing") &&
            target == panel,
        "hotreload signature stripped refused transactional");
  check(contains(hot::deserialize_panel(
                     replaced(first.text, "target=1.5.0",
                              "target=1.4.2"),
                     &target),
                 "HotReloadTargetNotAhead") &&
            target == panel,
        "hotreload target tamper refused transactional");
  check(contains(hot::deserialize_panel(first.text + "extra\n",
                                        &target),
                 "trailing_lines") &&
            target == panel,
        "hotreload trailing lines refused transactional");
  check(contains(hot::deserialize_panel("nope\n", &target),
                 "reason=header") &&
            target == panel,
        "hotreload bad header refused transactional");
}

// ---- Mods --------------------------------------------------
namespace mod = wf::editor::mod71;

mod::SemVer mver(int major, int minor, int patch) {
  return mod::SemVer{major, minor, patch, ""};
}
mod::ModManifest manifest(const std::string& id,
                          const std::string& name) {
  mod::ModManifest entry;
  entry.mod_id = id;
  entry.display_name = name;
  entry.version = mver(1, 0, 0);
  entry.engine_min = mver(1, 0, 0);
  entry.entry_point = "scripts/" + id + ".aicl";
  return entry;
}
mod::ModDependency dependency(const std::string& id, int major,
                              bool optional = false) {
  mod::ModDependency dep;
  dep.mod_id = id;
  dep.min_version = mver(major, 0, 0);
  dep.optional = optional;
  return dep;
}

void test_mod_defaults() {
  check(!mod::kRealWindowVerified && !mod::kRealModLoadVerified,
        "mod caliber flags false");
  const mod::ModPanel panel = mod::default_panel();
  check(mod::validate_panel(panel).empty(),
        "default mod panel valid");
  check(!panel.loaded &&
            panel.default_decision ==
                mod::PermissionDecision::Deny,
        "loaded false deny default");
  const std::vector<std::string> order = mod::load_order(panel);
  check(order.size() == 2 && order[0] == "core_lib" &&
            order[1] == "weather_pack",
        "default load order dependency first");
  check(mod::load_order(panel) == order,
        "load order deterministic");
  const mod::ModReport report = mod::report_mods(panel);
  check(report.ok() && !report.loaded && report.mod_count == 2 &&
            report.enabled_count == 2,
        "mod report plain caliber");
  check(report.allowed_permission_count == 1 &&
            report.denied_permission_count == 2,
        "deny by default remainder counted");
  check(mod::effective_permission(panel, "weather_pack",
                                  mod::Permission::FileRead) ==
            mod::PermissionDecision::Allow,
        "granted permission allows");
  check(mod::effective_permission(panel, "weather_pack",
                                  mod::Permission::Audio) ==
            mod::PermissionDecision::Deny,
        "ungranted permission denied by default");
  check(mod::effective_permission(panel, "core_lib",
                                  mod::Permission::Network) ==
            mod::PermissionDecision::Deny,
        "unrequested permission denied by default");
  check(contains(mod::describe_panel(panel), "loaded=false") &&
            contains(mod::describe_panel(panel), "default=deny") &&
            contains(mod::describe_panel(panel), "NOT_VERIFIED"),
        "mod describe plain caliber");
  check(contains(mod::load_mods(panel), "ModLoadRefused") &&
            contains(mod::load_mods(panel),
                     "order=core_lib,weather_pack") &&
            contains(mod::load_mods(panel), "loaded=false"),
        "load refused named with order");
}

void test_mod_dependencies() {
  mod::ModPanel panel = mod::default_panel();
  const mod::ModPanel before = panel;
  mod::ModManifest extra = manifest("aaa_pack", "AAA Pack");
  check(mod::add_mod(&panel, extra).empty(),
        "independent mod added");
  const std::vector<std::string> order = mod::load_order(panel);
  check(order.size() == 3 && order[0] == "aaa_pack" &&
            order[1] == "core_lib" && order[2] == "weather_pack",
        "load order lexicographic among ready");
  panel = before;
  check(contains(mod::add_mod(&panel, manifest("core_lib", "Copy")),
                 "ModIdDuplicate") &&
            panel == before,
        "duplicate mod id refused transactional");
  mod::ModManifest needy = manifest("needy_pack", "Needy Pack");
  needy.dependencies.push_back(dependency("missing_lib", 1));
  check(contains(mod::add_mod(&panel, needy),
                 "ModDependencyMissing") &&
            contains(mod::add_mod(&panel, needy),
                 "dependency=missing_lib") &&
            panel == before,
        "missing dependency refused transactional");
  needy.dependencies[0].optional = true;
  check(mod::add_mod(&panel, needy).empty(),
        "optional missing dependency accepted");
  panel = before;
  mod::ModManifest picky = manifest("picky_pack", "Picky Pack");
  picky.dependencies.push_back(dependency("core_lib", 2));
  check(contains(mod::add_mod(&panel, picky),
                 "ModDependencyVersionConflict") &&
            contains(mod::add_mod(&panel, picky), "found=1.2.0") &&
            panel == before,
        "dependency version conflict refused transactional");
  picky.dependencies[0] = dependency("core_lib", 1);
  picky.dependencies[0].has_max = true;
  picky.dependencies[0].max_version_exclusive = mver(1, 2, 0);
  check(contains(mod::add_mod(&panel, picky),
                 "ModDependencyVersionConflict"),
        "dependency at exclusive max refused");
  mod::ModManifest selfish = manifest("selfish_pack", "Selfish");
  selfish.dependencies.push_back(dependency("selfish_pack", 1));
  check(contains(mod::add_mod(&panel, selfish),
                 "ModDependencySelf"),
        "self dependency refused");
  // A cycle cannot be built one transactional add at
  // a time, so author it directly and validate.
  mod::ModPanel cyclic;
  mod::ModManifest a = manifest("cycle_a", "Cycle A");
  a.dependencies.push_back(dependency("cycle_b", 1));
  mod::ModManifest b = manifest("cycle_b", "Cycle B");
  b.dependencies.push_back(dependency("cycle_a", 1));
  cyclic.mods = {a, b};
  check(contains(mod::validate_panel(cyclic),
                 "ModDependencyCycle:cycle_a->cycle_b->cycle_a"),
        "dependency cycle refused named with path");
  check(mod::load_order(cyclic).empty(),
        "cyclic panel has no load order");
  check(contains(mod::remove_mod(&panel, "core_lib"),
                 "ModDependencyMissing") &&
            panel == before,
        "remove depended-on mod refused transactional");
  check(contains(mod::set_mod_enabled(&panel, "core_lib", false),
                 "ModDependencyDisabled") &&
            panel == before,
        "disable depended-on mod refused transactional");
  check(mod::set_mod_enabled(&panel, "weather_pack", false)
                .empty() &&
            mod::load_order(panel).size() == 1,
        "disable leaf mod accepted order shrinks");
  panel = before;
  check(mod::remove_mod(&panel, "weather_pack").empty() &&
            panel.grants.empty() && panel.mods.size() == 1,
        "remove leaf mod cleans its grants");
  check(contains(mod::remove_mod(&panel, "weather_pack"),
                 "ModNotFound"),
        "remove missing mod refused");
}

void test_mod_manifest_permissions() {
  mod::ModPanel panel = mod::default_panel();
  const mod::ModPanel before = panel;
  mod::ModManifest bad = manifest("Bad Id", "Bad");
  check(contains(mod::add_mod(&panel, bad), "ModIdInvalid"),
        "mod id invalid refused");
  bad = manifest("future_pack", "Future Pack");
  bad.engine_min = mver(9, 0, 0);
  check(contains(mod::add_mod(&panel, bad),
                 "ModEngineVersionIncompatible") &&
            panel == before,
        "engine range mismatch refused transactional");
  bad = manifest("native_pack", "Native Pack");
  bad.entry_point = "bin/native_pack.dll";
  check(contains(mod::add_mod(&panel, bad),
                 "ModNativeEntryWithoutPermission"),
        "native entry without permission refused");
  bad.requested_permissions = {mod::Permission::NativeCode};
  bad.entry_point = "scripts/native_pack.aicl";
  check(contains(mod::add_mod(&panel, bad),
                 "ModNativeEntryNotNative"),
        "native permission with script entry refused");
  bad = manifest("odd_pack", "Odd Pack");
  bad.entry_point = "scripts/odd_pack.txt";
  check(contains(mod::add_mod(&panel, bad),
                 "ModEntryPointExtensionUnsupported"),
        "unsupported entry extension refused");
  bad = manifest("escape_pack", "Escape Pack");
  bad.entry_point = "../escape.aicl";
  check(contains(mod::add_mod(&panel, bad),
                 "ModEntryPointInvalid"),
        "entry point escape refused");
  mod::ModManifest net = manifest("net_pack", "Net Pack");
  net.requested_permissions = {mod::Permission::Network};
  check(mod::add_mod(&panel, net).empty(),
        "network requesting mod added");
  check(mod::effective_permission(panel, "net_pack",
                                  mod::Permission::Network) ==
            mod::PermissionDecision::Deny,
        "network denied until granted");
  mod::PermissionGrant grant;
  grant.mod_id = "net_pack";
  grant.permission = mod::Permission::Network;
  grant.decision = mod::PermissionDecision::Allow;
  const mod::ModPanel with_net = panel;
  check(contains(mod::set_permission_grant(&panel, grant),
                 "ModHighRiskGrantWithoutJustification") &&
            panel == with_net,
        "high risk grant needs justification transactional");
  grant.justification = "fetch public weather feed";
  check(mod::set_permission_grant(&panel, grant).empty() &&
            mod::effective_permission(panel, "net_pack",
                                      mod::Permission::Network) ==
                mod::PermissionDecision::Allow,
        "justified high risk grant accepted");
  grant.permission = mod::Permission::Process;
  check(contains(mod::set_permission_grant(&panel, grant),
                 "ModPermissionGrantNotRequested"),
        "grant for unrequested permission refused");
  grant.mod_id = "ghost_pack";
  grant.permission = mod::Permission::Network;
  check(contains(mod::set_permission_grant(&panel, grant),
                 "ModGrantUnknownMod"),
        "grant for unknown mod refused");
  panel = before;
  check(contains(mod::set_engine_version(&panel, mver(2, 0, 0)),
                 "ModEngineVersionIncompatible") &&
            panel == before,
        "engine bump past mod range refused transactional");
  mod::ModPanel tampered = before;
  tampered.default_decision = mod::PermissionDecision::Allow;
  check(contains(mod::validate_panel(tampered),
                 "ModPermissionDefaultNotDeny"),
        "allow by default refused");
  tampered = before;
  tampered.loaded = true;
  check(contains(mod::validate_panel(tampered),
                 "ModLoadedInDataLayer"),
        "loaded true refused");
}

void test_mod_serialize() {
  const mod::ModPanel panel = mod::default_panel();
  const mod::SerializeResult first = mod::serialize_panel(panel);
  const mod::SerializeResult second = mod::serialize_panel(panel);
  check(first.ok() && !first.loaded,
        "mod serialize plain caliber");
  check(first.text == second.text, "mod serialize deterministic");
  check(contains(first.text, "loaded=false") &&
            contains(first.text, "default_decision=deny") &&
            contains(first.text, "mod_id=core_lib"),
        "mod serialize plain fields");
  mod::ModPanel restored;
  check(mod::deserialize_panel(first.text, &restored).empty() &&
            restored == panel,
        "mod round trip exact");
  check(mod::load_order(restored) == mod::load_order(panel),
        "round trip keeps load order");
  mod::ModPanel target = panel;
  check(contains(mod::deserialize_panel(
                     replaced(first.text, "loaded=false",
                              "loaded=true"),
                     &target),
                 "loaded_not_false") &&
            target == panel,
        "mod loaded tamper refused transactional");
  check(contains(mod::deserialize_panel(
                     replaced(first.text, "default_decision=deny",
                              "default_decision=allow"),
                     &target),
                 "ModPermissionDefaultNotDeny") &&
            target == panel,
        "mod default allow tamper refused transactional");
  check(contains(mod::deserialize_panel(
                     replaced(first.text,
                              "dependency mod_id=core_lib "
                              "min=1.0.0",
                              "dependency mod_id=core_lib "
                              "min=1.3.0"),
                     &target),
                 "ModDependencyVersionConflict") &&
            target == panel,
        "mod dependency tamper refused transactional");
  check(contains(mod::deserialize_panel(
                     replaced(first.text, "mod_id=core_lib",
                              "mod_id=core_libx"),
                     &target),
                 "ModDependencyMissing"),
        "mod rename tamper refused transactional");
  check(contains(mod::deserialize_panel(first.text + "extra\n",
                                        &target),
                 "trailing_lines") &&
            target == panel,
        "mod trailing lines refused transactional");
  check(contains(mod::deserialize_panel("nope\n", &target),
                 "reason=header") &&
            target == panel,
        "mod bad header refused transactional");
}

}  // namespace

int main() {
  test_telemetry_defaults();
  test_telemetry_consent_and_categories();
  test_telemetry_sensitive_keys();
  test_telemetry_crash_and_queue();
  test_telemetry_serialize();
  test_hotreload_semver_defaults();
  test_hotreload_versions_policy();
  test_hotreload_deltas_signature_rollback();
  test_hotreload_serialize();
  test_mod_defaults();
  test_mod_dependencies();
  test_mod_manifest_permissions();
  test_mod_serialize();
  std::printf("editor71 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
