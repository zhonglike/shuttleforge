#pragma once

// Shuttleforge editor, 121st cut B group
// (2026-12-27): drag-and-drop file import data
// layer. Until this cut the only import path was
// the programmatic import55 queue (Model Forge
// .wmfproj packs with a caller-validated
// manifest, surfaced through the actions94
// import_content session); there was no way to
// drop ordinary asset files -- a model, a
// texture, a sound, a scene, an AICL script --
// onto the editor and have them classified,
// queued and reported. This cut adds:
//
//   1. File classification: extension table for
//      model / texture / audio / scene / script /
//      material / pack, cross-checked against
//      magic bytes / content sniffing of a
//      caller-supplied head (the data layer never
//      reads files; the host stats and reads the
//      head). A known extension whose magic
//      contradicts it is a named mismatch refusal
//      (a renamed file does not slip through); an
//      unknown extension is a named refusal that
//      reports what the magic sniffed as; .aicl
//      and .aijs are the same script format and
//      classify identically (format_id "aicl").
//      Formats without magic (TGA, OBJ, text
//      scripts/scenes) sniff as text: a NUL byte
//      in the head is a mismatch. An empty file,
//      a directory path, an empty / oversize /
//      NUL-bearing path are all named refusals.
//   2. Drop import queue mirroring the import55
//      contract: queued -> ready_to_import |
//      failed, cancelled from queued, retry from
//      failed with an attempt cap, failure
//      isolation (one bad file fails alone, the
//      batch and the drain continue), duplicate
//      active source named, queued-capacity cap
//      named, destination collision against the
//      Content Browser and against ready planned
//      entries failing its item at step time.
//      Ready means classified + a planned
//      ContentEntry with registered=false: no
//      real copy/register importer exists yet, so
//      nothing here claims an asset was imported
//      and formal_assets stays 0 (import55
//      caliber). .wmfproj pack drops delegate to
//      the existing import55 queue (the
//      content_import queue behind actions94):
//      the drop layer does not parse the
//      container, so a pack drop needs the
//      caller-validated manifest import55
//      defines, and without one -- or without a
//      bound pack queue -- it refuses by name
//      with both queues untouched.
//   3. Hover state machine: idle ->
//      hover_accept / hover_reject -> idle, over
//      host-supplied zone rects (Content Browser
//      and Viewport accept imports; Outliner /
//      Inspector / status bar / other panels
//      reject by zone name; first matching rect
//      wins). enter / over / leave / drop event
//      order violations and non-finite
//      coordinates are named refusals with the
//      hover state byte-identical. A terminal
//      drop outside an import zone is a named
//      refusal that ends the drag (the OS drag
//      is over; the import queue is untouched).
//      A drag whose files are all unknown kinds
//      hovers as reject even over an accepting
//      zone. Every transition is counted.
//   4. Hover overlay rendering: the accepting
//      zone is outlined in the accent token with
//      a themed label chip ("Drop to import N
//      file(s)" + kind summary); a rejecting
//      hover outlines in warning with "Cannot
//      drop here". No new colour is invented
//      (108 token layer). Rendering never
//      mutates the hover state. The drop outcome
//      is reported through the toast120 layer:
//      toast_spec121 builds the success /
//      warning (partial) / error spec the host
//      pushes, so an import result is a real
//      toast, not a status-bar overwrite.
//   5. Registration verdict: drag-and-drop is a
//      behaviour plus a transient overlay, not a
//      panel -- no dock slot, no View-menu
//      toggle, no visibility state (the toast120
//      / command-palette precedent). It is
//      therefore NOT registered; the app
//      registry stays at 68 panels, the View
//      menu / dock seed / settings visibility
//      rows stay 68, the i18n app table stays
//      114 entries and the palette catalog stays
//      113 commands. The only ripple is the
//      authored zh copy below, listed in
//      i18n106::authored_dragdrop_zh_copy106 and
//      merged into the CJK atlas by
//      editor_cjk112.h, with drawn-zh coverage
//      asserted in test_editor121.
//   6. EditorApp wiring (editor_app.cpp):
//      drag_enter121 / drag_over121 /
//      drag_leave121 feed the hover machine with
//      zone rects from the frame probe (Content
//      Browser window rect, viewport rect);
//      drop_files121 is the drop path API entry
//      -- OS paths in, the app stats each file
//      and reads its head, enqueues the batch
//      into the drop queue (packs delegate to
//      the actions94 import55 queue), drains it
//      with failure isolation and pushes the
//      toast120 result. The hover overlay draws
//      above the toast stack, under the command
//      palette.
//
// Honest gaps: real window / real OS drag-and-
// drop / real click / GPU upload NOT_VERIFIED
// (injected state + CPU rasterisation only; no
// platform drag source is wired -- the host
// entry points above are what a platform layer
// would call); real import (file copy /
// register) NOT_VERIFIED, ready is
// classified+planned only; EditorApp::frame
// needs an RHI device, so the whole-window
// evidence mirrors the editor chrome around the
// real hover overlay, queue listing and toast
// stack (the 111th-120th cut pattern), it is
// not a captured EditorApp frame. A3 is not
// authorised (a3_online_authorized=false); no
// claim of surpassing UE is made. Including
// this header needs the vendored ImGui include
// path; only .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
// BringWindowToDisplayFront: see editor_toast120.h
// -- a transient overlay window not begun every
// frame sinks behind the dock windows in ImGui's
// display order; the hover overlay is begun idle
// every frame and brought to the front when it
// draws, instead of stealing keyboard focus.
#include "imgui_internal.h"
#include "weftforge/editor/editor_content_import55.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_toast120.h"

namespace wf::editor::dragdrop121 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealOsDragDropVerified = false;
inline constexpr bool kRealImportVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
// Behaviour + overlay, not a panel: no registry
// entry, the app panel count stays 68 (note 5).
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr std::size_t kAppPanelCount121 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kDefaultCapacity121 = 64;
inline constexpr std::size_t kMaxDropFiles121 = 256;
inline constexpr std::size_t kMaxPathBytes121 = 1024;
inline constexpr std::size_t kHeadBytes121 = 64;
inline constexpr std::uint32_t kMaxAttempts121 = 3;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("DragDrop121:") + name + ":" + ctx;
}
inline bool finite(float value) {
  return std::isfinite(value);
}
}  // namespace detail

// ---- File kinds -----------------------------------
enum class FileKind121 {
  Unknown,
  Model,
  Texture,
  Audio,
  Scene,
  Script,
  Material,
  Pack,
};

inline const char* kind_name121(FileKind121 kind) {
  switch (kind) {
    case FileKind121::Unknown: return "unknown";
    case FileKind121::Model: return "model";
    case FileKind121::Texture: return "texture";
    case FileKind121::Audio: return "audio";
    case FileKind121::Scene: return "scene";
    case FileKind121::Script: return "script";
    case FileKind121::Material: return "material";
    case FileKind121::Pack: return "pack";
  }
  return "unknown";
}

// Planned ContentEntry kind (shell model). Pack
// and Unknown plan as Other, exactly as import55
// plans its pack entries.
inline shell::AssetKind2 asset_kind121(FileKind121 kind) {
  switch (kind) {
    case FileKind121::Model: return shell::AssetKind2::Mesh;
    case FileKind121::Texture:
      return shell::AssetKind2::Texture;
    case FileKind121::Audio: return shell::AssetKind2::Audio;
    case FileKind121::Scene: return shell::AssetKind2::Scene;
    case FileKind121::Script:
      return shell::AssetKind2::Script;
    case FileKind121::Material:
      return shell::AssetKind2::Material;
    case FileKind121::Pack:
    case FileKind121::Unknown:
      return shell::AssetKind2::Other;
  }
  return shell::AssetKind2::Other;
}

enum class Sniff121 {
  NotProvided,   // no head bytes; extension decided
  Matched,       // magic / text shape agrees
  Inconclusive,  // head shorter than the magic, prefix ok
  Mismatched,    // magic contradicts the extension
};

inline const char* sniff_name121(Sniff121 sniff) {
  switch (sniff) {
    case Sniff121::NotProvided: return "not_provided";
    case Sniff121::Matched: return "matched";
    case Sniff121::Inconclusive: return "inconclusive";
    case Sniff121::Mismatched: return "mismatched";
  }
  return "unknown";
}

// ---- Path shape -----------------------------------
// A dropped path is an OS path (forward or back
// slashes, possibly absolute); only its file name
// is planned into the project. Fixtures use
// neutral placeholder paths.
inline std::string file_name121(const std::string& path) {
  const std::size_t slash = path.find_last_of("/\\");
  return slash == std::string::npos
             ? path
             : path.substr(slash + 1);
}

inline std::string extension121(const std::string& path) {
  const std::string name = file_name121(path);
  const std::size_t dot = name.rfind('.');
  if (dot == std::string::npos || dot == 0 ||
      dot + 1 >= name.size())
    return "";
  return shell::lower_ascii(name.substr(dot + 1));
}

// "" when the dropped path shape may proceed.
inline std::string validate_drop_path121(
    const std::string& path) {
  if (path.empty())
    return detail::err("EmptyPathRefused", "path_empty");
  if (path.size() > kMaxPathBytes121)
    return detail::err(
        "PathTooLongRefused",
        "bytes=" + std::to_string(path.size()) +
            ":max=" + std::to_string(kMaxPathBytes121));
  if (path.find('\0') != std::string::npos)
    return detail::err("PathNulRefused", "nul_byte_in_path");
  if (path.back() == '/' || path.back() == '\\')
    return detail::err("DirectoryDropRefused",
                       "path=" + path +
                           ":folders_not_imported");
  const std::string name = file_name121(path);
  if (name.empty() || name == "." || name == "..")
    return detail::err("FileNameInvalidRefused",
                       "path=" + path);
  return "";
}

// ---- Extension table ------------------------------
// Aligned with shell::classify_asset, plus the
// pack extension. .aicl and .aijs are one format.
struct Format121 {
  const char* extension;
  FileKind121 kind;
  const char* format_id;
};

inline const std::vector<Format121>& formats121() {
  static const std::vector<Format121> table = {
      {"gltf", FileKind121::Model, "gltf"},
      {"glb", FileKind121::Model, "glb"},
      {"obj", FileKind121::Model, "obj"},
      {"fbx", FileKind121::Model, "fbx"},
      {"png", FileKind121::Texture, "png"},
      {"jpg", FileKind121::Texture, "jpeg"},
      {"jpeg", FileKind121::Texture, "jpeg"},
      {"tga", FileKind121::Texture, "tga"},
      {"exr", FileKind121::Texture, "exr"},
      {"hdr", FileKind121::Texture, "hdr"},
      {"dds", FileKind121::Texture, "dds"},
      {"ktx", FileKind121::Texture, "ktx"},
      {"bmp", FileKind121::Texture, "bmp"},
      {"gif", FileKind121::Texture, "gif"},
      {"wav", FileKind121::Audio, "wav"},
      {"ogg", FileKind121::Audio, "ogg"},
      {"mp3", FileKind121::Audio, "mp3"},
      {"flac", FileKind121::Audio, "flac"},
      {"wfscene", FileKind121::Scene, "wfscene"},
      {"json", FileKind121::Scene, "json"},
      {"aicl", FileKind121::Script, "aicl"},
      {"aijs", FileKind121::Script, "aicl"},
      {"wfmat", FileKind121::Material, "wfmat"},
      {"material", FileKind121::Material, "wfmat"},
      {"wmfproj", FileKind121::Pack, "wmfproj"},
  };
  return table;
}

inline const Format121* format_for_extension121(
    const std::string& extension) {
  for (const Format121& format : formats121())
    if (extension == format.extension) return &format;
  return nullptr;
}

// ---- Magic / content sniffing ---------------------
namespace detail {

// One magic alternative: bytes at `offset`.
struct Magic121 {
  std::size_t offset;
  std::vector<std::uint8_t> bytes;
};

inline std::vector<std::uint8_t> bytes_of(const char* text) {
  std::vector<std::uint8_t> out;
  for (const char* p = text; *p != '\0'; ++p)
    out.push_back(static_cast<std::uint8_t>(*p));
  return out;
}

// Magic alternatives per format_id; empty means a
// text format (sniffed by shape, not magic).
inline std::vector<Magic121> magics_for121(
    const std::string& format_id) {
  std::vector<Magic121> out;
  const auto add = [&out](std::size_t offset,
                          std::vector<std::uint8_t> bytes) {
    Magic121 magic;
    magic.offset = offset;
    magic.bytes = std::move(bytes);
    out.push_back(std::move(magic));
  };
  if (format_id == "png")
    add(0, {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A});
  else if (format_id == "jpeg")
    add(0, {0xFF, 0xD8, 0xFF});
  else if (format_id == "gif") {
    add(0, bytes_of("GIF87a"));
    add(0, bytes_of("GIF89a"));
  } else if (format_id == "bmp")
    add(0, bytes_of("BM"));
  else if (format_id == "dds")
    add(0, bytes_of("DDS "));
  else if (format_id == "ktx")
    add(0, {0xAB, 0x4B, 0x54, 0x58, 0x20, 0x31, 0x31,
            0xBB, 0x0D, 0x0A, 0x1A, 0x0A});
  else if (format_id == "exr")
    add(0, {0x76, 0x2F, 0x31, 0x01});
  else if (format_id == "hdr")
    add(0, bytes_of("#?"));
  else if (format_id == "glb")
    add(0, bytes_of("glTF"));
  else if (format_id == "fbx")
    add(0, bytes_of("Kaydara FBX Binary"));
  else if (format_id == "wav") {
    // RIFF chunk with the WAVE form type at 8.
    add(0, bytes_of("RIFF"));
    add(8, bytes_of("WAVE"));
  } else if (format_id == "ogg")
    add(0, bytes_of("OggS"));
  else if (format_id == "mp3") {
    add(0, bytes_of("ID3"));
    add(0, {0xFF, 0xFB});
    add(0, {0xFF, 0xF3});
    add(0, {0xFF, 0xF2});
  } else if (format_id == "flac")
    add(0, bytes_of("fLaC"));
  else if (format_id == "wmfproj") {
    // Stored-entry ZIP container (import55 shape).
    add(0, {0x50, 0x4B, 0x03, 0x04});
    add(0, {0x50, 0x4B, 0x05, 0x06});
  }
  return out;
}

inline bool is_text_format121(const std::string& format_id) {
  return format_id == "obj" || format_id == "gltf" ||
         format_id == "wfscene" || format_id == "json" ||
         format_id == "aicl" || format_id == "wfmat" ||
         format_id == "tga";
}

// Text shape: no NUL, no C0 controls besides
// tab/newline/carriage-return. Bytes >= 0x80 are
// allowed (UTF-8 copy in scripts and scenes).
// TGA has no magic and a binary header, so it is
// extension-decided: only a contradicting known
// magic (checked by the caller) refuses it.
inline bool text_shape121(
    const std::vector<std::uint8_t>& head) {
  for (std::uint8_t byte : head) {
    if (byte == 0) return false;
    if (byte < 0x20 && byte != '\t' && byte != '\n' &&
        byte != '\r')
      return false;
  }
  return true;
}

inline bool json_shape121(
    const std::vector<std::uint8_t>& head) {
  for (std::uint8_t byte : head) {
    if (byte == ' ' || byte == '\t' || byte == '\n' ||
        byte == '\r')
      continue;
    return byte == '{';
  }
  return false;
}

// Matched / Inconclusive (head is a strict prefix
// of a magic) / Mismatched for one format. WAV
// needs both magics; the rest are alternatives.
inline Sniff121 sniff_format121(
    const std::string& format_id,
    const std::vector<std::uint8_t>& head) {
  if (head.empty()) return Sniff121::NotProvided;
  if (is_text_format121(format_id)) {
    if (format_id == "tga") return Sniff121::Inconclusive;
    if (!text_shape121(head)) return Sniff121::Mismatched;
    if (format_id == "gltf" || format_id == "wfscene" ||
        format_id == "json") {
      if (!json_shape121(head)) return Sniff121::Mismatched;
    }
    return Sniff121::Matched;
  }
  const std::vector<Magic121> magics =
      magics_for121(format_id);
  const bool all_required = format_id == "wav";
  bool any_prefix = false;
  bool all_matched = true;
  for (const Magic121& magic : magics) {
    const std::size_t need = magic.offset + magic.bytes.size();
    if (head.size() >= need) {
      bool equal = true;
      for (std::size_t i = 0; i < magic.bytes.size(); ++i)
        if (head[magic.offset + i] != magic.bytes[i])
          equal = false;
      if (equal && !all_required) return Sniff121::Matched;
      if (!equal) all_matched = false;
    } else {
      // Head ends inside this magic: consistent so
      // far means inconclusive, not a mismatch.
      bool prefix = true;
      for (std::size_t i = 0;
           i < magic.bytes.size() &&
           magic.offset + i < head.size();
           ++i)
        if (head[magic.offset + i] != magic.bytes[i])
          prefix = false;
      if (prefix)
        any_prefix = true;
      else
        all_matched = false;
    }
  }
  if (all_required && all_matched && !any_prefix)
    return Sniff121::Matched;
  if (any_prefix && all_matched)
    return Sniff121::Inconclusive;
  if (all_required && any_prefix)
    return Sniff121::Inconclusive;
  return Sniff121::Mismatched;
}

// First format whose magic fully matches the head,
// "" when none does. Used to name what a refused
// file actually looks like.
inline std::string sniff_any121(
    const std::vector<std::uint8_t>& head) {
  std::set<std::string> seen;
  for (const Format121& format : formats121()) {
    if (!seen.insert(format.format_id).second) continue;
    if (is_text_format121(format.format_id)) continue;
    if (sniff_format121(format.format_id, head) ==
        Sniff121::Matched)
      return format.format_id;
  }
  return "";
}

}  // namespace detail

struct Classify121 {
  std::string error;  // "" when classified
  FileKind121 kind = FileKind121::Unknown;
  std::string format_id;
  std::string extension;
  Sniff121 sniff = Sniff121::NotProvided;
  bool ok() const { return error.empty(); }
};

// Classify one dropped file by extension, cross-
// checked against the head bytes the host read
// (up to kHeadBytes121; more is a named refusal
// so the contract stays explicit). size_bytes is
// the host's stat; 0 is an empty file.
inline Classify121 classify_file121(
    const std::string& path, std::uint64_t size_bytes,
    const std::vector<std::uint8_t>& head) {
  Classify121 out;
  out.extension = extension121(path);
  out.error = validate_drop_path121(path);
  if (!out.error.empty()) return out;
  if (head.size() > kHeadBytes121) {
    out.error = detail::err(
        "HeadTooLongRefused",
        "path=" + path +
            ":head_bytes=" + std::to_string(head.size()) +
            ":max=" + std::to_string(kHeadBytes121));
    return out;
  }
  if (size_bytes == 0 && !head.empty()) {
    out.error = detail::err(
        "SizeHeadContradictionRefused",
        "path=" + path + ":size_bytes=0:head_bytes=" +
            std::to_string(head.size()));
    return out;
  }
  if (size_bytes > 0 &&
      head.size() > size_bytes) {
    out.error = detail::err(
        "HeadExceedsSizeRefused",
        "path=" + path +
            ":size_bytes=" + std::to_string(size_bytes) +
            ":head_bytes=" + std::to_string(head.size()));
    return out;
  }
  if (size_bytes == 0) {
    out.error = detail::err("EmptyFileRefused",
                            "path=" + path);
    return out;
  }
  const Format121* format =
      format_for_extension121(out.extension);
  if (format == nullptr) {
    const std::string sniffed = detail::sniff_any121(head);
    out.sniff = sniffed.empty() ? Sniff121::NotProvided
                                : Sniff121::Matched;
    out.error = detail::err(
        "UnknownExtensionRefused",
        "path=" + path + ":ext=" +
            (out.extension.empty() ? std::string("(none)")
                                   : out.extension) +
            ":sniffed=" +
            (sniffed.empty() ? std::string("none") : sniffed));
    return out;
  }
  out.kind = format->kind;
  out.format_id = format->format_id;
  out.sniff = detail::sniff_format121(out.format_id, head);
  if (out.sniff == Sniff121::Mismatched) {
    const std::string sniffed = detail::sniff_any121(head);
    out.error = detail::err(
        "MagicMismatchRefused",
        "path=" + path + ":ext=" + out.extension +
            ":expected_format=" + out.format_id +
            ":sniffed=" +
            (sniffed.empty() ? std::string("none") : sniffed));
    out.kind = FileKind121::Unknown;
    return out;
  }
  // TGA is extension-decided, but a head that is
  // plainly another known format is a rename.
  if (out.format_id == "tga" && !head.empty()) {
    const std::string sniffed = detail::sniff_any121(head);
    if (!sniffed.empty()) {
      out.sniff = Sniff121::Mismatched;
      out.error = detail::err(
          "MagicMismatchRefused",
          "path=" + path + ":ext=tga:expected_format=tga"
          ":sniffed=" +
              sniffed);
      out.kind = FileKind121::Unknown;
      return out;
    }
  }
  return out;
}

// ---- Copy (en / zh, authored) ---------------------
// Every zh string this layer or EditorApp's drop
// events draw. Keep in lockstep with
// i18n106::authored_dragdrop_zh_copy106;
// test_editor121 asserts atlas coverage of
// drawn_zh_copy121().
struct Copy121 {
  std::string drop_to_import = "Drop to import";
  std::string cannot_drop_here = "Cannot drop here";
  std::string files = "file(s)";
  std::string import_ready = "Import ready";
  std::string import_partial = "Import partly refused";
  std::string import_failed = "Import failed";
  std::string queued = "queued";
  std::string ready = "ready";
  std::string failed = "failed";
  std::string refused = "refused";
  std::string model = "Model";
  std::string texture = "Texture";
  std::string audio = "Audio";
  std::string scene = "Scene";
  std::string script = "Script";
  std::string material = "Material";
  std::string pack = "Pack";
  std::string unknown = "Unknown";
  std::string kind_label(FileKind121 kind) const {
    switch (kind) {
      case FileKind121::Model: return model;
      case FileKind121::Texture: return texture;
      case FileKind121::Audio: return audio;
      case FileKind121::Scene: return scene;
      case FileKind121::Script: return script;
      case FileKind121::Material: return material;
      case FileKind121::Pack: return pack;
      case FileKind121::Unknown: return unknown;
    }
    return unknown;
  }
};

inline Copy121 copy121(i18n106::Language language) {
  Copy121 copy;
  if (language != i18n106::Language::ZhCn) return copy;
  copy.drop_to_import = "松开以导入";
  copy.cannot_drop_here = "此处不能放置";
  copy.files = "个文件";
  copy.import_ready = "导入已就绪";
  copy.import_partial = "导入部分被拒绝";
  copy.import_failed = "导入失败";
  copy.queued = "已排队";
  copy.ready = "已就绪";
  copy.failed = "已失败";
  copy.refused = "已拒绝";
  copy.model = "模型";
  copy.texture = "纹理";
  copy.audio = "音频";
  copy.scene = "场景";
  copy.script = "脚本";
  copy.material = "材质";
  copy.pack = "资源包";
  copy.unknown = "未知";
  return copy;
}

inline std::vector<std::string> drawn_zh_copy121() {
  const Copy121 copy = copy121(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(copy.drop_to_import);
  out.push_back(copy.cannot_drop_here);
  out.push_back(copy.files);
  out.push_back(copy.import_ready);
  out.push_back(copy.import_partial);
  out.push_back(copy.import_failed);
  out.push_back(copy.queued);
  out.push_back(copy.ready);
  out.push_back(copy.failed);
  out.push_back(copy.refused);
  out.push_back(copy.model);
  out.push_back(copy.texture);
  out.push_back(copy.audio);
  out.push_back(copy.scene);
  out.push_back(copy.script);
  out.push_back(copy.material);
  out.push_back(copy.pack);
  out.push_back(copy.unknown);
  return out;
}

// ---- Drop import queue ----------------------------
// One dropped file as the host presents it: OS
// path, stat size, head bytes, and -- for packs
// only -- the caller-validated manifest import55
// requires (has_pack_manifest false otherwise).
struct DropFile121 {
  std::string path;
  std::uint64_t size_bytes = 0;
  std::vector<std::uint8_t> head;
  bool has_pack_manifest = false;
  import55::PackManifest pack_manifest;
};

enum class DropState121 {
  Queued,
  ReadyToImport,  // classified + planned; NOT imported
  Failed,
  Cancelled,
};

inline const char* drop_state_name121(DropState121 state) {
  switch (state) {
    case DropState121::Queued: return "queued";
    case DropState121::ReadyToImport:
      return "ready_to_import";
    case DropState121::Failed: return "failed";
    case DropState121::Cancelled: return "cancelled";
  }
  return "?";
}

struct DropItem121 {
  std::uint64_t id = 0;  // queue-assigned, monotonic from 1
  std::string source_path;  // OS path as dropped
  std::string file_name;
  std::string dest_folder;  // project-relative, "" = root
  std::string dest_path;    // dest_folder + file_name
  FileKind121 kind = FileKind121::Unknown;
  std::string format_id;
  Sniff121 sniff = Sniff121::NotProvided;
  std::uint64_t size_bytes = 0;
  std::vector<std::uint8_t> head;
  DropState121 state = DropState121::Queued;
  std::string error;  // named failure when Failed
  std::uint32_t attempts = 0;
  // Non-zero when this item delegates to the
  // import55 pack queue (that queue's item id).
  std::uint64_t pack_item_id = 0;
  // Planned browser entry once ReadyToImport.
  // registered stays false: no real importer ran.
  shell::ContentEntry planned_entry;
  bool operator==(const DropItem121& other) const {
    return id == other.id &&
           source_path == other.source_path &&
           file_name == other.file_name &&
           dest_folder == other.dest_folder &&
           dest_path == other.dest_path &&
           kind == other.kind &&
           format_id == other.format_id &&
           sniff == other.sniff &&
           size_bytes == other.size_bytes &&
           head == other.head && state == other.state &&
           error == other.error &&
           attempts == other.attempts &&
           pack_item_id == other.pack_item_id &&
           planned_entry.path == other.planned_entry.path &&
           planned_entry.kind == other.planned_entry.kind &&
           planned_entry.size_bytes ==
               other.planned_entry.size_bytes &&
           planned_entry.registered ==
               other.planned_entry.registered;
  }
};

struct EnqueueResult121 {
  std::string error;  // "" when queued
  std::uint64_t item_id = 0;
  FileKind121 kind = FileKind121::Unknown;
  std::string format_id;
  bool ok() const { return error.empty(); }
};

struct StepResult121 {
  std::string error;  // queue-level refusal (e.g. empty)
  bool processed = false;
  std::uint64_t item_id = 0;
  DropState121 state = DropState121::Queued;
  std::string item_error;  // named failure, isolated
  bool ok() const { return error.empty(); }
};

struct QueueSummary121 {
  std::size_t queued = 0;
  std::size_t ready = 0;
  std::size_t failed = 0;
  std::size_t cancelled = 0;
  std::size_t total = 0;
};

// FIFO drop queue mirroring the import55
// contract. Enqueue classifies and checks path
// shape, duplicate active source and capacity;
// destination collision is a step-time failure
// so one bad file never blocks later ones.
// Pack items delegate to the bound import55
// queue at enqueue and mirror its state at step.
class DropQueue121 {
 public:
  explicit DropQueue121(
      std::size_t capacity = kDefaultCapacity121)
      : capacity_(capacity) {}

  // Paths already in the Content Browser; a
  // planned dest colliding with one fails its
  // item at step time.
  void set_existing_paths(std::set<std::string> paths) {
    existing_paths_ = std::move(paths);
  }

  // The existing content_import queue (import55,
  // behind the actions94 import session) pack
  // drops delegate to. Not owned; the host keeps
  // it alive and rebinds before use.
  void bind_pack_queue(import55::ImportQueue* queue) {
    pack_queue_ = queue;
  }
  bool pack_queue_bound() const {
    return pack_queue_ != nullptr;
  }

  EnqueueResult121 enqueue(const DropFile121& file,
                           const std::string& dest_folder) {
    EnqueueResult121 out;
    const Classify121 classified =
        classify_file121(file.path, file.size_bytes,
                         file.head);
    out.kind = classified.kind;
    out.format_id = classified.format_id;
    if (!classified.ok()) {
      out.error = classified.error;
      return out;
    }
    if (!dest_folder.empty() &&
        !import55::is_relative_path(dest_folder)) {
      out.error = detail::err("DestFolderInvalidRefused",
                              "folder=" + dest_folder);
      return out;
    }
    for (const DropItem121& item : items_) {
      if (item.source_path == file.path &&
          (item.state == DropState121::Queued ||
           item.state == DropState121::ReadyToImport)) {
        out.error = detail::err(
            "DuplicateSourceRefused",
            "path=" + file.path +
                ":item=" + std::to_string(item.id) +
                ":state=" + drop_state_name121(item.state));
        return out;
      }
    }
    std::size_t active = 0;
    for (const DropItem121& item : items_)
      if (item.state == DropState121::Queued) ++active;
    if (active >= capacity_) {
      out.error = detail::err(
          "QueueFullRefused",
          "capacity=" + std::to_string(capacity_) +
              ":queued=" + std::to_string(active) +
              ":path=" + file.path);
      return out;
    }
    DropItem121 item;
    item.id = next_id_;
    item.source_path = file.path;
    item.file_name = file_name121(file.path);
    item.dest_folder = dest_folder;
    item.dest_path = dest_folder.empty()
                         ? item.file_name
                         : dest_folder + "/" + item.file_name;
    item.kind = classified.kind;
    item.format_id = classified.format_id;
    item.sniff = classified.sniff;
    item.size_bytes = file.size_bytes;
    item.head = file.head;
    if (classified.kind == FileKind121::Pack) {
      // Delegate to the existing import55 queue.
      // The drop layer does not parse the pack
      // container: without the caller-validated
      // manifest, or without a bound queue, the
      // refusal is named and neither queue moves.
      if (!file.has_pack_manifest) {
        out.error = detail::err(
            "PackManifestMissingRefused",
            "path=" + file.path +
                ":run_container_validation_first");
        return out;
      }
      if (pack_queue_ == nullptr) {
        out.error = detail::err(
            "PackQueueUnboundRefused",
            "path=" + file.path +
                ":bind_import55_queue_first");
        return out;
      }
      const import55::EnqueueResult delegated =
          pack_queue_->enqueue(item.dest_path, dest_folder,
                               file.pack_manifest);
      if (!delegated.ok()) {
        out.error = delegated.error;
        return out;
      }
      item.pack_item_id = delegated.item_id;
    }
    ++next_id_;
    out.item_id = item.id;
    items_.push_back(std::move(item));
    return out;
  }

  // Process the oldest queued item: re-classify
  // the stored head (the file may have changed
  // since the drop), check the destination, then
  // plan its ContentEntry -- or fail it alone by
  // name. Pack items step the shared import55
  // FIFO and mirror their pack item's state.
  StepResult121 step() {
    StepResult121 out;
    DropItem121* item = nullptr;
    for (DropItem121& candidate : items_)
      if (candidate.state == DropState121::Queued) {
        item = &candidate;
        break;
      }
    if (item == nullptr) {
      out.error = detail::err("QueueEmptyRefused",
                              "no_queued_items");
      return out;
    }
    out.processed = true;
    out.item_id = item->id;
    ++item->attempts;
    if (item->pack_item_id != 0) {
      return step_pack(item, &out);
    }
    std::string error;
    const Classify121 classified = classify_file121(
        item->source_path, item->size_bytes, item->head);
    if (!classified.ok())
      error = classified.error;
    else if (classified.kind != item->kind)
      error = detail::err(
          "KindChangedRefused",
          "path=" + item->source_path +
              ":was=" + kind_name121(item->kind) +
              ":now=" + kind_name121(classified.kind));
    if (error.empty() &&
        existing_paths_.count(item->dest_path) != 0)
      error = detail::err(
          "DestCollisionRefused",
          "path=" + item->dest_path +
              ":already_in_content_browser");
    if (error.empty()) {
      for (const DropItem121& other : items_) {
        if (other.id != item->id &&
            other.state == DropState121::ReadyToImport &&
            other.planned_entry.path == item->dest_path) {
          error = detail::err(
              "DestCollisionRefused",
              "path=" + item->dest_path +
                  ":item=" + std::to_string(other.id));
          break;
        }
      }
    }
    if (!error.empty()) {
      item->state = DropState121::Failed;
      item->error = error;
      out.state = item->state;
      out.item_error = error;
      return out;
    }
    item->state = DropState121::ReadyToImport;
    item->error.clear();
    item->planned_entry.path = item->dest_path;
    item->planned_entry.kind = asset_kind121(item->kind);
    item->planned_entry.size_bytes = item->size_bytes;
    item->planned_entry.registered = false;
    out.state = item->state;
    return out;
  }

  // Drain up to max_items queued items; failures
  // are counted in the summary, never stop the
  // drain. Returns items stepped.
  std::size_t process_all(std::size_t max_items) {
    std::size_t done = 0;
    while (done < max_items) {
      const StepResult121 result = step();
      if (!result.processed) break;
      ++done;
    }
    return done;
  }

  std::string cancel(std::uint64_t item_id) {
    DropItem121* item = find_mut(item_id);
    if (item == nullptr)
      return detail::err("ItemMissingRefused",
                         "id=" + std::to_string(item_id));
    if (item->state != DropState121::Queued)
      return detail::err(
          "CancelNotQueuedRefused",
          "id=" + std::to_string(item_id) +
              ":state=" + drop_state_name121(item->state));
    if (item->pack_item_id != 0 && pack_queue_ != nullptr) {
      const std::string delegated =
          pack_queue_->cancel(item->pack_item_id);
      if (!delegated.empty()) return delegated;
    }
    item->state = DropState121::Cancelled;
    return "";
  }

  // Requeue a failed item with refreshed file
  // data (same source path). The refreshed head
  // is classified first: a still-bad file refuses
  // by name with the item left Failed. The
  // attempt cap keeps a permanently bad file
  // from looping. Pack items retry through the
  // import55 queue with the refreshed manifest.
  std::string retry(std::uint64_t item_id,
                    const DropFile121& refreshed) {
    DropItem121* item = find_mut(item_id);
    if (item == nullptr)
      return detail::err("ItemMissingRefused",
                         "id=" + std::to_string(item_id));
    if (item->state != DropState121::Failed)
      return detail::err(
          "RetryNotFailedRefused",
          "id=" + std::to_string(item_id) +
              ":state=" + drop_state_name121(item->state));
    if (item->attempts >= kMaxAttempts121)
      return detail::err(
          "RetryExhaustedRefused",
          "id=" + std::to_string(item_id) +
              ":attempts=" + std::to_string(item->attempts) +
              ":max=" + std::to_string(kMaxAttempts121));
    if (refreshed.path != item->source_path)
      return detail::err(
          "RetryPathMismatchRefused",
          "id=" + std::to_string(item_id) +
              ":path=" + refreshed.path +
              ":expected=" + item->source_path);
    const Classify121 classified = classify_file121(
        refreshed.path, refreshed.size_bytes,
        refreshed.head);
    if (!classified.ok()) return classified.error;
    if (classified.kind != item->kind)
      return detail::err(
          "KindChangedRefused",
          "path=" + refreshed.path +
              ":was=" + kind_name121(item->kind) +
              ":now=" + kind_name121(classified.kind));
    if (item->pack_item_id != 0) {
      if (!refreshed.has_pack_manifest)
        return detail::err(
            "PackManifestMissingRefused",
            "path=" + refreshed.path +
                ":run_container_validation_first");
      if (pack_queue_ == nullptr)
        return detail::err("PackQueueUnboundRefused",
                           "path=" + refreshed.path);
      const std::string delegated = pack_queue_->retry(
          item->pack_item_id, refreshed.pack_manifest);
      if (!delegated.empty()) return delegated;
    }
    item->size_bytes = refreshed.size_bytes;
    item->head = refreshed.head;
    item->sniff = classified.sniff;
    item->state = DropState121::Queued;
    item->error.clear();
    return "";
  }

  // Drop finished items (ready/failed/cancelled)
  // from the queue list; queued items stay.
  // Queue housekeeping only -- no files touched,
  // and delegated pack items stay in the import55
  // queue (its own clear_finished is the host's).
  std::size_t clear_finished() {
    std::vector<DropItem121> kept;
    std::size_t dropped = 0;
    for (DropItem121& item : items_) {
      if (item.state == DropState121::Queued)
        kept.push_back(std::move(item));
      else
        ++dropped;
    }
    items_ = std::move(kept);
    return dropped;
  }

  const DropItem121* find(std::uint64_t item_id) const {
    for (const DropItem121& item : items_)
      if (item.id == item_id) return &item;
    return nullptr;
  }
  const std::vector<DropItem121>& items() const {
    return items_;
  }
  std::size_t capacity() const { return capacity_; }
  std::uint64_t next_id() const { return next_id_; }

  QueueSummary121 summary() const {
    QueueSummary121 out;
    out.total = items_.size();
    for (const DropItem121& item : items_) {
      switch (item.state) {
        case DropState121::Queued: ++out.queued; break;
        case DropState121::ReadyToImport: ++out.ready; break;
        case DropState121::Failed: ++out.failed; break;
        case DropState121::Cancelled: ++out.cancelled; break;
      }
    }
    return out;
  }

  bool operator==(const DropQueue121& other) const {
    return capacity_ == other.capacity_ &&
           next_id_ == other.next_id_ &&
           items_ == other.items_ &&
           existing_paths_ == other.existing_paths_;
  }

 private:
  DropItem121* find_mut(std::uint64_t item_id) {
    for (DropItem121& item : items_)
      if (item.id == item_id) return &item;
    return nullptr;
  }

  StepResult121 step_pack(DropItem121* item,
                          StepResult121* out) {
    if (pack_queue_ == nullptr) {
      item->state = DropState121::Failed;
      item->error = detail::err("PackQueueUnboundRefused",
                                "path=" + item->source_path);
      out->state = item->state;
      out->item_error = item->error;
      return *out;
    }
    // The import55 FIFO is shared with the
    // actions94 session: step until this item's
    // pack entry leaves Queued (earlier pack
    // items progress too, failure-isolated there).
    for (int guard = 0; guard < 1024; ++guard) {
      const import55::ImportItem* pack =
          pack_queue_->find(item->pack_item_id);
      if (pack == nullptr) {
        item->state = DropState121::Failed;
        item->error = detail::err(
            "PackItemMissingRefused",
            "pack_item=" +
                std::to_string(item->pack_item_id));
        out->state = item->state;
        out->item_error = item->error;
        return *out;
      }
      if (pack->state != import55::ImportState::Queued) {
        mirror_pack(item, *pack);
        out->state = item->state;
        out->item_error = item->error;
        return *out;
      }
      const import55::StepResult stepped =
          pack_queue_->step();
      if (!stepped.processed) break;
    }
    item->state = DropState121::Failed;
    item->error = detail::err(
        "PackStepStalledRefused",
        "pack_item=" + std::to_string(item->pack_item_id));
    out->state = item->state;
    out->item_error = item->error;
    return *out;
  }

  void mirror_pack(DropItem121* item,
                   const import55::ImportItem& pack) {
    switch (pack.state) {
      case import55::ImportState::ReadyToImport:
        item->state = DropState121::ReadyToImport;
        item->error.clear();
        item->planned_entry = pack.planned_entry;
        break;
      case import55::ImportState::Failed:
        item->state = DropState121::Failed;
        item->error = pack.error;
        break;
      case import55::ImportState::Cancelled:
        item->state = DropState121::Cancelled;
        break;
      case import55::ImportState::Queued:
        break;
    }
  }

  std::size_t capacity_;
  std::uint64_t next_id_ = 1;
  std::vector<DropItem121> items_;
  std::set<std::string> existing_paths_;
  import55::ImportQueue* pack_queue_ = nullptr;
};

// ---- Batch drop -----------------------------------
struct BatchResult121 {
  std::string error;  // whole-batch refusal, queue untouched
  std::vector<EnqueueResult121> per_file;
  std::size_t accepted = 0;
  std::size_t refused = 0;
  std::string first_refusal;
  bool ok() const { return error.empty() && refused == 0; }
};

// Enqueue a whole drop. Per-file refusals are
// isolated: accepted files queue, refused files
// are named in per_file, the batch continues. An
// empty or oversize batch refuses whole with the
// queue untouched.
inline BatchResult121 drop_batch121(
    DropQueue121* queue,
    const std::vector<DropFile121>& files,
    const std::string& dest_folder) {
  BatchResult121 out;
  if (queue == nullptr) {
    out.error = detail::err("NullTarget", "drop_batch121");
    return out;
  }
  if (files.empty()) {
    out.error = detail::err("EmptyDropRefused",
                            "files=0");
    return out;
  }
  if (files.size() > kMaxDropFiles121) {
    out.error = detail::err(
        "DropTooLargeRefused",
        "files=" + std::to_string(files.size()) +
            ":max=" + std::to_string(kMaxDropFiles121));
    return out;
  }
  for (const DropFile121& file : files) {
    EnqueueResult121 result =
        queue->enqueue(file, dest_folder);
    if (result.ok())
      ++out.accepted;
    else {
      ++out.refused;
      if (out.first_refusal.empty())
        out.first_refusal = result.error;
    }
    out.per_file.push_back(std::move(result));
  }
  return out;
}

inline std::string describe_item121(
    const DropItem121& item) {
  return "DropItem121 id=" + std::to_string(item.id) +
         " source=" + item.source_path +
         " kind=" + kind_name121(item.kind) +
         " format=" + item.format_id +
         " sniff=" + sniff_name121(item.sniff) +
         " dest=" + item.dest_path +
         " state=" + drop_state_name121(item.state) +
         " attempts=" + std::to_string(item.attempts) +
         " pack_item=" + std::to_string(item.pack_item_id) +
         " planned=" + item.planned_entry.path +
         " registered=false formal_assets=0"
         " real_import=NOT_VERIFIED"
         " real_os_drag_drop=NOT_VERIFIED";
}

inline std::string describe121(
    const DropQueue121& queue,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  const QueueSummary121 summary = queue.summary();
  return "DragDrop121 panels=" +
         std::to_string(registry.panels.size()) +
         " registered=false behaviour=true overlay=true"
         " queued=" +
         std::to_string(summary.queued) +
         " ready=" + std::to_string(summary.ready) +
         " failed=" + std::to_string(summary.failed) +
         " cancelled=" + std::to_string(summary.cancelled) +
         " total=" + std::to_string(summary.total) +
         " capacity=" + std::to_string(queue.capacity()) +
         " pack_queue_bound=" +
         (queue.pack_queue_bound() ? "true" : "false") +
         " formal_assets=0"
         " real_import=NOT_VERIFIED"
         " real_os_drag_drop=NOT_VERIFIED"
         " real_window=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED";
}

// ---- Hover state machine --------------------------
enum class Zone121 {
  None,
  ContentBrowser,
  Viewport,
  Outliner,
  Inspector,
  StatusBar,
  OtherPanel,
};

inline const char* zone_name121(Zone121 zone) {
  switch (zone) {
    case Zone121::None: return "none";
    case Zone121::ContentBrowser: return "content_browser";
    case Zone121::Viewport: return "viewport";
    case Zone121::Outliner: return "outliner";
    case Zone121::Inspector: return "inspector";
    case Zone121::StatusBar: return "status_bar";
    case Zone121::OtherPanel: return "other_panel";
  }
  return "none";
}

// Import targets: the Content Browser (dest =
// its current folder) and the Viewport (dest =
// project root). Everywhere else rejects.
inline bool zone_accepts121(Zone121 zone) {
  return zone == Zone121::ContentBrowser ||
         zone == Zone121::Viewport;
}

struct ZoneRect121 {
  Zone121 zone = Zone121::None;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
  bool valid = false;
  bool contains(float x, float y) const {
    return valid && x >= x0 && x <= x1 && y >= y0 &&
           y <= y1;
  }
  bool operator==(const ZoneRect121& other) const {
    return zone == other.zone && x0 == other.x0 &&
           y0 == other.y0 && x1 == other.x1 &&
           y1 == other.y1 && valid == other.valid;
  }
};

// First matching rect wins (the host orders the
// Content Browser before broader panels). An
// invalid rect shape is a named refusal, never a
// silent skip; invalid=false rects are absent
// panels and are skipped.
inline std::string zone_at121(
    const std::vector<ZoneRect121>& zones, float x,
    float y, Zone121* out_zone,
    ZoneRect121* out_rect = nullptr) {
  if (out_zone == nullptr)
    return detail::err("NullTarget", "zone_at121");
  if (!detail::finite(x) || !detail::finite(y))
    return detail::err("InvalidPositionRefused",
                       "zone_at121");
  for (const ZoneRect121& rect : zones) {
    if (!rect.valid) continue;
    if (!detail::finite(rect.x0) ||
        !detail::finite(rect.y0) ||
        !detail::finite(rect.x1) ||
        !detail::finite(rect.y1) || rect.x1 < rect.x0 ||
        rect.y1 < rect.y0)
      return detail::err(
          "InvalidZoneRectRefused",
          "zone=" + std::string(zone_name121(rect.zone)));
    if (rect.contains(x, y)) {
      *out_zone = rect.zone;
      if (out_rect != nullptr) *out_rect = rect;
      return "";
    }
  }
  *out_zone = Zone121::None;
  if (out_rect != nullptr) *out_rect = ZoneRect121();
  return "";
}

enum class HoverState121 { Idle, HoverAccept, HoverReject };

inline const char* hover_state_name121(
    HoverState121 state) {
  switch (state) {
    case HoverState121::Idle: return "idle";
    case HoverState121::HoverAccept: return "hover_accept";
    case HoverState121::HoverReject: return "hover_reject";
  }
  return "idle";
}

struct Hover121 {
  HoverState121 state = HoverState121::Idle;
  float x = 0.0f;
  float y = 0.0f;
  Zone121 zone = Zone121::None;
  ZoneRect121 zone_rect;
  std::size_t file_count = 0;
  // Kinds as the platform drag reported them
  // (may be empty when the OS only gives a
  // count; all-unknown hovers as reject).
  std::vector<FileKind121> kinds;
  std::size_t enters = 0;
  std::size_t overs = 0;
  std::size_t leaves = 0;
  std::size_t drops_accepted = 0;
  std::size_t drops_rejected = 0;
  std::size_t cancelled = 0;
  bool hovering() const {
    return state != HoverState121::Idle;
  }
  bool operator==(const Hover121& other) const {
    return state == other.state && x == other.x &&
           y == other.y && zone == other.zone &&
           zone_rect == other.zone_rect &&
           file_count == other.file_count &&
           kinds == other.kinds && enters == other.enters &&
           overs == other.overs && leaves == other.leaves &&
           drops_accepted == other.drops_accepted &&
           drops_rejected == other.drops_rejected &&
           cancelled == other.cancelled;
  }
};

namespace detail {
inline HoverState121 verdict121(
    Zone121 zone, const std::vector<FileKind121>& kinds) {
  if (!zone_accepts121(zone))
    return HoverState121::HoverReject;
  if (!kinds.empty()) {
    bool any_known = false;
    for (FileKind121 kind : kinds)
      if (kind != FileKind121::Unknown) any_known = true;
    if (!any_known) return HoverState121::HoverReject;
  }
  return HoverState121::HoverAccept;
}
inline std::string check_position121(float x, float y,
                                     const char* where) {
  if (!finite(x) || !finite(y))
    return err("InvalidPositionRefused", where);
  return "";
}
}  // namespace detail

// Drag entered the window. Refusals (already
// hovering, zero files, bad position / zone
// rect) leave the hover state byte-identical.
inline std::string hover_enter121(
    Hover121* hover, std::size_t file_count,
    const std::vector<FileKind121>& kinds,
    const std::vector<ZoneRect121>& zones, float x,
    float y) {
  if (hover == nullptr)
    return detail::err("NullTarget", "hover_enter121");
  if (hover->hovering())
    return detail::err(
        "AlreadyHoveringRefused",
        "state=" +
            std::string(hover_state_name121(hover->state)));
  if (file_count == 0)
    return detail::err("EmptyDragRefused", "files=0");
  if (file_count > kMaxDropFiles121)
    return detail::err(
        "DropTooLargeRefused",
        "files=" + std::to_string(file_count) +
            ":max=" + std::to_string(kMaxDropFiles121));
  const std::string position =
      detail::check_position121(x, y, "hover_enter121");
  if (!position.empty()) return position;
  Zone121 zone = Zone121::None;
  ZoneRect121 rect;
  const std::string error =
      zone_at121(zones, x, y, &zone, &rect);
  if (!error.empty()) return error;
  hover->x = x;
  hover->y = y;
  hover->zone = zone;
  hover->zone_rect = rect;
  hover->file_count = file_count;
  hover->kinds = kinds;
  hover->state = detail::verdict121(zone, kinds);
  ++hover->enters;
  return "";
}

// Drag moved. Same refusal contract as enter.
inline std::string hover_over121(
    Hover121* hover,
    const std::vector<ZoneRect121>& zones, float x,
    float y) {
  if (hover == nullptr)
    return detail::err("NullTarget", "hover_over121");
  if (!hover->hovering())
    return detail::err("NotHoveringRefused",
                       "hover_over121");
  const std::string position =
      detail::check_position121(x, y, "hover_over121");
  if (!position.empty()) return position;
  Zone121 zone = Zone121::None;
  ZoneRect121 rect;
  const std::string error =
      zone_at121(zones, x, y, &zone, &rect);
  if (!error.empty()) return error;
  hover->x = x;
  hover->y = y;
  hover->zone = zone;
  hover->zone_rect = rect;
  hover->state = detail::verdict121(zone, hover->kinds);
  ++hover->overs;
  return "";
}

// Drag left the window without dropping: the
// hover ends, counted as a cancellation.
inline std::string hover_leave121(Hover121* hover) {
  if (hover == nullptr)
    return detail::err("NullTarget", "hover_leave121");
  if (!hover->hovering())
    return detail::err("NotHoveringRefused",
                       "hover_leave121");
  hover->state = HoverState121::Idle;
  hover->zone = Zone121::None;
  hover->zone_rect = ZoneRect121();
  hover->file_count = 0;
  hover->kinds.clear();
  ++hover->leaves;
  ++hover->cancelled;
  return "";
}

struct HoverDrop121 {
  std::string error;  // "" when the drop may import
  Zone121 zone = Zone121::None;
  std::size_t file_count = 0;
  bool ok() const { return error.empty(); }
};

// Terminal drop at (x, y). Event-order and
// position refusals leave the state untouched;
// a drop that lands outside an import zone (or
// with all-unknown kinds) is a named refusal
// that ends the drag -- the OS drag is over and
// the import queue is untouched either way. On
// success the host enqueues the files into the
// drop queue with the zone's destination.
inline HoverDrop121 hover_drop121(
    Hover121* hover,
    const std::vector<ZoneRect121>& zones, float x,
    float y) {
  HoverDrop121 out;
  if (hover == nullptr) {
    out.error = detail::err("NullTarget", "hover_drop121");
    return out;
  }
  if (!hover->hovering()) {
    out.error =
        detail::err("NotHoveringRefused", "hover_drop121");
    return out;
  }
  const std::string position =
      detail::check_position121(x, y, "hover_drop121");
  if (!position.empty()) {
    out.error = position;
    return out;
  }
  Zone121 zone = Zone121::None;
  ZoneRect121 rect;
  const std::string error =
      zone_at121(zones, x, y, &zone, &rect);
  if (!error.empty()) {
    out.error = error;
    return out;
  }
  out.zone = zone;
  out.file_count = hover->file_count;
  const HoverState121 verdict =
      detail::verdict121(zone, hover->kinds);
  hover->state = HoverState121::Idle;
  hover->zone = Zone121::None;
  hover->zone_rect = ZoneRect121();
  hover->file_count = 0;
  hover->kinds.clear();
  if (verdict != HoverState121::HoverAccept) {
    ++hover->drops_rejected;
    out.error = detail::err(
        "DropOutsideImportZoneRefused",
        "zone=" + std::string(zone_name121(zone)));
    return out;
  }
  ++hover->drops_accepted;
  return out;
}

inline std::string describe_hover121(const Hover121& hover) {
  return "Hover121 state=" +
         std::string(hover_state_name121(hover.state)) +
         " zone=" + zone_name121(hover.zone) +
         " files=" + std::to_string(hover.file_count) +
         " enters=" + std::to_string(hover.enters) +
         " overs=" + std::to_string(hover.overs) +
         " leaves=" + std::to_string(hover.leaves) +
         " drops_accepted=" +
         std::to_string(hover.drops_accepted) +
         " drops_rejected=" +
         std::to_string(hover.drops_rejected) +
         " cancelled=" + std::to_string(hover.cancelled) +
         " real_os_drag_drop=NOT_VERIFIED";
}

// Hover label: accept names the import and the
// kind mix; reject names the refusal plainly.
inline std::string hover_label121(
    const Hover121& hover, i18n106::Language language) {
  const Copy121 copy = copy121(language);
  if (hover.state == HoverState121::HoverReject)
    return copy.cannot_drop_here;
  if (hover.state != HoverState121::HoverAccept) return "";
  std::string label = copy.drop_to_import + " " +
                      std::to_string(hover.file_count) +
                      " " + copy.files;
  std::set<FileKind121> seen;
  std::string mix;
  for (FileKind121 kind : hover.kinds) {
    if (kind == FileKind121::Unknown) continue;
    if (!seen.insert(kind).second) continue;
    if (!mix.empty()) mix += ", ";
    mix += copy.kind_label(kind);
  }
  if (!mix.empty()) label += " (" + mix + ")";
  return label;
}

// ---- Toast result spec ----------------------------
// The drop outcome the host reports through
// toast120: all ready = success, some ready /
// queued with refusals or failures = warning,
// nothing accepted = error (sticky, so the
// refusal names are not lost).
struct DropOutcome121 {
  std::size_t accepted = 0;
  std::size_t ready = 0;
  std::size_t failed = 0;
  std::size_t refused = 0;
  std::string first_refusal;
};

inline toast120::PushSpec120 toast_spec121(
    const DropOutcome121& outcome,
    i18n106::Language language) {
  const Copy121 copy = copy121(language);
  toast120::PushSpec120 spec;
  spec.dedup_key = "dragdrop.import";
  const bool partial =
      outcome.refused > 0 || outcome.failed > 0;
  if (outcome.accepted == 0) {
    spec.level = toast120::Level120::Error;
    spec.title = copy.import_failed;
    spec.ttl_s = 0.0;  // sticky
  } else if (partial) {
    spec.level = toast120::Level120::Warning;
    spec.title = copy.import_partial;
    spec.ttl_s = 8.0;
  } else {
    spec.level = toast120::Level120::Success;
    spec.title = copy.import_ready;
    spec.ttl_s = toast120::kDefaultTtlSeconds120;
  }
  spec.message =
      copy.ready + "=" + std::to_string(outcome.ready) +
      " " + copy.failed + "=" +
      std::to_string(outcome.failed) + " " + copy.refused +
      "=" + std::to_string(outcome.refused);
  if (!outcome.first_refusal.empty())
    spec.message += " " + outcome.first_refusal;
  if (spec.message.size() > toast120::kMaxMessageBytes120)
    spec.message =
        spec.message.substr(0, toast120::kMaxMessageBytes120);
  return spec;
}

// ---- Hover overlay rendering ----------------------
struct HoverProbe121 {
  std::string error;
  bool drawn = false;
  bool accept = false;
  Zone121 zone = Zone121::None;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
  std::string label;
  bool ok() const { return error.empty(); }
};

namespace detail {
inline ImVec4 token_color121(const theme108::Theme& theme,
                             theme108::Token token,
                             theme108::Color fallback) {
  return theme108::to_imvec4(
      theme.color_or(token, fallback));
}
}  // namespace detail

// Draw the hover highlight inside an already-
// begun ImGui frame. Idle still Begins a small
// transparent window (display-order guard, the
// toast120 pattern). Rendering never mutates
// the hover state.
inline std::string render_hover121(
    const Hover121& hover, const theme108::Theme& theme,
    i18n106::Language language, HoverProbe121* probe) {
  HoverProbe121 local;
  HoverProbe121& out = probe != nullptr ? *probe : local;
  out = HoverProbe121();
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_hover121");
    return out.error;
  }
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const auto begin_idle = [&display]() {
    ImGui::SetNextWindowPos(
        ImVec2(display.x - 32.0f, display.y - 32.0f),
        ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(32.0f, 32.0f),
                             ImGuiCond_Always);
    const ImGuiWindowFlags idle_flags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoNav |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoInputs;
    ImGui::Begin("###dragdrop_hover121", nullptr,
                 idle_flags);
    ImGui::End();
  };
  out.error = theme108::validate_theme(theme);
  if (!out.error.empty()) {
    begin_idle();
    return out.error;
  }
  if (!hover.hovering() || !hover.zone_rect.valid) {
    begin_idle();
    return "";
  }
  const bool accept =
      hover.state == HoverState121::HoverAccept;
  const ZoneRect121& rect = hover.zone_rect;
  out.drawn = true;
  out.accept = accept;
  out.zone = hover.zone;
  out.x0 = rect.x0;
  out.y0 = rect.y0;
  out.x1 = rect.x1;
  out.y1 = rect.y1;
  out.label = hover_label121(hover, language);

  ImGui::SetNextWindowPos(ImVec2(rect.x0, rect.y0),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(rect.x1 - rect.x0, rect.y1 - rect.y0),
      ImGuiCond_Always);
  ImGui::PushStyleColor(ImGuiCol_WindowBg,
                        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
  ImGui::PushStyleColor(ImGuiCol_Border,
                        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                      ImVec2(0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  const ImGuiWindowFlags flags =
      ImGuiWindowFlags_NoTitleBar |
      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
      ImGuiWindowFlags_NoScrollbar |
      ImGuiWindowFlags_NoSavedSettings |
      ImGuiWindowFlags_NoFocusOnAppearing |
      ImGuiWindowFlags_NoNav |
      ImGuiWindowFlags_NoBackground |
      ImGuiWindowFlags_NoInputs;
  if (ImGui::Begin("###dragdrop_hover121", nullptr, flags)) {
    if (ImGuiWindow* window =
            ImGui::FindWindowByName("###dragdrop_hover121");
        window != nullptr)
      ImGui::BringWindowToDisplayFront(window);
    const ImVec4 edge = detail::token_color121(
        theme,
        accept ? theme108::Token::Accent
               : theme108::Token::Warning,
        theme108::gray(220));
    const ImVec4 chip_bg = detail::token_color121(
        theme, theme108::Token::PanelAlt,
        theme108::gray(28));
    const ImVec4 chip_edge = detail::token_color121(
        theme, theme108::Token::BorderStrong,
        theme108::gray(74));
    const ImVec4 text_color = detail::token_color121(
        theme, theme108::Token::Text, theme108::gray(242));
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec4 fill = edge;
    fill.w = 0.06f;
    draw->AddRectFilled(ImVec2(rect.x0, rect.y0),
                        ImVec2(rect.x1, rect.y1),
                        ImGui::ColorConvertFloat4ToU32(fill));
    draw->AddRect(ImVec2(rect.x0 + 1.0f, rect.y0 + 1.0f),
                  ImVec2(rect.x1 - 1.0f, rect.y1 - 1.0f),
                  ImGui::ColorConvertFloat4ToU32(edge),
                  4.0f, 0, 2.0f);
    // Label chip at the zone's top-left.
    const ImVec2 label_size =
        ImGui::CalcTextSize(out.label.c_str());
    const float chip_x = rect.x0 + 12.0f;
    // Zone bottom-left, clear of the title bar
    // and the queue rows at the top.
    const float chip_y = rect.y1 - label_size.y - 28.0f;
    const float chip_w = label_size.x + 24.0f;
    const float chip_h = label_size.y + 16.0f;
    draw->AddRectFilled(
        ImVec2(chip_x, chip_y),
        ImVec2(chip_x + chip_w, chip_y + chip_h),
        ImGui::ColorConvertFloat4ToU32(chip_bg), 6.0f);
    draw->AddRect(
        ImVec2(chip_x, chip_y),
        ImVec2(chip_x + chip_w, chip_y + chip_h),
        ImGui::ColorConvertFloat4ToU32(chip_edge), 6.0f);
    draw->AddRectFilled(
        ImVec2(chip_x, chip_y),
        ImVec2(chip_x + 4.0f, chip_y + chip_h),
        ImGui::ColorConvertFloat4ToU32(edge), 2.0f);
    ImGui::SetCursorScreenPos(
        ImVec2(chip_x + 14.0f, chip_y + 8.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, text_color);
    ImGui::TextUnformatted(out.label.c_str());
    ImGui::PopStyleColor();
  }
  ImGui::End();
  ImGui::PopStyleVar(2);
  ImGui::PopStyleColor(2);
  return "";
}

// ---- Whole-window evidence frame ------------------
// One whole-editor-window frame inside an
// already-begun ImGui frame, mirroring the
// editor chrome for evidence; it is not
// EditorApp::frame (which needs an RHI device).
// The hover overlay, the drop-queue listing and
// the toast stack are the real render bodies
// over the caller's state. Zone rects are
// computed from the mirrored layout and returned
// in the probe so a test can drive the hover
// machine against the same rects it renders.
// Real window / real OS drag-and-drop / GPU
// NOT_VERIFIED.
struct WholeWindowProbe121 {
  std::string error;
  int menu_labels = 0;
  int panel_titles = 0;
  std::size_t view_menu_items = 0;
  std::size_t dock_seed_entries = 0;
  std::size_t queue_rows = 0;
  std::vector<ZoneRect121> zones;
  HoverProbe121 hover;
  toast120::OverlayProbe120 toast_overlay;
  bool ok() const { return error.empty(); }
};

inline std::string render_whole_window121(
    const DropQueue121& queue, const Hover121& hover,
    toast120::ToastQueue120* toasts,
    const settings110::EditorSettings110& settings,
    const settings111::LocalizedCopy111& copy,
    const theme108::Theme& theme, double now_s,
    WholeWindowProbe121* probe,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  WholeWindowProbe121 local;
  WholeWindowProbe121& out = probe != nullptr ? *probe : local;
  out = WholeWindowProbe121();
  if (toasts == nullptr) {
    out.error = detail::err("NullTarget",
                            "render_whole_window121");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_whole_window121");
    return out.error;
  }
  if (!copy.ok()) {
    out.error = copy.error;
    return out.error;
  }
  const std::string valid =
      settings110::validate_settings110(settings, registry);
  if (!valid.empty()) {
    out.error = valid;
    return out.error;
  }
  const window75::ViewMenu view_menu =
      window75::build_view_menu(registry, settings.visibility);
  if (!view_menu.ok()) {
    out.error = view_menu.error;
    return out.error;
  }
  out.view_menu_items = view_menu.item_count;
  const window75::DockSeed seed =
      window75::build_dock_seed(registry, settings.visibility);
  if (!seed.ok()) {
    out.error = seed.error;
    return out.error;
  }
  out.dock_seed_entries = seed.entries.size();
  const toast120::TickResult120 tick =
      toast120::tick120(toasts, now_s);
  if (!tick.ok()) {
    out.error = tick.error;
    return out.error;
  }

  const ImVec2 display = ImGui::GetIO().DisplaySize;
  if (ImGui::BeginMainMenuBar()) {
    for (const char* key : recent118::kEvidenceMenuKeys118) {
      const std::string label = copy.label(key);
      const bool open = ImGui::BeginMenu(label.c_str());
      ++out.menu_labels;
      if (open) {
        ImGui::MenuItem("Panels", nullptr, false, false);
        ImGui::EndMenu();
      }
    }
    ImGui::Separator();
    ImGui::Text("Panels (%zu)", out.view_menu_items);
    ImGui::EndMainMenuBar();
  }
  const float menu_height = ImGui::GetFrameHeight();
  const float left_width = 320.0f;
  const float status_height = 24.0f;
  const float content_height = 220.0f;
  const float body_height =
      display.y - menu_height - status_height;
  const float viewport_height = body_height - content_height;

  // Mirrored layout zones: Content Browser strip
  // along the bottom, Viewport above it, Outliner
  // column on the left, status bar at the foot.
  ZoneRect121 content_zone;
  content_zone.zone = Zone121::ContentBrowser;
  content_zone.x0 = left_width;
  content_zone.y0 = menu_height + viewport_height;
  content_zone.x1 = display.x;
  content_zone.y1 = display.y - status_height;
  content_zone.valid = true;
  ZoneRect121 viewport_zone;
  viewport_zone.zone = Zone121::Viewport;
  viewport_zone.x0 = left_width;
  viewport_zone.y0 = menu_height;
  viewport_zone.x1 = display.x;
  viewport_zone.y1 = menu_height + viewport_height;
  viewport_zone.valid = true;
  ZoneRect121 outliner_zone;
  outliner_zone.zone = Zone121::Outliner;
  outliner_zone.x0 = 0.0f;
  outliner_zone.y0 = menu_height;
  outliner_zone.x1 = left_width;
  outliner_zone.y1 = display.y - status_height;
  outliner_zone.valid = true;
  ZoneRect121 status_zone;
  status_zone.zone = Zone121::StatusBar;
  status_zone.x0 = 0.0f;
  status_zone.y0 = display.y - status_height;
  status_zone.x1 = display.x;
  status_zone.y1 = display.y;
  status_zone.valid = true;
  out.zones.push_back(content_zone);
  out.zones.push_back(viewport_zone);
  out.zones.push_back(outliner_zone);
  out.zones.push_back(status_zone);

  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse;
  ImGui::SetNextWindowPos(ImVec2(0.0f, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(left_width, body_height),
                           ImGuiCond_Always);
  if (ImGui::Begin("Panels###panels121", nullptr,
                   panel_flags)) {
    for (const char* id : recent118::kEvidencePanelIds118) {
      ImGui::Text("  %s", copy.panel_title(id).c_str());
      ++out.panel_titles;
    }
    ImGui::Separator();
    ImGui::Text("panels=%zu stubs=%zu", out.view_menu_items,
                recent118::stub_remaining118(registry));
    ImGui::TextWrapped("%s",
                       describe121(queue, registry).c_str());
    ImGui::TextWrapped("%s",
                       describe_hover121(hover).c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(ImVec2(left_width, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, viewport_height),
      ImGuiCond_Always);
  if (ImGui::Begin("Viewport###viewport121", nullptr,
                   panel_flags)) {
    ImGui::TextWrapped(
        "%s",
        copy121(settings.language.current)
            .drop_to_import.c_str());
    ImGui::TextWrapped("%s",
                       describe121(queue, registry).c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(left_width, menu_height + viewport_height),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, content_height),
      ImGuiCond_Always);
  if (ImGui::Begin("Content Browser###content121", nullptr,
                   panel_flags)) {
    const Copy121 labels = copy121(settings.language.current);
    for (const DropItem121& item : queue.items()) {
      ImGui::Text("%s  [%s]  %s", item.dest_path.c_str(),
                  labels.kind_label(item.kind).c_str(),
                  drop_state_name121(item.state));
      ++out.queue_rows;
    }
    if (queue.items().empty())
      ImGui::TextUnformatted(labels.drop_to_import.c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(0.0f, display.y - status_height),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(display.x, status_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags status_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse |
      ImGuiWindowFlags_NoTitleBar |
      ImGuiWindowFlags_NoScrollbar;
  if (ImGui::Begin("StatusBar###status121", nullptr,
                   status_flags)) {
    ImGui::Text("Saved | Objects: 0 | Theme: %s | Ready",
                theme.name.c_str());
  }
  ImGui::End();

  std::string error = toast120::render_overlay120(
      *toasts, theme, settings.language.current, now_s,
      &out.toast_overlay);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  error = render_hover121(hover, theme,
                          settings.language.current,
                          &out.hover);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  return "";
}

}  // namespace wf::editor::dragdrop121
