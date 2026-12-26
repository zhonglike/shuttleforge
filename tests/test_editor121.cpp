// 121st cut B group: drag-and-drop file import
// data layer (editor_dragdrop121.h, mounted in
// EditorApp as a behaviour + hover overlay).
// Covers:
//   - classification: extension table for model /
//     texture / audio / scene / script / material
//     / pack cross-checked against magic bytes /
//     content sniffing, .aicl and .aijs identical,
//     renamed-file magic mismatch named with the
//     sniffed format, unknown extension named,
//     empty / directory / oversize paths named;
//   - drop queue mirroring the import55 contract:
//     queued -> ready | failed, failure isolation,
//     duplicate active source named, capacity cap
//     named, destination collisions failing their
//     item at step time, cancel / retry with an
//     attempt cap, every refusal leaving the
//     queue byte-identical;
//   - .wmfproj pack delegation to the existing
//     import55 content_import queue: unbound /
//     manifest-missing named refusals, delegated
//     ready + bad-manifest failure isolation;
//   - batch drop: per-file isolation, empty /
//     oversize whole-batch refusals untouched;
//   - hover state machine: enter / over / leave /
//     drop over host zone rects (Content Browser
//     and Viewport accept, Outliner / status bar
//     reject), event-order and position refusals
//     with the state byte-identical, terminal
//     outside-zone drop named, all-unknown kinds
//     hover as reject, counters explicit;
//   - toast120 result spec: success / partial
//     warning / sticky error with counts and the
//     first refusal named;
//   - registration verdict: behaviour + overlay,
//     not a panel -- registry stays 68, describe
//     says registered=false;
//   - authored zh copy in the CJK atlas merge
//     (i18n106 authored_dragdrop list + cjk112),
//     every drawn zh codepoint covered, glyphs
//     resolve in the UiContext font;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (hover
//     accept highlight + label over the Content
//     Browser zone, import-result toast over the
//     queue listing).
// Fixture paths are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real OS
// drag-and-drop / real import / GPU upload
// NOT_VERIFIED (injected state only; ready is
// classified+planned, registered=false);
// EditorApp::frame needs an RHI device, so the
// evidence mirrors the chrome around the real
// hover overlay, queue listing and toast stack
// (editor_app.cpp is syntax-checked separately;
// its drop entry point drives exactly the
// classify / batch / drain / toast paths
// exercised here). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext and
// vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Wshadow -Werror
//   tests/test_editor121.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance121-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_dragdrop121.h"
#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/ui_context.h"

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

namespace dd = wf::editor::dragdrop121;
namespace ts = wf::editor::toast120;
namespace rc = wf::editor::recent118;
namespace s110 = wf::editor::settings110;
namespace s111 = wf::editor::settings111;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
namespace imp = wf::editor::import55;
using wf::editor::UiContext;
using Kind = dd::FileKind121;

std::vector<std::uint8_t> head_bytes(const char* text) {
  std::vector<std::uint8_t> out;
  for (const char* p = text; *p != '\0'; ++p)
    out.push_back(static_cast<std::uint8_t>(*p));
  return out;
}
std::vector<std::uint8_t> png_head() {
  return {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A,
          0x00, 0x00, 0x00, 0x0D};
}
std::vector<std::uint8_t> jpeg_head() {
  return {0xFF, 0xD8, 0xFF, 0xE0, 0x00, 0x10};
}
std::vector<std::uint8_t> wav_head() {
  std::vector<std::uint8_t> out = head_bytes("RIFF");
  out.insert(out.end(), {0x24, 0x00, 0x00, 0x00});
  const std::vector<std::uint8_t> wave = head_bytes("WAVE");
  out.insert(out.end(), wave.begin(), wave.end());
  return out;
}

dd::DropFile121 drop_file(
    const char* path, std::vector<std::uint8_t> head,
    std::uint64_t size = 4096) {
  dd::DropFile121 file;
  file.path = path;
  file.size_bytes = size;
  file.head = std::move(head);
  return file;
}

imp::PackManifest good_manifest(const char* project) {
  imp::PackManifest manifest;
  manifest.format = "wmfproj";
  manifest.schema_version = "wmf.project.v1";
  manifest.project_name = project;
  manifest.content_sha256 = std::string(64, 'a');
  manifest.producer_name = "WEFT MODEL FORGE";
  manifest.producer_version = "1.0";
  manifest.entry_count = 2;
  manifest.project_bytes = 128;
  manifest.content_hash_verified = true;
  manifest.formal_assets_present = 0;
  return manifest;
}

void test_flags_registry() {
  check(dd::kEditorAppMounted && !dd::kRegisteredAsPanel &&
            dd::kAppPanelCount121 == 68 &&
            !dd::kRealWindowVerified &&
            !dd::kRealOsDragDropVerified &&
            !dd::kRealImportVerified &&
            !dd::kGpuUploadVerified && !dd::kA3Authorized &&
            !dd::kBeyondUeClaimed,
        "121 flags behaviour not panel real drag not verified");
  check(rc::app_registry118().panels.size() == 68 &&
            rc::stub_remaining118(rc::app_registry118()) == 0,
        "registry stays 68 stubs 0");
  dd::DropQueue121 queue;
  const std::string described = dd::describe121(queue);
  check(contains(described, "panels=68") &&
            contains(described, "registered=false") &&
            contains(described, "formal_assets=0") &&
            contains(described, "real_import=NOT_VERIFIED") &&
            contains(described,
                     "real_os_drag_drop=NOT_VERIFIED"),
        "describe panels 68 not registered not verified");
}

void test_classify() {
  const auto classify = [](const char* path,
                           std::vector<std::uint8_t> head,
                           std::uint64_t size = 4096) {
    return dd::classify_file121(path, size, head);
  };
  dd::Classify121 out =
      classify("fixtures/hero.glb", head_bytes("glTF\x02\x00"));
  check(out.ok() && out.kind == Kind::Model &&
            out.format_id == "glb" &&
            out.sniff == dd::Sniff121::Matched,
        "classify glb model magic matched");
  out = classify("fixtures/hero.gltf",
                 head_bytes("{\"asset\":{\"version\":\"2.0\"}}"));
  check(out.ok() && out.kind == Kind::Model &&
            out.format_id == "gltf",
        "classify gltf json model");
  out = classify("fixtures/rock.obj",
                 head_bytes("# rock\nv 0 0 0\nf 1 2 3\n"));
  check(out.ok() && out.kind == Kind::Model &&
            out.format_id == "obj",
        "classify obj text model");
  out = classify("fixtures/hero.fbx",
                 head_bytes("Kaydara FBX Binary  \x00"));
  check(out.ok() && out.kind == Kind::Model &&
            out.format_id == "fbx",
        "classify fbx model magic");
  out = classify("fixtures/skin.PNG", png_head());
  check(out.ok() && out.kind == Kind::Texture &&
            out.format_id == "png" && out.extension == "png",
        "classify uppercase png texture");
  out = classify("fixtures/skin.jpg", jpeg_head());
  check(out.ok() && out.format_id == "jpeg",
        "classify jpg jpeg");
  out = classify("fixtures/sky.exr",
                 {0x76, 0x2F, 0x31, 0x01, 0x02, 0x00});
  check(out.ok() && out.kind == Kind::Texture &&
            out.format_id == "exr",
        "classify exr texture");
  out = classify("fixtures/sky.hdr",
                 head_bytes("#?RADIANCE\n"));
  check(out.ok() && out.format_id == "hdr",
        "classify hdr texture");
  out = classify("fixtures/raw.tga",
                 {0x00, 0x00, 0x02, 0x00, 0x00, 0x00});
  check(out.ok() && out.kind == Kind::Texture &&
            out.sniff == dd::Sniff121::Inconclusive,
        "classify tga extension decided inconclusive");
  out = classify("fixtures/step.wav", wav_head());
  check(out.ok() && out.kind == Kind::Audio &&
            out.format_id == "wav",
        "classify wav audio riff wave");
  out = classify("fixtures/theme.ogg", head_bytes("OggS\x00"));
  check(out.ok() && out.kind == Kind::Audio &&
            out.format_id == "ogg",
        "classify ogg audio");
  out = classify("fixtures/theme.mp3", head_bytes("ID3\x03"));
  check(out.ok() && out.format_id == "mp3",
        "classify mp3 id3");
  out = classify("fixtures/main.wfscene",
                 head_bytes("{\"objects\":[]}"));
  check(out.ok() && out.kind == Kind::Scene &&
            out.format_id == "wfscene",
        "classify wfscene scene json");
  const dd::Classify121 aicl = classify(
      "fixtures/logic.aicl", head_bytes("fn main() {}\n"));
  const dd::Classify121 aijs = classify(
      "fixtures/logic.aijs", head_bytes("fn main() {}\n"));
  check(aicl.ok() && aijs.ok() &&
            aicl.kind == Kind::Script &&
            aijs.kind == aicl.kind &&
            aijs.format_id == aicl.format_id &&
            aicl.format_id == "aicl",
        "aicl aijs identical script format");
  out = classify("fixtures/hero.wfmat",
                 head_bytes("{\"roughness\":0.5}"));
  check(out.ok() && out.kind == Kind::Material,
        "classify wfmat material");
  out = classify("fixtures/alpha.wmfproj",
                 {0x50, 0x4B, 0x03, 0x04, 0x14, 0x00});
  check(out.ok() && out.kind == Kind::Pack &&
            out.format_id == "wmfproj",
        "classify wmfproj pack zip magic");
  out = classify("fixtures/hero.glb", {});
  check(out.ok() && out.kind == Kind::Model &&
            out.sniff == dd::Sniff121::NotProvided,
        "classify no head extension decided");
  out = classify("fixtures/skin.png", {0x89, 0x50, 0x4E});
  check(out.ok() &&
            out.sniff == dd::Sniff121::Inconclusive,
        "classify truncated magic prefix inconclusive");

  // Named refusals.
  out = classify("fixtures/fake.png", jpeg_head());
  check(!out.ok() &&
            contains(out.error, "MagicMismatchRefused") &&
            contains(out.error, "sniffed=jpeg") &&
            out.kind == Kind::Unknown,
        "renamed jpeg as png mismatch named sniffed");
  out = classify("fixtures/fake.tga", png_head());
  check(!out.ok() &&
            contains(out.error, "MagicMismatchRefused") &&
            contains(out.error, "sniffed=png"),
        "tga with png magic mismatch named");
  out = classify("fixtures/mystery.xyz", png_head());
  check(!out.ok() &&
            contains(out.error, "UnknownExtensionRefused") &&
            contains(out.error, "ext=xyz") &&
            contains(out.error, "sniffed=png"),
        "unknown extension named sniffed reported");
  out = classify("fixtures/noext", head_bytes("hello"));
  check(!out.ok() &&
            contains(out.error, "UnknownExtensionRefused") &&
            contains(out.error, "ext=(none)"),
        "no extension refused named");
  out = classify("fixtures/empty.png", {}, 0);
  check(!out.ok() && contains(out.error, "EmptyFileRefused"),
        "empty file refused named");
  out = classify("fixtures/folder/", png_head());
  check(!out.ok() &&
            contains(out.error, "DirectoryDropRefused"),
        "directory drop refused named");
  out = classify("", png_head());
  check(!out.ok() && contains(out.error, "EmptyPathRefused"),
        "empty path refused named");
  out = classify("fixtures/logic.aicl",
                 {0x66, 0x6E, 0x00, 0x01});
  check(!out.ok() &&
            contains(out.error, "MagicMismatchRefused"),
        "binary script head mismatch named");
  out = classify("fixtures/main.wfscene",
                 head_bytes("not json at all"));
  check(!out.ok() &&
            contains(out.error, "MagicMismatchRefused"),
        "scene non-json mismatch named");
  std::vector<std::uint8_t> riff_only =
      head_bytes("RIFF");
  riff_only.insert(riff_only.end(), {0x24, 0, 0, 0});
  const std::vector<std::uint8_t> avi = head_bytes("AVI ");
  riff_only.insert(riff_only.end(), avi.begin(), avi.end());
  out = classify("fixtures/step.wav", riff_only);
  check(!out.ok() &&
            contains(out.error, "MagicMismatchRefused"),
        "riff without wave mismatch named");
  out = dd::classify_file121(
      "fixtures/skin.png", 4096,
      std::vector<std::uint8_t>(dd::kHeadBytes121 + 1, 0x89));
  check(!out.ok() &&
            contains(out.error, "HeadTooLongRefused"),
        "head too long refused named");
  out = dd::classify_file121("fixtures/skin.png", 4,
                             png_head());
  check(!out.ok() &&
            contains(out.error, "HeadExceedsSizeRefused"),
        "head exceeds size refused named");
  check(dd::asset_kind121(Kind::Model) ==
                wf::editor::shell::AssetKind2::Mesh &&
            dd::asset_kind121(Kind::Script) ==
                wf::editor::shell::AssetKind2::Script &&
            dd::asset_kind121(Kind::Pack) ==
                wf::editor::shell::AssetKind2::Other,
        "asset kind mapping shell model");
}

void test_queue() {
  dd::DropQueue121 queue;
  dd::EnqueueResult121 result = queue.enqueue(
      drop_file("fixtures/hero.glb", head_bytes("glTF\x02")),
      "imports");
  check(result.ok() && result.item_id == 1 &&
            result.kind == Kind::Model,
        "enqueue model queued id 1");
  result = queue.enqueue(
      drop_file("fixtures/skin.png", png_head()), "imports");
  check(result.ok() && result.item_id == 2,
        "enqueue texture queued id 2");
  result = queue.enqueue(
      drop_file("fixtures/logic.aijs",
                head_bytes("fn main() {}\n")),
      "imports");
  check(result.ok() && result.kind == Kind::Script,
        "enqueue aijs script queued");
  check(queue.process_all(10) == 3 &&
            queue.summary().ready == 3 &&
            queue.summary().queued == 0,
        "drain three ready");
  const dd::DropItem121* hero = queue.find(1);
  check(hero != nullptr &&
            hero->planned_entry.path == "imports/hero.glb" &&
            hero->planned_entry.kind ==
                wf::editor::shell::AssetKind2::Mesh &&
            !hero->planned_entry.registered &&
            hero->attempts == 1,
        "ready planned entry registered false");
  check(contains(dd::describe_item121(*hero),
                 "registered=false") &&
            contains(dd::describe_item121(*hero),
                     "formal_assets=0"),
        "describe item registered false formal 0");
  const dd::StepResult121 empty_step = queue.step();
  check(!empty_step.ok() && !empty_step.processed &&
            contains(empty_step.error, "QueueEmptyRefused"),
        "step empty queue refused named");

  // Duplicate active source: named, queue untouched.
  const dd::DropQueue121 before_dup = queue;
  result = queue.enqueue(
      drop_file("fixtures/hero.glb", head_bytes("glTF\x02")),
      "imports");
  check(!result.ok() &&
            contains(result.error, "DuplicateSourceRefused") &&
            queue == before_dup,
        "duplicate source refused queue untouched");
  // Bad dest folder and unknown file: untouched.
  result = queue.enqueue(
      drop_file("fixtures/new.png", png_head()), "../escape");
  check(!result.ok() &&
            contains(result.error, "DestFolderInvalidRefused") &&
            queue == before_dup,
        "dest folder invalid refused untouched");
  result = queue.enqueue(
      drop_file("fixtures/mystery.xyz", png_head()),
      "imports");
  check(!result.ok() &&
            contains(result.error, "UnknownExtensionRefused") &&
            queue == before_dup,
        "unknown enqueue refused untouched");

  // Capacity cap named, untouched.
  dd::DropQueue121 small(2);
  (void)small.enqueue(
      drop_file("fixtures/a.png", png_head()), "");
  (void)small.enqueue(
      drop_file("fixtures/b.png", png_head()), "");
  const dd::DropQueue121 before_full = small;
  result = small.enqueue(
      drop_file("fixtures/c.png", png_head()), "");
  check(!result.ok() &&
            contains(result.error, "QueueFullRefused") &&
            contains(result.error, "capacity=2") &&
            small == before_full,
        "queue full refused named untouched");
  // Cancel frees capacity; cancel refusals named.
  check(small.cancel(1).empty() &&
            small.summary().cancelled == 1,
        "cancel queued counted");
  check(contains(small.cancel(1), "CancelNotQueuedRefused"),
        "cancel cancelled refused named");
  check(contains(small.cancel(999), "ItemMissingRefused"),
        "cancel missing refused named");
  result = small.enqueue(
      drop_file("fixtures/c.png", png_head()), "");
  check(result.ok(), "enqueue after cancel frees capacity");

  // Failure isolation: collision fails its item,
  // the later item still readies.
  dd::DropQueue121 isolated;
  isolated.set_existing_paths({"imports/hero.glb"});
  (void)isolated.enqueue(
      drop_file("fixtures/hero.glb", head_bytes("glTF\x02")),
      "imports");
  (void)isolated.enqueue(
      drop_file("fixtures/skin.png", png_head()), "imports");
  check(isolated.process_all(10) == 2 &&
            isolated.summary().failed == 1 &&
            isolated.summary().ready == 1,
        "collision isolated later item ready");
  const dd::DropItem121* failed = isolated.find(1);
  check(failed != nullptr &&
            contains(failed->error, "DestCollisionRefused") &&
            contains(failed->error,
                     "already_in_content_browser"),
        "collision failure named on item");
  // Retry after the collision clears.
  check(contains(isolated.retry(
                     2, drop_file("fixtures/skin.png",
                                  png_head())),
                 "RetryNotFailedRefused"),
        "retry ready refused named");
  check(contains(isolated.retry(
                     1, drop_file("fixtures/other.glb",
                                  head_bytes("glTF\x02"))),
                 "RetryPathMismatchRefused") &&
            isolated.find(1)->state ==
                dd::DropState121::Failed,
        "retry path mismatch refused still failed");
  isolated.set_existing_paths({});
  check(isolated.retry(1, drop_file("fixtures/hero.glb",
                                    head_bytes("glTF\x02")))
            .empty() &&
            isolated.step().state ==
                dd::DropState121::ReadyToImport,
        "retry after collision clears readies");

  // Same file name from two folders: second dest
  // collides with the first planned entry.
  dd::DropQueue121 clash;
  (void)clash.enqueue(
      drop_file("fixtures/one/hero.glb",
                head_bytes("glTF\x02")),
      "imports");
  (void)clash.enqueue(
      drop_file("fixtures/two/hero.glb",
                head_bytes("glTF\x02")),
      "imports");
  (void)clash.process_all(10);
  check(clash.summary().ready == 1 &&
            clash.summary().failed == 1 &&
            contains(clash.find(2)->error,
                     "DestCollisionRefused"),
        "same dest second item fails named");

  // Retry attempt cap.
  dd::DropQueue121 capped;
  capped.set_existing_paths({"hero.glb"});
  (void)capped.enqueue(
      drop_file("fixtures/hero.glb", head_bytes("glTF\x02")),
      "");
  for (int attempt = 0; attempt < 3; ++attempt) {
    (void)capped.step();
    if (attempt < 2)
      (void)capped.retry(
          1, drop_file("fixtures/hero.glb",
                       head_bytes("glTF\x02")));
  }
  check(capped.find(1)->attempts == 3 &&
            contains(capped.retry(
                         1, drop_file("fixtures/hero.glb",
                                      head_bytes("glTF\x02"))),
                     "RetryExhaustedRefused"),
        "retry exhausted at attempt cap named");
  check(capped.clear_finished() == 1 &&
            capped.summary().total == 0,
        "clear finished drops failed item");
}

void test_pack_delegation() {
  dd::DropFile121 pack = drop_file(
      "fixtures/alpha.wmfproj",
      {0x50, 0x4B, 0x03, 0x04, 0x14, 0x00});
  pack.has_pack_manifest = true;
  pack.pack_manifest = good_manifest("alpha");

  dd::DropQueue121 unbound;
  const dd::DropQueue121 before_unbound = unbound;
  dd::EnqueueResult121 result =
      unbound.enqueue(pack, "imports");
  check(!result.ok() &&
            contains(result.error, "PackQueueUnboundRefused") &&
            unbound == before_unbound,
        "pack unbound queue refused untouched");

  imp::ImportQueue pack_queue;
  dd::DropQueue121 queue;
  queue.bind_pack_queue(&pack_queue);
  dd::DropFile121 no_manifest = pack;
  no_manifest.has_pack_manifest = false;
  result = queue.enqueue(no_manifest, "imports");
  check(!result.ok() &&
            contains(result.error,
                     "PackManifestMissingRefused") &&
            queue.summary().total == 0 &&
            pack_queue.summary().total == 0,
        "pack without manifest refused both untouched");

  result = queue.enqueue(pack, "imports");
  check(result.ok() && result.kind == Kind::Pack &&
            queue.find(result.item_id)->pack_item_id == 1 &&
            pack_queue.summary().queued == 1,
        "pack delegated to import55 queue");
  const dd::StepResult121 stepped = queue.step();
  check(stepped.ok() &&
            stepped.state == dd::DropState121::ReadyToImport &&
            pack_queue.summary().ready == 1 &&
            queue.find(1)->planned_entry.path ==
                "imports/alpha.wmfproj" &&
            !queue.find(1)->planned_entry.registered,
        "pack ready mirrored planned registered false");

  // Bad manifest fails its item alone; a model
  // dropped after it still readies.
  imp::ImportQueue pack_queue2;
  dd::DropQueue121 mixed;
  mixed.bind_pack_queue(&pack_queue2);
  dd::DropFile121 bad_pack = drop_file(
      "fixtures/beta.wmfproj",
      {0x50, 0x4B, 0x03, 0x04, 0x14, 0x00});
  bad_pack.has_pack_manifest = true;
  bad_pack.pack_manifest = good_manifest("beta");
  bad_pack.pack_manifest.content_hash_verified = false;
  (void)mixed.enqueue(bad_pack, "imports");
  (void)mixed.enqueue(
      drop_file("fixtures/hero.glb", head_bytes("glTF\x02")),
      "imports");
  check(mixed.process_all(10) == 2 &&
            mixed.summary().failed == 1 &&
            mixed.summary().ready == 1 &&
            contains(mixed.find(1)->error,
                     "ImportPackHashNotVerified"),
        "bad pack manifest isolated model ready");
}

void test_batch() {
  dd::DropQueue121 queue;
  std::vector<dd::DropFile121> files;
  files.push_back(
      drop_file("fixtures/hero.glb", head_bytes("glTF\x02")));
  files.push_back(
      drop_file("fixtures/mystery.xyz", png_head()));
  files.push_back(
      drop_file("fixtures/fake.png", jpeg_head()));
  files.push_back(
      drop_file("fixtures/skin.png", png_head()));
  const dd::BatchResult121 batch =
      dd::drop_batch121(&queue, files, "imports");
  check(batch.error.empty() && batch.accepted == 2 &&
            batch.refused == 2 &&
            contains(batch.first_refusal,
                     "UnknownExtensionRefused") &&
            batch.per_file.size() == 4,
        "batch partial accepted refused isolated");
  check(queue.process_all(10) == 2 &&
            queue.summary().ready == 2,
        "batch accepted drain ready");

  const dd::DropQueue121 before = queue;
  const dd::BatchResult121 empty =
      dd::drop_batch121(&queue, {}, "imports");
  check(contains(empty.error, "EmptyDropRefused") &&
            queue == before,
        "empty batch refused whole untouched");
  std::vector<dd::DropFile121> huge;
  for (std::size_t i = 0; i < dd::kMaxDropFiles121 + 1; ++i)
    huge.push_back(drop_file("fixtures/skin.png",
                             png_head()));
  const dd::BatchResult121 oversize =
      dd::drop_batch121(&queue, huge, "imports");
  check(contains(oversize.error, "DropTooLargeRefused") &&
            queue == before,
        "oversize batch refused whole untouched");
  check(contains(dd::drop_batch121(nullptr, files, "")
                     .error,
                 "NullTarget"),
        "batch null queue refused named");
}

std::vector<dd::ZoneRect121> fixture_zones() {
  std::vector<dd::ZoneRect121> zones;
  dd::ZoneRect121 content;
  content.zone = dd::Zone121::ContentBrowser;
  content.x0 = 320.0f;
  content.y0 = 560.0f;
  content.x1 = 1280.0f;
  content.y1 = 776.0f;
  content.valid = true;
  zones.push_back(content);
  dd::ZoneRect121 viewport;
  viewport.zone = dd::Zone121::Viewport;
  viewport.x0 = 320.0f;
  viewport.y0 = 24.0f;
  viewport.x1 = 1280.0f;
  viewport.y1 = 560.0f;
  viewport.valid = true;
  zones.push_back(viewport);
  dd::ZoneRect121 outliner;
  outliner.zone = dd::Zone121::Outliner;
  outliner.x0 = 0.0f;
  outliner.y0 = 24.0f;
  outliner.x1 = 320.0f;
  outliner.y1 = 776.0f;
  outliner.valid = true;
  zones.push_back(outliner);
  dd::ZoneRect121 status;
  status.zone = dd::Zone121::StatusBar;
  status.x0 = 0.0f;
  status.y0 = 776.0f;
  status.x1 = 1280.0f;
  status.y1 = 800.0f;
  status.valid = true;
  zones.push_back(status);
  return zones;
}

void test_hover() {
  const std::vector<dd::ZoneRect121> zones =
      fixture_zones();
  dd::Hover121 hover;
  check(contains(dd::hover_over121(&hover, zones, 10, 10),
                 "NotHoveringRefused"),
        "over without enter refused named");
  check(contains(dd::hover_leave121(&hover),
                 "NotHoveringRefused"),
        "leave without enter refused named");
  check(contains(dd::hover_drop121(&hover, zones, 10, 10)
                     .error,
                 "NotHoveringRefused"),
        "drop without enter refused named");
  check(contains(dd::hover_enter121(&hover, 0, {}, zones,
                                    800, 650),
                 "EmptyDragRefused") &&
            !hover.hovering(),
        "enter zero files refused idle");
  check(dd::hover_enter121(&hover, 3,
                           {Kind::Model, Kind::Texture,
                            Kind::Script},
                           zones, 800, 650)
            .empty() &&
            hover.state == dd::HoverState121::HoverAccept &&
            hover.zone == dd::Zone121::ContentBrowser,
        "enter content browser hover accept");
  const dd::Hover121 hovering = hover;
  check(contains(dd::hover_enter121(&hover, 1, {}, zones,
                                    800, 650),
                 "AlreadyHoveringRefused") &&
            hover == hovering,
        "enter while hovering refused untouched");
  const float nan =
      std::numeric_limits<float>::quiet_NaN();
  check(contains(dd::hover_over121(&hover, zones, nan, 10),
                 "InvalidPositionRefused") &&
            hover == hovering,
        "over non-finite refused untouched");
  check(dd::hover_over121(&hover, zones, 800, 300).empty() &&
            hover.zone == dd::Zone121::Viewport &&
            hover.state == dd::HoverState121::HoverAccept,
        "over viewport accept");
  check(dd::hover_over121(&hover, zones, 100, 300).empty() &&
            hover.zone == dd::Zone121::Outliner &&
            hover.state == dd::HoverState121::HoverReject,
        "over outliner reject");
  check(contains(dd::hover_label121(hover,
                                    i18n::Language::En),
                 "Cannot drop here"),
        "reject label en");
  const dd::HoverDrop121 rejected =
      dd::hover_drop121(&hover, zones, 100, 300);
  check(!rejected.ok() &&
            contains(rejected.error,
                     "DropOutsideImportZoneRefused") &&
            contains(rejected.error, "zone=outliner") &&
            !hover.hovering() && hover.drops_rejected == 1,
        "terminal drop outside zone named drag ends");

  check(dd::hover_enter121(&hover, 2,
                           {Kind::Model, Kind::Model},
                           zones, 800, 650)
            .empty(),
        "re-enter after rejected drop");
  check(contains(dd::hover_label121(hover,
                                    i18n::Language::En),
                 "Drop to import 2 file(s) (Model)"),
        "accept label en kind mix deduped");
  check(contains(dd::hover_label121(hover,
                                    i18n::Language::ZhCn),
                 "松开以导入"),
        "accept label zh");
  const dd::HoverDrop121 dropped =
      dd::hover_drop121(&hover, zones, 800, 650);
  check(dropped.ok() &&
            dropped.zone == dd::Zone121::ContentBrowser &&
            dropped.file_count == 2 && !hover.hovering() &&
            hover.drops_accepted == 1 && hover.enters == 2 &&
            hover.overs == 2,
        "drop content accepted counters explicit");

  // Leave cancels; all-unknown kinds reject even
  // over an accepting zone; mixed kinds accept.
  check(dd::hover_enter121(&hover, 1, {Kind::Unknown},
                           zones, 800, 650)
            .empty() &&
            hover.state == dd::HoverState121::HoverReject,
        "all unknown kinds hover reject over content");
  check(dd::hover_leave121(&hover).empty() &&
            hover.cancelled == 1 && hover.leaves == 1 &&
            !hover.hovering(),
        "leave cancels counted");
  check(dd::hover_enter121(&hover, 2,
                           {Kind::Unknown, Kind::Audio},
                           zones, 800, 300)
            .empty() &&
            hover.state == dd::HoverState121::HoverAccept,
        "mixed kinds hover accept");
  (void)dd::hover_leave121(&hover);

  // Zone priority: first matching rect wins; an
  // invalid rect shape is a named refusal.
  std::vector<dd::ZoneRect121> overlap = zones;
  dd::ZoneRect121 broad;
  broad.zone = dd::Zone121::OtherPanel;
  broad.x0 = 0.0f;
  broad.y0 = 0.0f;
  broad.x1 = 1280.0f;
  broad.y1 = 800.0f;
  broad.valid = true;
  overlap.push_back(broad);
  dd::Zone121 zone = dd::Zone121::None;
  check(dd::zone_at121(overlap, 800, 650, &zone).empty() &&
            zone == dd::Zone121::ContentBrowser,
        "zone priority first match wins");
  std::vector<dd::ZoneRect121> broken;
  dd::ZoneRect121 bad = broad;
  bad.x1 = -5.0f;
  broken.push_back(bad);
  check(contains(dd::zone_at121(broken, 10, 10, &zone),
                 "InvalidZoneRectRefused"),
        "invalid zone rect refused named");
  check(contains(dd::describe_hover121(hover),
                 "real_os_drag_drop=NOT_VERIFIED"),
        "describe hover not verified");
}

void test_toast_spec() {
  dd::DropOutcome121 outcome;
  outcome.accepted = 3;
  outcome.ready = 3;
  ts::PushSpec120 spec =
      dd::toast_spec121(outcome, i18n::Language::En);
  check(spec.level == ts::Level120::Success &&
            spec.title == "Import ready" &&
            spec.ttl_s == ts::kDefaultTtlSeconds120 &&
            spec.dedup_key == "dragdrop.import" &&
            contains(spec.message, "ready=3"),
        "toast spec all ready success");
  outcome.refused = 1;
  outcome.first_refusal =
      "DragDrop121:UnknownExtensionRefused:path=x";
  spec = dd::toast_spec121(outcome, i18n::Language::En);
  check(spec.level == ts::Level120::Warning &&
            spec.title == "Import partly refused" &&
            contains(spec.message, "refused=1") &&
            contains(spec.message, "UnknownExtensionRefused"),
        "toast spec partial warning first refusal");
  dd::DropOutcome121 none;
  none.refused = 2;
  none.first_refusal = "DragDrop121:EmptyFileRefused";
  spec = dd::toast_spec121(none, i18n::Language::ZhCn);
  check(spec.level == ts::Level120::Error &&
            spec.ttl_s == 0.0 && spec.title == "导入失败",
        "toast spec none accepted sticky error zh");
  // The spec really pushes through toast120.
  ts::ToastQueue120 toasts;
  const ts::PushResult120 pushed =
      ts::push_toast120(&toasts, spec, 0.0);
  check(pushed.ok() && toasts.toasts.size() == 1 &&
            toasts.toasts.front().sticky(),
        "toast spec pushes sticky error toast");
}

void test_atlas() {
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114,
        "atlas codepoints over 114 table");
  const auto in_merge = [&codepoints](std::uint32_t cp) {
    return std::binary_search(
        codepoints.merge_codepoints.begin(),
        codepoints.merge_codepoints.end(), cp);
  };
  bool drawn_covered = true;
  std::size_t drawn_cps = 0;
  for (const std::string& text : dd::drawn_zh_copy121()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      drawn_covered = false;
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      ++drawn_cps;
      if (!in_merge(cp)) drawn_covered = false;
    }
  }
  check(drawn_covered && drawn_cps > 0,
        "every drawn dragdrop zh codepoint in merge set");
  check(i18n::authored_dragdrop_zh_copy106().size() ==
            dd::drawn_zh_copy121().size(),
        "authored dragdrop copy lockstep size");
  std::printf(
      "EVIDENCE atlas merge=%zu authored_extra=%zu "
      "drawn_zh_cps=%zu\n",
      codepoints.merge_codepoints.size(),
      codepoints.authored_extra_count, drawn_cps);
  UiContext ui;
  check(ui.init().ok(), "ui init for atlas");
  check(ui.cjk_merged() &&
            ui.cjk_glyph_count() ==
                codepoints.merge_codepoints.size(),
        "ui atlas full merge incl dragdrop copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  bool glyphs = font != nullptr;
  for (const std::string& text : dd::drawn_zh_copy121()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      glyphs = false;
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      if (font != nullptr &&
          font->FindGlyphNoFallback(
              static_cast<ImWchar>(cp)) == nullptr)
        glyphs = false;
    }
  }
  check(glyphs, "dragdrop zh glyphs resolve no fallback");
  (void)ui.end_frame();
  ui.shutdown();
}
// CPU rasterizer over draw data sampling the
// atlas RGBA alpha (cut-110/113/118/119 route).
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}


// Queue fixture for the frames: two ready items
// listed in the Content Browser strip.
dd::DropQueue121 fixture_queue() {
  dd::DropQueue121 queue;
  (void)queue.enqueue(
      drop_file("fixtures/hero.glb", head_bytes("glTF\x02")),
      "imports");
  (void)queue.enqueue(
      drop_file("fixtures/skin.png", png_head()), "imports");
  (void)queue.enqueue(
      drop_file("fixtures/logic.aicl",
                head_bytes("fn main() {}\n")),
      "imports");
  (void)queue.process_all(10);
  return queue;
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 800;
  const th::Theme theme = th::dark_theme();
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0, "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };
  const auto render_whole =
      [&](const dd::DropQueue121& queue,
          const dd::Hover121& hover,
          ts::ToastQueue120* toasts,
          const s110::EditorSettings110& settings,
          dd::WholeWindowProbe121* probe) {
        i18n::I18nState state = settings.language;
        const s111::LocalizedCopy111 copy =
            s111::build_localized_copy111(
                rc::app_i18n_table118(), &state);
        check(copy.ok(), "frame copy builds");
        ui.begin_frame({}, static_cast<std::uint32_t>(width),
                       static_cast<std::uint32_t>(height), 1.0f,
                       1.0f / 60.0f);
        const std::string error =
            dd::render_whole_window121(queue, hover, toasts,
                                       settings, copy, theme,
                                       1.0, probe);
        ImDrawData* draw = ui.end_frame();
        check(draw != nullptr && draw->TotalVtxCount > 0,
              "frame draw data");
        return error;
      };
  const auto region_gray28 = [&](const std::vector<std::uint8_t>& image,
                                 int x0, int y0, int x1,
                                 int y1) {
    std::size_t count = 0;
    for (int y = y0; y < y1; ++y)
      for (int x = x0; x < x1; ++x) {
        const std::size_t pixel =
            (static_cast<std::size_t>(y) *
                 static_cast<std::size_t>(width) +
             static_cast<std::size_t>(x)) *
            4;
        if (image[pixel] == 28 && image[pixel + 1] == 28 &&
            image[pixel + 2] == 28)
          ++count;
      }
    return count;
  };

  dd::DropQueue121 queue = fixture_queue();
  check(queue.summary().ready == 3, "fixture three ready");
  s110::EditorSettings110 en_settings =
      s111::default_app_settings111();

  // Layout pass to learn the mirrored zone rects,
  // then drive the hover machine against them.
  ts::ToastQueue120 no_toasts;
  dd::Hover121 idle;
  dd::WholeWindowProbe121 layout;
  check(render_whole(queue, idle, &no_toasts, en_settings,
                     &layout)
            .empty() &&
            layout.zones.size() == 4 &&
            layout.view_menu_items == 68 &&
            layout.dock_seed_entries == 68 &&
            layout.menu_labels == 3 &&
            layout.panel_titles == 8 &&
            layout.queue_rows == 3,
        "layout probe chrome panels 68 queue rows");
  const std::vector<dd::ZoneRect121> zones = layout.zones;
  const dd::ZoneRect121& content = zones.front();
  const float content_cx = (content.x0 + content.x1) * 0.5f;
  const float content_cy = (content.y0 + content.y1) * 0.5f;

  // EN hover accept over the Content Browser.
  dd::Hover121 hover;
  check(dd::hover_enter121(&hover, 3,
                           {Kind::Model, Kind::Texture,
                            Kind::Script},
                           zones, content_cx, content_cy)
            .empty() &&
            hover.state == dd::HoverState121::HoverAccept,
        "frame hover enter accept");
  dd::WholeWindowProbe121 hover_probe;
  check(render_whole(queue, hover, &no_toasts, en_settings,
                     &hover_probe)
            .empty(),
        "en hover whole window renders");
  check(hover_probe.hover.drawn && hover_probe.hover.accept &&
            hover_probe.hover.zone ==
                dd::Zone121::ContentBrowser &&
            contains(hover_probe.hover.label,
                     "Drop to import 3 file(s)"),
        "en hover probe drawn accept label");
  const std::vector<std::uint8_t> hover_image =
      capture("dragdrop121_en_hover.png");
  check(region_gray28(hover_image,
                      static_cast<int>(content.x0) + 8,
                      static_cast<int>(content.y1) - 56,
                      static_cast<int>(content.x0) + 420,
                      static_cast<int>(content.y1) - 8) > 1000,
        "en hover label chip rasterized");

  // Reject hover over the Outliner renders the
  // warning outline + cannot-drop label.
  check(dd::hover_over121(&hover, zones, 100, 300).empty() &&
            hover.state == dd::HoverState121::HoverReject,
        "frame hover over outliner reject");
  dd::WholeWindowProbe121 reject_probe;
  check(render_whole(queue, hover, &no_toasts, en_settings,
                     &reject_probe)
            .empty() &&
            reject_probe.hover.drawn &&
            !reject_probe.hover.accept &&
            contains(reject_probe.hover.label,
                     "Cannot drop here"),
        "reject hover probe drawn label");
  const dd::HoverDrop121 dropped =
      dd::hover_drop121(&hover, zones, content_cx, content_cy);
  check(dropped.ok() && !hover.hovering(),
        "frame drop terminal accepted");

  // EN import result: toast120 success over the
  // queue listing.
  dd::DropOutcome121 outcome;
  outcome.accepted = 3;
  outcome.ready = 3;
  ts::ToastQueue120 toasts;
  check(ts::push_toast120(
            &toasts,
            dd::toast_spec121(outcome, i18n::Language::En),
            0.5)
            .ok(),
        "result toast pushed");
  dd::WholeWindowProbe121 result_probe;
  check(render_whole(queue, hover, &toasts, en_settings,
                     &result_probe)
            .empty() &&
            result_probe.toast_overlay.drawn == 1 &&
            result_probe.toast_overlay.success_drawn == 1 &&
            !result_probe.hover.drawn,
        "en result probe toast success hover idle");
  const std::vector<std::uint8_t> result_image =
      capture("dragdrop121_en_result.png");
  check(region_gray28(result_image, 900, 380, width,
                      height - 30) > 5000,
        "en result toast card rasterized");

  // ZH hover + result over the same shapes.
  s110::EditorSettings110 zh_settings = en_settings;
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              rc::app_registry118())
            .empty(),
        "zh settings");
  dd::Hover121 zh_hover;
  check(dd::hover_enter121(&zh_hover, 3,
                           {Kind::Model, Kind::Texture,
                            Kind::Script},
                           zones, content_cx, content_cy)
            .empty(),
        "zh hover enter");
  dd::WholeWindowProbe121 zh_hover_probe;
  check(render_whole(queue, zh_hover, &no_toasts,
                     zh_settings, &zh_hover_probe)
            .empty() &&
            zh_hover_probe.hover.drawn &&
            contains(zh_hover_probe.hover.label,
                     "松开以导入"),
        "zh hover probe drawn label");
  capture("dragdrop121_zh_hover.png");
  (void)dd::hover_leave121(&zh_hover);
  ts::ToastQueue120 zh_toasts;
  check(ts::push_toast120(
            &zh_toasts,
            dd::toast_spec121(outcome, i18n::Language::ZhCn),
            0.5)
            .ok(),
        "zh result toast pushed");
  dd::WholeWindowProbe121 zh_result_probe;
  check(render_whole(queue, zh_hover, &zh_toasts,
                     zh_settings, &zh_result_probe)
            .empty() &&
            zh_result_probe.view_menu_items == 68 &&
            zh_result_probe.toast_overlay.drawn == 1,
        "zh result probe panels toast");
  std::printf(
      "EVIDENCE zh hover x0=%.1f y0=%.1f x1=%.1f y1=%.1f "
      "label=%s\n",
      zh_hover_probe.hover.x0, zh_hover_probe.hover.y0,
      zh_hover_probe.hover.x1, zh_hover_probe.hover.y1,
      zh_hover_probe.hover.label.c_str());
  capture("dragdrop121_zh_result.png");

  // Null toast queue / broken theme refuse named.
  ui.begin_frame({}, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  check(contains(dd::render_whole_window121(
                     queue, idle, nullptr, en_settings,
                     s111::LocalizedCopy111(), theme, 0.0,
                     nullptr),
                 "NullTarget"),
        "whole window null toasts refused named");
  th::Theme broken = theme;
  broken.tokens.clear();
  dd::HoverProbe121 broken_probe;
  check(!dd::render_hover121(zh_hover, broken,
                             i18n::Language::En,
                             &broken_probe)
             .empty(),
        "invalid theme hover refused named");
  (void)ui.end_frame();
  ui.shutdown();
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance121-20261227";
  test_flags_registry();
  test_classify();
  test_queue();
  test_pack_delegation();
  test_batch();
  test_hover();
  test_toast_spec();
  test_atlas();
  test_frames(dir);
  std::printf("editor121 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
