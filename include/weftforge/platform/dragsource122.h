#pragma once

// Shuttleforge, 122nd cut B group (2026-12-27):
// platform drag-and-drop source wiring, data
// layer. The 121st cut landed the editor-side
// import layer (editor_dragdrop121.h: classify,
// drop queue, hover state machine, toast) and
// named the gap plainly: "no platform drag
// source is wired -- the host entry points are
// what a platform layer would call". This header
// is that platform layer's pure half:
//
//   1. Win32 WM_DROPFILES model: the message a
//      DragAcceptFiles window receives, modelled
//      on DragQueryFileW semantics (count query
//      with index 0xFFFFFFFF, per-file wide length
//      excluding the NUL, buffer size including
//      it, DragQueryPoint client coordinates,
//      DragFinish exactly once). Extraction is a
//      template over the query API so the exact
//      extraction code runs against a mock HDROP
//      table in tests; the real traits live in
//      the _WIN32 guarded segment below. Legacy
//      WM_DROPFILES has no enter/over/leave (that
//      is OLE IDropTarget, not implemented here):
//      it is drop-only, and the editor adapter
//      synthesizes the hover enter at the drop
//      point. UTF-16 paths convert through the
//      pure converter below (surrogate pairs,
//      unpaired surrogates refused by name), not
//      a codepage API.
//   2. Cocoa NSDragging model: draggingEntered /
//      draggingUpdated / draggingExited /
//      performDragOperation over a pasteboard
//      item list (NSPasteboardTypeFileURL =
//      "public.file-url" per item, the legacy
//      NSFilenamesPboardType path array as a
//      fallback), the source operation mask
//      (NSDragOperationCopy must be offered), and
//      the drag location in view coordinates
//      (origin bottom-left, y up, the
//      cocoa_window.mm view is not flipped),
//      flipped to engine top-left here. The real
//      NSDraggingDestination methods live in
//      src/editor/cocoa_window.mm (__APPLE__
//      only) and build exactly this model.
//   3. X11 Xdnd model: XdndEnter / XdndPosition /
//      XdndLeave / XdndDrop ClientMessages
//      (data.l[5] longs, atom ids resolved to
//      names by the host), protocol version and
//      the more-than-three-types flag with the
//      XdndTypeList property list, packed root
//      coordinates, action negotiation (only
//      XdndActionCopy is accepted; Move / Link /
//      Ask / Private are answered accept=false,
//      never silently treated as copy), the
//      XdndStatus / XdndFinished reply builders,
//      and the selection payload: XConvertSelection
//      for text/uri-list, an RFC 2483 uri-list
//      parse (CRLF lines, '#' comments), and
//      INCR incremental transfer modelled as
//      chunks plus a terminator flag -- an
//      unterminated INCR stream is a named
//      refusal, never a silently truncated drop.
//      The session state machine refuses
//      out-of-order messages and source-window
//      mismatches by name with state unchanged.
//      The WF_HAVE_X11 guarded segment below is
//      the real Xlib half (atom interning,
//      XdndAware property, status/finished sends,
//      selection conversion, property reads);
//      src/platform/window_x11.cpp drives it.
//
// Shared rules: file URLs must be file: scheme
// with an empty or localhost host (a remote host
// is refused by name, it is not a local path),
// percent-decoding is strict (%XX hex, a decoded
// NUL refused, '+' is a literal plus, never a
// space), decoded paths must be valid UTF-8 and
// pass the same path-shape rules the 121 drop
// layer applies (empty / oversize / NUL /
// directory / "." / ".." refused per entry with
// the batch continuing, mirroring the 121
// per-file isolation contract). Structural
// malformation (null HDROP, count mismatch,
// oversize batch or payload, missing location,
// unterminated INCR) refuses the whole message
// by name with no paths dispatched. Caps mirror
// the 121 layer: 256 files, 1024 path bytes
// (the editor adapter static-asserts the mirror
// so the two layers cannot drift).
//
// This header is platform-layer code: it must
// not include editor headers (ADR-0007, the
// game/viewer targets link the platform layer,
// never the editor). The editor-side adapter
// that feeds the 121 hover machine and the
// drop_files121 entry is
// editor/editor_dragsource122.h.
//
// Honest gaps: real Win32 / Cocoa / X11 drag-
// and-drop on a real window is NOT_VERIFIED for
// all three platforms (mock HDROP table,
// fabricated pasteboard models and fabricated
// ClientMessage longs in tests; the X11 guarded
// segment compiles against real Xlib headers
// and window_x11.cpp drives it, but no X server
// run has happened; the Win32 segment has not
// been compiled by MSVC or mingw in this VM and
// the Cocoa segment has not been compiled by
// Xcode). OLE IDropTarget hover on Win32, an
// Xdnd hover overlay (file count and kinds are
// unknowable before the selection is read at
// drop time), and zone-aware XdndStatus /
// NSDragOperation verdicts at the window layer
// (zones live in the editor) are not claimed.
// A3 is not authorised
// (a3_online_authorized=false); no claim of
// surpassing UE is made.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace wf::dragsource122 {

inline constexpr bool kRealWin32DragDropVerified = false;
inline constexpr bool kRealCocoaDragDropVerified = false;
inline constexpr bool kRealX11DragDropVerified = false;
inline constexpr bool kOleDropTargetImplemented = false;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
// Mirrors of the 121 caps (see header note).
inline constexpr std::size_t kMaxDropFiles122 = 256;
inline constexpr std::size_t kMaxPathBytes122 = 1024;
inline constexpr std::size_t kMaxPayloadBytes122 =
    1024 * 1024;
inline constexpr std::uint32_t kWmDropFiles122 = 0x0233;
inline constexpr std::uint32_t kXdndVersion122 = 5;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("DragSource122:") + name + ":" + ctx;
}
inline std::string entry_err(const char* name,
                             std::size_t index,
                             const std::string& ctx) {
  return err(name, "index=" + std::to_string(index) +
                       ":" + ctx);
}
inline char lower_char(char c) {
  return (c >= 'A' && c <= 'Z')
             ? static_cast<char>(c - 'A' + 'a')
             : c;
}
inline std::string lower_ascii(std::string_view text) {
  std::string out;
  out.reserve(text.size());
  for (char c : text) out.push_back(lower_char(c));
  return out;
}
}  // namespace detail

enum class Platform122 { Win32, Cocoa, X11 };

inline const char* platform_name122(Platform122 platform) {
  switch (platform) {
    case Platform122::Win32: return "win32";
    case Platform122::Cocoa: return "cocoa";
    case Platform122::X11: return "x11";
  }
  return "unknown";
}

// One parsed platform drop (or hover payload).
// error refuses the whole message (paths empty,
// nothing dispatched); refusals are per-entry
// named refusals with the accepted paths still
// usable, mirroring the 121 batch isolation.
struct ParsedDrop122 {
  std::string error;
  Platform122 platform = Platform122::Win32;
  std::vector<std::string> paths;
  std::vector<std::string> refusals;
  float x = 0.0f;
  float y = 0.0f;
  bool has_position = false;
  std::size_t source_count = 0;
  std::size_t ignored_legacy_count = 0;
  bool ok() const {
    return error.empty() && !paths.empty();
  }
  std::string first_refusal() const {
    return refusals.empty() ? std::string()
                            : refusals.front();
  }
};

// ---- UTF-8 / UTF-16 -------------------------------
// Strict UTF-8 validation: overlong forms,
// surrogate code points, values above U+10FFFF
// and truncated sequences are all invalid. A
// dropped path that is not valid UTF-8 cannot
// enter the 121 layer (its file-name planning
// and the CJK atlas assume UTF-8), so it is
// refused by name at parse time.
inline bool valid_utf8_122(std::string_view text,
                           std::size_t* bad_offset) {
  std::size_t i = 0;
  while (i < text.size()) {
    const auto byte = static_cast<unsigned char>(text[i]);
    if (byte < 0x80) {
      ++i;
      continue;
    }
    std::size_t extra = 0;
    std::uint32_t cp = 0;
    std::uint32_t min_cp = 0;
    if ((byte & 0xE0) == 0xC0) {
      extra = 1;
      cp = byte & 0x1F;
      min_cp = 0x80;
    } else if ((byte & 0xF0) == 0xE0) {
      extra = 2;
      cp = byte & 0x0F;
      min_cp = 0x800;
    } else if ((byte & 0xF8) == 0xF0) {
      extra = 3;
      cp = byte & 0x07;
      min_cp = 0x10000;
    } else {
      if (bad_offset != nullptr) *bad_offset = i;
      return false;
    }
    if (i + extra >= text.size()) {
      if (bad_offset != nullptr) *bad_offset = i;
      return false;
    }
    for (std::size_t k = 1; k <= extra; ++k) {
      const auto cont =
          static_cast<unsigned char>(text[i + k]);
      if ((cont & 0xC0) != 0x80) {
        if (bad_offset != nullptr) *bad_offset = i;
        return false;
      }
      cp = (cp << 6) | (cont & 0x3F);
    }
    if (cp < min_cp || cp > 0x10FFFF ||
        (cp >= 0xD800 && cp <= 0xDFFF)) {
      if (bad_offset != nullptr) *bad_offset = i;
      return false;
    }
    i += extra + 1;
  }
  return true;
}

struct Utf16Result122 {
  std::string error;  // "" when converted
  std::string utf8;
};

// UTF-16 (DragQueryFileW output) to UTF-8.
// Unpaired surrogates and embedded NUL units
// are named refusals: a path containing either
// is malformed, never lossy-converted.
inline Utf16Result122 utf16_to_utf8_122(
    const std::u16string& wide) {
  Utf16Result122 out;
  for (std::size_t i = 0; i < wide.size(); ++i) {
    const std::uint32_t unit = wide[i];
    std::uint32_t cp = unit;
    if (unit == 0) {
      out.error = detail::err(
          "PathNulRefused",
          "utf16_unit=" + std::to_string(i));
      out.utf8.clear();
      return out;
    }
    if (unit >= 0xD800 && unit <= 0xDBFF) {
      if (i + 1 >= wide.size() || wide[i + 1] < 0xDC00 ||
          wide[i + 1] > 0xDFFF) {
        out.error = detail::err(
            "UnpairedSurrogateRefused",
            "utf16_unit=" + std::to_string(i));
        out.utf8.clear();
        return out;
      }
      cp = 0x10000 + ((unit - 0xD800) << 10) +
           (static_cast<std::uint32_t>(wide[i + 1]) -
            0xDC00);
      ++i;
    } else if (unit >= 0xDC00 && unit <= 0xDFFF) {
      out.error = detail::err(
          "UnpairedSurrogateRefused",
          "utf16_unit=" + std::to_string(i));
      out.utf8.clear();
      return out;
    }
    if (cp < 0x80) {
      out.utf8.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
      out.utf8.push_back(
          static_cast<char>(0xC0 | (cp >> 6)));
      out.utf8.push_back(
          static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
      out.utf8.push_back(
          static_cast<char>(0xE0 | (cp >> 12)));
      out.utf8.push_back(
          static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
      out.utf8.push_back(
          static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
      out.utf8.push_back(
          static_cast<char>(0xF0 | (cp >> 18)));
      out.utf8.push_back(
          static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
      out.utf8.push_back(
          static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
      out.utf8.push_back(
          static_cast<char>(0x80 | (cp & 0x3F)));
    }
  }
  return out;
}

// ---- Path shape -----------------------------------
// The 121 validate_drop_path121 rules, owned
// here so the platform layer stays editor-free;
// the editor adapter static-asserts the caps
// and the 121 queue re-validates at enqueue.
inline std::string validate_platform_path122(
    const std::string& path) {
  if (path.empty())
    return detail::err("EmptyPathRefused", "path_empty");
  if (path.size() > kMaxPathBytes122)
    return detail::err(
        "PathTooLongRefused",
        "bytes=" + std::to_string(path.size()) +
            ":max=" + std::to_string(kMaxPathBytes122));
  if (path.find('\0') != std::string::npos)
    return detail::err("PathNulRefused",
                       "nul_byte_in_path");
  std::size_t bad = 0;
  if (!valid_utf8_122(path, &bad))
    return detail::err("PathNotUtf8Refused",
                       "byte=" + std::to_string(bad));
  if (path.back() == '/' || path.back() == '\\')
    return detail::err("DirectoryDropRefused",
                       "path=" + path +
                           ":folders_not_imported");
  const std::size_t slash = path.find_last_of("/\\");
  const std::string name =
      slash == std::string::npos
          ? path
          : path.substr(slash + 1);
  if (name.empty() || name == "." || name == "..")
    return detail::err("FileNameInvalidRefused",
                       "path=" + path);
  return "";
}

namespace detail {
// Append one decoded path or its named refusal.
inline void accept_path122(ParsedDrop122* out,
                           std::size_t index,
                           const std::string& path) {
  const std::string error =
      validate_platform_path122(path);
  if (!error.empty()) {
    out->refusals.push_back(err(
        "EntryRefused",
        "index=" + std::to_string(index) +
            ":inner=" + error));
    return;
  }
  out->paths.push_back(path);
}
}  // namespace detail

// ---- File URL decoding ----------------------------
// Strict percent-decoding: %XX with hex digits
// only; '+' stays a plus (file URLs are not
// form encoding).
inline std::string percent_decode122(
    std::string_view text, std::string* out) {
  out->clear();
  auto hex = [](char c) -> int {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
  };
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] != '%') {
      out->push_back(text[i]);
      continue;
    }
    if (i + 2 >= text.size() || hex(text[i + 1]) < 0 ||
        hex(text[i + 2]) < 0) {
      return detail::err(
          "MalformedPercentEncodingRefused",
          "offset=" + std::to_string(i));
    }
    const int value =
        hex(text[i + 1]) * 16 + hex(text[i + 2]);
    if (value == 0) {
      return detail::err("PathNulRefused",
                         "percent_encoded_nul:offset=" +
                             std::to_string(i));
    }
    out->push_back(static_cast<char>(value));
    i += 2;
  }
  return "";
}

struct FileUrlResult122 {
  std::string error;  // "" when decoded
  std::string path;
};

// file:///abs/path, file://localhost/abs/path
// and file:/abs/path decode to /abs/path;
// file:///C:/path decodes to C:/path. Any other
// scheme, a non-local host, a relative file URL,
// or an unescaped '?' / '#' is refused by name.
inline FileUrlResult122 parse_file_url122(
    const std::string& url) {
  FileUrlResult122 out;
  const std::size_t colon = url.find(':');
  if (colon == std::string::npos || colon == 0) {
    out.error = detail::err("MalformedUrlRefused",
                            "url=" + url);
    return out;
  }
  const std::string scheme =
      detail::lower_ascii(url.substr(0, colon));
  if (scheme != "file") {
    out.error = detail::err("NonFileUrlRefused",
                            "scheme=" + scheme);
    return out;
  }
  std::string rest = url.substr(colon + 1);
  if (rest.rfind("//", 0) == 0) {
    rest = rest.substr(2);
    const std::size_t slash = rest.find('/');
    const std::string host =
        slash == std::string::npos
            ? rest
            : rest.substr(0, slash);
    if (!host.empty() &&
        detail::lower_ascii(host) != "localhost") {
      out.error = detail::err("NonLocalFileHostRefused",
                              "host=" + host);
      return out;
    }
    rest = slash == std::string::npos
               ? std::string()
               : rest.substr(slash);
  }
  if (rest.empty() || rest.front() != '/') {
    out.error = detail::err("RelativeFileUrlRefused",
                            "url=" + url);
    return out;
  }
  if (rest.find('?') != std::string::npos ||
      rest.find('#') != std::string::npos) {
    out.error = detail::err("MalformedFileUrlRefused",
                            "query_or_fragment:url=" + url);
    return out;
  }
  std::string decoded;
  out.error = percent_decode122(rest, &decoded);
  if (!out.error.empty()) return out;
  // Windows drive form: /C:/path -> C:/path.
  if (decoded.size() >= 3 && decoded[0] == '/' &&
      ((decoded[1] >= 'A' && decoded[1] <= 'Z') ||
       (decoded[1] >= 'a' && decoded[1] <= 'z')) &&
      decoded[2] == ':') {
    decoded = decoded.substr(1);
  }
  out.path = decoded;
  return out;
}

// ---- Win32 WM_DROPFILES model ---------------------
inline bool is_wm_dropfiles122(std::uint32_t message) {
  return message == kWmDropFiles122;
}

// One DragQueryFileW enumeration result.
// wide_length excludes the NUL terminator;
// buffer_cch includes it, so a non-truncated
// entry has buffer_cch > wide_length.
struct Win32FileEntry122 {
  std::uint32_t index = 0;
  std::uint32_t wide_length = 0;
  std::uint32_t buffer_cch = 0;
  bool query_failed = false;
  std::string path_utf8;
  std::string conversion_error;
};

struct Win32DropMessage122 {
  bool has_hdrop = false;
  std::uint32_t reported_count = 0;
  std::vector<Win32FileEntry122> entries;
  bool has_point = false;
  std::int32_t point_x = 0;  // client coordinates
  std::int32_t point_y = 0;
  bool finish_called = false;
};

inline ParsedDrop122 parse_win32_drop122(
    const Win32DropMessage122& message) {
  ParsedDrop122 out;
  out.platform = Platform122::Win32;
  out.source_count = message.reported_count;
  if (!message.has_hdrop) {
    out.error =
        detail::err("NullDropHandleRefused", "hdrop=null");
    return out;
  }
  if (message.reported_count == 0) {
    out.error =
        detail::err("EmptyDropRefused", "files=0");
    return out;
  }
  if (message.reported_count > kMaxDropFiles122) {
    out.error = detail::err(
        "DropTooLargeRefused",
        "files=" + std::to_string(message.reported_count) +
            ":max=" + std::to_string(kMaxDropFiles122));
    return out;
  }
  if (message.entries.size() != message.reported_count) {
    out.error = detail::err(
        "CountMismatchRefused",
        "reported=" +
            std::to_string(message.reported_count) +
            ":enumerated=" +
            std::to_string(message.entries.size()));
    return out;
  }
  if (!message.has_point) {
    out.error = detail::err("MissingDropPointRefused",
                            "DragQueryPoint_failed");
    return out;
  }
  out.x = static_cast<float>(message.point_x);
  out.y = static_cast<float>(message.point_y);
  out.has_position = true;
  for (std::size_t i = 0; i < message.entries.size();
       ++i) {
    const Win32FileEntry122& entry = message.entries[i];
    if (entry.index != i) {
      out.refusals.push_back(detail::entry_err(
          "IndexMismatchRefused", i,
          "entry_index=" + std::to_string(entry.index)));
      continue;
    }
    if (entry.query_failed) {
      out.refusals.push_back(detail::entry_err(
          "QueryFileFailedRefused", i,
          "DragQueryFileW_returned_0"));
      continue;
    }
    if (!entry.conversion_error.empty()) {
      out.refusals.push_back(detail::entry_err(
          "EntryRefused", i,
          "inner=" + entry.conversion_error));
      continue;
    }
    if (entry.wide_length == 0) {
      out.refusals.push_back(detail::entry_err(
          "EmptyPathRefused", i, "wide_length=0"));
      continue;
    }
    if (entry.buffer_cch <= entry.wide_length) {
      out.refusals.push_back(detail::entry_err(
          "TruncatedPathRefused", i,
          "buffer_cch=" +
              std::to_string(entry.buffer_cch) +
              ":wide_length=" +
              std::to_string(entry.wide_length)));
      continue;
    }
    detail::accept_path122(&out, i, entry.path_utf8);
  }
  if (out.paths.empty() && out.error.empty()) {
    out.error = detail::err(
        "NoUsableFilesRefused",
        "files=" + std::to_string(message.reported_count) +
            ":first=" + out.first_refusal());
    out.refusals.clear();
  }
  return out;
}

// Extraction over the DragQueryFile API surface.
// Api provides:
//   using Hdrop;
//   static std::uint32_t query_count(Hdrop);
//     DragQueryFileW(h, 0xFFFFFFFF, nullptr, 0)
//   static std::uint32_t query_file(Hdrop,
//       std::uint32_t index, char16_t* buffer,
//       std::uint32_t buffer_cch);
//     DragQueryFileW; a null buffer returns the
//     wide length excluding the NUL; a too-small
//     buffer copies buffer_cch-1 units plus NUL
//     and returns buffer_cch-1 (truncation).
//   static bool query_point(Hdrop, std::int32_t*,
//       std::int32_t*);  DragQueryPoint
//   static void finish(Hdrop);  DragFinish
// finish runs exactly once for a non-null
// handle, including every refusal path, and
// never for a null handle. An oversize count
// is not enumerated (the parse refuses it
// whole), so a hostile HDROP cannot make the
// extractor allocate unboundedly.
template <typename Api>
Win32DropMessage122 win32_extract122(
    typename Api::Hdrop hdrop) {
  Win32DropMessage122 out;
  if (hdrop == nullptr) return out;
  out.has_hdrop = true;
  struct FinishGuard {
    typename Api::Hdrop handle;
    Win32DropMessage122* message;
    ~FinishGuard() {
      Api::finish(handle);
      message->finish_called = true;
    }
  };
  FinishGuard guard{hdrop, &out};
  out.reported_count = Api::query_count(hdrop);
  out.has_point = Api::query_point(hdrop, &out.point_x,
                                   &out.point_y);
  if (out.reported_count == 0 ||
      out.reported_count > kMaxDropFiles122) {
    return out;
  }
  for (std::uint32_t i = 0; i < out.reported_count;
       ++i) {
    Win32FileEntry122 entry;
    entry.index = i;
    const std::uint32_t length =
        Api::query_file(hdrop, i, nullptr, 0);
    if (length == 0) {
      entry.query_failed = true;
      out.entries.push_back(std::move(entry));
      continue;
    }
    std::u16string buffer(length + 1, u'\0');
    const std::uint32_t copied = Api::query_file(
        hdrop, i, buffer.data(), length + 1);
    entry.wide_length = copied;
    entry.buffer_cch = length + 1;
    if (copied == 0) {
      entry.query_failed = true;
      out.entries.push_back(std::move(entry));
      continue;
    }
    buffer.resize(copied);
    Utf16Result122 converted = utf16_to_utf8_122(buffer);
    entry.path_utf8 = converted.utf8;
    entry.conversion_error = converted.error;
    out.entries.push_back(std::move(entry));
  }
  return out;
}

// ---- Cocoa NSDragging model -----------------------
inline constexpr const char* kCocoaFileUrlType122 =
    "public.file-url";  // NSPasteboardTypeFileURL
inline constexpr const char* kCocoaLegacyFilenamesType122 =
    "NSFilenamesPboardType";
// NSDragOperation bits.
inline constexpr std::uint32_t kCocoaOpCopy122 = 1;
inline constexpr std::uint32_t kCocoaOpLink122 = 2;
inline constexpr std::uint32_t kCocoaOpGeneric122 = 4;
inline constexpr std::uint32_t kCocoaOpPrivate122 = 8;
inline constexpr std::uint32_t kCocoaOpMove122 = 16;
inline constexpr std::uint32_t kCocoaOpDelete122 = 32;

enum class CocoaPhase122 {
  Entered,      // draggingEntered:
  Updated,      // draggingUpdated:
  Exited,       // draggingExited:
  PerformDrop,  // performDragOperation:
};

inline const char* cocoa_phase_name122(
    CocoaPhase122 phase) {
  switch (phase) {
    case CocoaPhase122::Entered: return "entered";
    case CocoaPhase122::Updated: return "updated";
    case CocoaPhase122::Exited: return "exited";
    case CocoaPhase122::PerformDrop: return "perform_drop";
  }
  return "unknown";
}

// One NSPasteboardItem: the types it carries
// and, when it carries the file-URL type, the
// URL string read from it.
struct CocoaItem122 {
  std::vector<std::string> types;
  std::string file_url;
  bool has_type(const char* type) const {
    for (const std::string& carried : types)
      if (carried == type) return true;
    return false;
  }
};

struct CocoaDragMessage122 {
  CocoaPhase122 phase = CocoaPhase122::Entered;
  std::vector<CocoaItem122> items;
  // Legacy NSFilenamesPboardType plist array;
  // has_legacy distinguishes "absent" from
  // "present but empty" (the latter malformed).
  bool has_legacy = false;
  std::vector<std::string> legacy_paths;
  std::uint32_t source_operation_mask = 0;
  // Drag location in view coordinates (origin
  // bottom-left, y up, points); view_height is
  // the content view bounds height in points.
  bool has_location = false;
  double location_x = 0.0;
  double location_y = 0.0;
  double view_height = 0.0;
};

// The NSDragOperation the destination answers:
// Copy only when the editor verdict accepts
// and the source offered Copy, else None (0).
inline std::uint32_t cocoa_operation_verdict122(
    std::uint32_t source_operation_mask, bool accept) {
  if (!accept) return 0;
  return (source_operation_mask & kCocoaOpCopy122) != 0
             ? kCocoaOpCopy122
             : 0;
}

inline ParsedDrop122 parse_cocoa_drag122(
    const CocoaDragMessage122& message) {
  ParsedDrop122 out;
  out.platform = Platform122::Cocoa;
  if (message.phase == CocoaPhase122::Exited) {
    out.error = detail::err(
        "ExitedHasNoPayloadRefused",
        "phase=exited:leave_is_not_a_drop");
    return out;
  }
  if ((message.source_operation_mask & kCocoaOpCopy122) ==
      0) {
    out.error = detail::err(
        "OperationNotOfferedRefused",
        "source_mask=" +
            std::to_string(message.source_operation_mask) +
            ":copy_not_offered");
    return out;
  }
  if (!message.has_location) {
    out.error = detail::err("MissingDragLocationRefused",
                            "draggingLocation_unavailable");
    return out;
  }
  if (!std::isfinite(message.location_x) ||
      !std::isfinite(message.location_y)) {
    out.error = detail::err("InvalidPositionRefused",
                            "cocoa_drag_location");
    return out;
  }
  if (!std::isfinite(message.view_height) ||
      message.view_height <= 0.0) {
    out.error = detail::err(
        "InvalidViewHeightRefused",
        "view_height=" +
            std::to_string(message.view_height));
    return out;
  }
  const double flipped_y =
      message.view_height - message.location_y;
  out.x = static_cast<float>(message.location_x);
  out.y = static_cast<float>(flipped_y);
  if (!std::isfinite(out.x) || !std::isfinite(out.y)) {
    out.error = detail::err("InvalidPositionRefused",
                            "cocoa_drag_location_range");
    return out;
  }
  out.has_position = true;
  const bool any_file_item = [&message]() {
    for (const CocoaItem122& item : message.items)
      if (item.has_type(kCocoaFileUrlType122))
        return true;
    return false;
  }();
  if (!any_file_item && message.has_legacy) {
    // Legacy-only drag: plain paths, no URLs.
    out.source_count = message.legacy_paths.size();
    if (message.legacy_paths.empty()) {
      out.error = detail::err(
          "EmptyDragRefused",
          "legacy_filenames_present_but_empty");
      return out;
    }
    if (message.legacy_paths.size() > kMaxDropFiles122) {
      out.error = detail::err(
          "DropTooLargeRefused",
          "files=" +
              std::to_string(message.legacy_paths.size()) +
              ":max=" + std::to_string(kMaxDropFiles122));
      return out;
    }
    for (std::size_t i = 0;
         i < message.legacy_paths.size(); ++i) {
      detail::accept_path122(&out, i,
                             message.legacy_paths[i]);
    }
  } else {
    out.source_count = message.items.size();
    if (message.has_legacy)
      out.ignored_legacy_count =
          message.legacy_paths.size();
    if (message.items.empty()) {
      out.error =
          detail::err("EmptyDragRefused", "items=0");
      return out;
    }
    if (message.items.size() > kMaxDropFiles122) {
      out.error = detail::err(
          "DropTooLargeRefused",
          "files=" +
              std::to_string(message.items.size()) +
              ":max=" + std::to_string(kMaxDropFiles122));
      return out;
    }
    for (std::size_t i = 0; i < message.items.size();
         ++i) {
      const CocoaItem122& item = message.items[i];
      if (!item.has_type(kCocoaFileUrlType122)) {
        out.refusals.push_back(detail::entry_err(
            "NonFilePasteboardItemRefused", i,
            "types=" + (item.types.empty()
                            ? std::string("none")
                            : item.types.front())));
        continue;
      }
      if (item.file_url.empty()) {
        out.refusals.push_back(detail::entry_err(
            "EmptyFileUrlRefused", i,
            "type=public.file-url"));
        continue;
      }
      FileUrlResult122 decoded =
          parse_file_url122(item.file_url);
      if (!decoded.error.empty()) {
        out.refusals.push_back(detail::entry_err(
            "EntryRefused", i,
            "inner=" + decoded.error));
        continue;
      }
      detail::accept_path122(&out, i, decoded.path);
    }
  }
  if (out.paths.empty() && out.error.empty()) {
    out.error = detail::err(
        "NoUsableFilesRefused",
        "files=" + std::to_string(out.source_count) +
            ":first=" + out.first_refusal());
    out.refusals.clear();
  }
  return out;
}

// ---- X11 Xdnd model -------------------------------
inline constexpr const char* kXdndAware122 = "XdndAware";
inline constexpr const char* kXdndEnter122 = "XdndEnter";
inline constexpr const char* kXdndPosition122 =
    "XdndPosition";
inline constexpr const char* kXdndStatus122 = "XdndStatus";
inline constexpr const char* kXdndLeave122 = "XdndLeave";
inline constexpr const char* kXdndDrop122 = "XdndDrop";
inline constexpr const char* kXdndFinished122 =
    "XdndFinished";
inline constexpr const char* kXdndSelection122 =
    "XdndSelection";
inline constexpr const char* kXdndTypeList122 =
    "XdndTypeList";
inline constexpr const char* kXdndActionCopy122 =
    "XdndActionCopy";
inline constexpr const char* kXdndActionMove122 =
    "XdndActionMove";
inline constexpr const char* kXdndActionLink122 =
    "XdndActionLink";
inline constexpr const char* kXdndActionAsk122 =
    "XdndActionAsk";
inline constexpr const char* kXdndActionPrivate122 =
    "XdndActionPrivate";
inline constexpr const char* kUriListType122 =
    "text/uri-list";

// One Xdnd ClientMessage: the message-type atom
// name (resolved by the host) and data.l[5].
struct XdndClientMessage122 {
  std::string message_type;
  std::array<long, 5> data = {0, 0, 0, 0, 0};
};

// Host atom-id to name resolution; "" for an
// unknown id (the parse keeps it as atom:<id>).
using XdndAtomName122 =
    std::function<std::string(std::uint64_t)>;

namespace detail {
inline std::uint64_t xdnd_window122(long value) {
  return static_cast<std::uint64_t>(
      static_cast<unsigned long>(value));
}
inline std::string xdnd_atom_name122(
    const XdndAtomName122& resolve, long value) {
  const std::uint64_t id = xdnd_window122(value);
  if (id == 0) return "";
  if (resolve) {
    std::string name = resolve(id);
    if (!name.empty()) return name;
  }
  return "atom:" + std::to_string(id);
}
}  // namespace detail

struct XdndEnter122 {
  std::string error;  // malformed message only
  std::uint64_t source_window = 0;
  std::uint32_t version = 0;
  std::uint32_t effective_version = 0;
  bool more_types = false;
  std::vector<std::string> types;
  bool uri_list_offered = false;
};

// XdndEnter: data.l[0] source window, l[1] bit 0
// = more than three types, bits 24-31 = protocol
// version, l[2..4] = up to three type atoms.
// When more_types is set the full list lives in
// the source window's XdndTypeList property; the
// host reads it and passes the names (has_type_
// list distinguishes "read, empty" from "not
// read", the latter a named refusal because the
// uri-list offer cannot be judged).
inline XdndEnter122 parse_xdnd_enter122(
    const XdndClientMessage122& message,
    const XdndAtomName122& resolve,
    bool has_type_list,
    const std::vector<std::string>& type_list) {
  XdndEnter122 out;
  if (message.message_type != kXdndEnter122) {
    out.error = detail::err(
        "WrongXdndMessageRefused",
        "expected=XdndEnter:got=" + message.message_type);
    return out;
  }
  out.source_window =
      detail::xdnd_window122(message.data[0]);
  if (out.source_window == 0) {
    out.error = detail::err("MalformedXdndEnterRefused",
                            "source_window=0");
    return out;
  }
  const std::uint32_t flags = static_cast<std::uint32_t>(
      static_cast<unsigned long>(message.data[1]));
  out.more_types = (flags & 1u) != 0;
  out.version = (flags >> 24) & 0xFFu;
  if (out.version == 0) {
    out.error = detail::err("MalformedXdndEnterRefused",
                            "version=0");
    return out;
  }
  out.effective_version =
      out.version < kXdndVersion122 ? out.version
                                    : kXdndVersion122;
  if (out.more_types) {
    if (!has_type_list) {
      out.error = detail::err(
          "TypeListUnavailableRefused",
          "more_types=1:XdndTypeList_not_read");
      return out;
    }
    out.types = type_list;
  } else {
    for (int i = 2; i <= 4; ++i) {
      std::string name = detail::xdnd_atom_name122(
          resolve, message.data[static_cast<std::size_t>(i)]);
      if (!name.empty()) out.types.push_back(name);
    }
  }
  for (const std::string& type : out.types)
    if (type == kUriListType122)
      out.uri_list_offered = true;
  return out;
}

// XdndPosition packs root coordinates as two
// signed 16-bit halves: x in the high half.
inline std::uint32_t xdnd_pack_position122(
    std::int32_t root_x, std::int32_t root_y) {
  return (static_cast<std::uint32_t>(
              static_cast<std::uint16_t>(root_x))
          << 16) |
         static_cast<std::uint32_t>(
             static_cast<std::uint16_t>(root_y));
}
inline void xdnd_unpack_position122(
    std::uint32_t packed, std::int32_t* root_x,
    std::int32_t* root_y) {
  *root_x = static_cast<std::int16_t>(
      static_cast<std::uint16_t>(packed >> 16));
  *root_y = static_cast<std::int16_t>(
      static_cast<std::uint16_t>(packed & 0xFFFFu));
}

struct XdndPosition122 {
  std::string error;
  std::uint64_t source_window = 0;
  std::int32_t root_x = 0;
  std::int32_t root_y = 0;
  std::uint32_t timestamp = 0;
  std::string action;  // "" when the atom was None
};

// XdndPosition: l[0] source, l[1] reserved,
// l[2] packed root coordinates, l[3] timestamp,
// l[4] requested action atom.
inline XdndPosition122 parse_xdnd_position122(
    const XdndClientMessage122& message,
    const XdndAtomName122& resolve) {
  XdndPosition122 out;
  if (message.message_type != kXdndPosition122) {
    out.error = detail::err(
        "WrongXdndMessageRefused",
        "expected=XdndPosition:got=" +
            message.message_type);
    return out;
  }
  out.source_window =
      detail::xdnd_window122(message.data[0]);
  if (out.source_window == 0) {
    out.error = detail::err(
        "MalformedXdndPositionRefused",
        "source_window=0");
    return out;
  }
  xdnd_unpack_position122(
      static_cast<std::uint32_t>(
          static_cast<unsigned long>(message.data[2])),
      &out.root_x, &out.root_y);
  out.timestamp = static_cast<std::uint32_t>(
      static_cast<unsigned long>(message.data[3]));
  out.action =
      detail::xdnd_atom_name122(resolve, message.data[4]);
  return out;
}

struct XdndLeave122 {
  std::string error;
  std::uint64_t source_window = 0;
};

inline XdndLeave122 parse_xdnd_leave122(
    const XdndClientMessage122& message) {
  XdndLeave122 out;
  if (message.message_type != kXdndLeave122) {
    out.error = detail::err(
        "WrongXdndMessageRefused",
        "expected=XdndLeave:got=" + message.message_type);
    return out;
  }
  out.source_window =
      detail::xdnd_window122(message.data[0]);
  if (out.source_window == 0) {
    out.error = detail::err("MalformedXdndLeaveRefused",
                            "source_window=0");
  }
  return out;
}

struct XdndDrop122 {
  std::string error;
  std::uint64_t source_window = 0;
  std::uint32_t timestamp = 0;
};

// XdndDrop: l[0] source, l[2] timestamp (the
// timestamp the selection conversion must use).
inline XdndDrop122 parse_xdnd_drop122(
    const XdndClientMessage122& message) {
  XdndDrop122 out;
  if (message.message_type != kXdndDrop122) {
    out.error = detail::err(
        "WrongXdndMessageRefused",
        "expected=XdndDrop:got=" + message.message_type);
    return out;
  }
  out.source_window =
      detail::xdnd_window122(message.data[0]);
  if (out.source_window == 0) {
    out.error = detail::err("MalformedXdndDropRefused",
                            "source_window=0");
    return out;
  }
  out.timestamp = static_cast<std::uint32_t>(
      static_cast<unsigned long>(message.data[2]));
  return out;
}

// Atom ids the reply builders write into data.l;
// the host interns them (guarded X11 segment) or
// fabricates them (tests).
struct XdndAtomIds122 {
  std::uint64_t status = 0;
  std::uint64_t finished = 0;
  std::uint64_t action_copy = 0;
};

struct XdndStatusReply122 {
  bool accept = false;
  bool want_updates = true;
  std::string action;
  // XdndStatus data.l: [0] target window,
  // [1] bit 0 accept, bit 1 want position
  // updates, [2..3] accept rectangle (0,0 = the
  // whole window), [4] accepted action atom.
  std::array<long, 5> data_for(
      std::uint64_t target_window,
      const XdndAtomIds122& atoms) const {
    std::array<long, 5> data = {0, 0, 0, 0, 0};
    data[0] = static_cast<long>(target_window);
    data[1] = (accept ? 1L : 0L) |
              (want_updates ? 2L : 0L);
    data[4] = accept
                  ? static_cast<long>(atoms.action_copy)
                  : 0L;
    return data;
  }
};

struct XdndFinishedReply122 {
  bool success = false;
  // XdndFinished data.l: [0] target window,
  // [1] bit 0 success, [2] performed action atom.
  std::array<long, 5> data_for(
      std::uint64_t target_window,
      const XdndAtomIds122& atoms) const {
    std::array<long, 5> data = {0, 0, 0, 0, 0};
    data[0] = static_cast<long>(target_window);
    data[1] = success ? 1L : 0L;
    data[2] = success
                  ? static_cast<long>(atoms.action_copy)
                  : 0L;
    return data;
  }
};

// ---- text/uri-list (RFC 2483) ---------------------
// CRLF-separated URIs, '#' comment lines and
// empty lines skipped. Bare LF is tolerated
// (several sources emit it); a bare CR inside a
// line, a NUL byte in the payload, or leading /
// trailing whitespace on a URI line is malformed
// (a space in a URI must be percent-encoded).
inline ParsedDrop122 parse_uri_list122(
    std::string_view payload) {
  ParsedDrop122 out;
  out.platform = Platform122::X11;
  if (payload.size() > kMaxPayloadBytes122) {
    out.error = detail::err(
        "PayloadTooLargeRefused",
        "bytes=" + std::to_string(payload.size()) +
            ":max=" + std::to_string(kMaxPayloadBytes122));
    return out;
  }
  if (payload.find('\0') != std::string_view::npos) {
    out.error = detail::err("MalformedUriListRefused",
                            "nul_byte_in_payload");
    return out;
  }
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start <= payload.size()) {
    const std::size_t nl = payload.find('\n', start);
    std::string_view line =
        nl == std::string_view::npos
            ? payload.substr(start)
            : payload.substr(start, nl - start);
    if (!line.empty() && line.back() == '\r')
      line.remove_suffix(1);
    lines.emplace_back(line);
    if (nl == std::string_view::npos) break;
    start = nl + 1;
  }
  std::size_t entry_index = 0;
  for (const std::string& line : lines) {
    if (line.empty() || line.front() == '#') continue;
    const std::size_t index = entry_index++;
    if (line.find('\r') != std::string::npos ||
        line.front() == ' ' || line.front() == '\t' ||
        line.back() == ' ' || line.back() == '\t') {
      out.refusals.push_back(detail::entry_err(
          "MalformedUriListLineRefused", index,
          "whitespace_or_bare_cr"));
      continue;
    }
    FileUrlResult122 decoded = parse_file_url122(line);
    if (!decoded.error.empty()) {
      out.refusals.push_back(detail::entry_err(
          "EntryRefused", index,
          "inner=" + decoded.error));
      continue;
    }
    detail::accept_path122(&out, index, decoded.path);
  }
  out.source_count = entry_index;
  if (entry_index == 0) {
    out.error =
        detail::err("EmptyUriListRefused", "entries=0");
    return out;
  }
  if (entry_index > kMaxDropFiles122) {
    out.error = detail::err(
        "DropTooLargeRefused",
        "files=" + std::to_string(entry_index) +
            ":max=" + std::to_string(kMaxDropFiles122));
    out.paths.clear();
    out.refusals.clear();
    return out;
  }
  if (out.paths.empty()) {
    out.error = detail::err(
        "NoUsableFilesRefused",
        "files=" + std::to_string(entry_index) +
            ":first=" + out.first_refusal());
    out.refusals.clear();
  }
  return out;
}

// The selection conversion result the host read
// back. conversion_refused is SelectionNotify
// with property None (the source refused the
// conversion). INCR transfers arrive as chunks;
// terminated records the zero-length final chunk
// the protocol requires.
struct XdndSelection122 {
  bool conversion_refused = false;
  std::string target_type;
  bool incremental = false;
  bool terminated = false;
  std::vector<std::string> chunks;
};

inline ParsedDrop122 parse_xdnd_selection122(
    const XdndSelection122& selection) {
  ParsedDrop122 out;
  out.platform = Platform122::X11;
  if (selection.conversion_refused) {
    out.error = detail::err(
        "SelectionRefusedBySourceRefused",
        "SelectionNotify_property=None");
    return out;
  }
  if (selection.target_type != kUriListType122) {
    out.error = detail::err(
        "SelectionTypeMismatchRefused",
        "target=" + selection.target_type +
            ":expected=text/uri-list");
    return out;
  }
  if (selection.incremental && !selection.terminated) {
    out.error = detail::err(
        "IncompleteIncrementalSelectionRefused",
        "INCR_without_zero_length_terminator:chunks=" +
            std::to_string(selection.chunks.size()));
    return out;
  }
  std::size_t total = 0;
  for (const std::string& chunk : selection.chunks)
    total += chunk.size();
  if (total > kMaxPayloadBytes122) {
    out.error = detail::err(
        "PayloadTooLargeRefused",
        "bytes=" + std::to_string(total) +
            ":max=" + std::to_string(kMaxPayloadBytes122));
    return out;
  }
  std::string payload;
  payload.reserve(total);
  for (const std::string& chunk : selection.chunks)
    payload += chunk;
  return parse_uri_list122(payload);
}

// ---- Xdnd session ---------------------------------
// Idle -> Entered (Position*) -> AwaitingSelection
// -> Idle; Leave from Entered -> Idle. Every
// out-of-order message and source mismatch is a
// named refusal with the session byte-identical.
class XdndSession122 {
 public:
  enum class State { Idle, Entered, AwaitingSelection };

  State state() const { return state_; }
  bool active() const { return state_ != State::Idle; }
  std::uint64_t source_window() const {
    return source_window_;
  }
  bool uri_list_offered() const {
    return uri_list_offered_;
  }
  const std::string& action() const { return action_; }
  std::uint32_t drop_timestamp() const {
    return drop_timestamp_;
  }
  std::size_t enters() const { return enters_; }
  std::size_t positions() const { return positions_; }
  std::size_t leaves() const { return leaves_; }
  std::size_t drops() const { return drops_; }
  std::size_t finished_ok() const { return finished_ok_; }
  std::size_t finished_refused() const {
    return finished_refused_;
  }

  std::string on_enter(const XdndEnter122& enter) {
    if (!enter.error.empty()) return enter.error;
    if (state_ != State::Idle) {
      return detail::err(
          "EnterWhileActiveRefused",
          "state=" + std::string(state_name(state_)) +
              ":source=" +
              std::to_string(source_window_));
    }
    state_ = State::Entered;
    source_window_ = enter.source_window;
    uri_list_offered_ = enter.uri_list_offered;
    action_.clear();
    ++enters_;
    return "";
  }

  std::string on_position(
      const XdndPosition122& position) {
    if (!position.error.empty()) return position.error;
    if (state_ != State::Entered) {
      return detail::err(
          "PositionWithoutEnterRefused",
          "state=" + std::string(state_name(state_)));
    }
    if (position.source_window != source_window_) {
      return detail::err(
          "SourceMismatchRefused",
          "expected_source=" +
              std::to_string(source_window_) +
              ":got=" +
              std::to_string(position.source_window));
    }
    action_ = position.action;
    ++positions_;
    return "";
  }

  // The XdndStatus verdict: accept only when a
  // uri-list is on offer, the requested action
  // is Copy (or unspecified, the pre-action
  // protocol form), and the editor zone verdict
  // the host passes in accepts. A Move / Link /
  // Ask / Private request is answered
  // accept=false, never silently copied.
  XdndStatusReply122 status_reply(
      bool zone_accepts) const {
    XdndStatusReply122 reply;
    reply.action = action_;
    const bool action_ok =
        action_.empty() || action_ == kXdndActionCopy122;
    reply.accept = state_ == State::Entered &&
                   uri_list_offered_ && action_ok &&
                   zone_accepts;
    reply.want_updates = true;
    return reply;
  }

  std::string on_leave(const XdndLeave122& leave) {
    if (!leave.error.empty()) return leave.error;
    if (state_ != State::Entered) {
      return detail::err(
          "LeaveWithoutEnterRefused",
          "state=" + std::string(state_name(state_)));
    }
    if (leave.source_window != source_window_) {
      return detail::err(
          "SourceMismatchRefused",
          "expected_source=" +
              std::to_string(source_window_) +
              ":got=" + std::to_string(leave.source_window));
    }
    reset();
    ++leaves_;
    return "";
  }

  std::string on_drop(const XdndDrop122& drop) {
    if (!drop.error.empty()) return drop.error;
    if (state_ != State::Entered) {
      return detail::err(
          "DropWithoutEnterRefused",
          "state=" + std::string(state_name(state_)));
    }
    if (drop.source_window != source_window_) {
      return detail::err(
          "SourceMismatchRefused",
          "expected_source=" +
              std::to_string(source_window_) +
              ":got=" + std::to_string(drop.source_window));
    }
    if (!uri_list_offered_) {
      return detail::err(
          "NoUriListTypeRefused",
          "drop_without_text_uri_list_offer");
    }
    state_ = State::AwaitingSelection;
    drop_timestamp_ = drop.timestamp;
    ++drops_;
    return "";
  }

  // Terminal: parse the selection and return to
  // Idle whatever the outcome; the host answers
  // XdndFinished with success = parsed.ok() (and
  // the editor dispatch verdict on top).
  ParsedDrop122 on_selection(
      const XdndSelection122& selection) {
    ParsedDrop122 out;
    out.platform = Platform122::X11;
    if (state_ != State::AwaitingSelection) {
      out.error = detail::err(
          "SelectionWithoutDropRefused",
          "state=" + std::string(state_name(state_)));
      return out;
    }
    out = parse_xdnd_selection122(selection);
    if (out.ok())
      ++finished_ok_;
    else
      ++finished_refused_;
    reset();
    return out;
  }

  // Window destroyed / display closed mid-drag.
  void abort() { reset(); }

  static const char* state_name(State state) {
    switch (state) {
      case State::Idle: return "idle";
      case State::Entered: return "entered";
      case State::AwaitingSelection:
        return "awaiting_selection";
    }
    return "idle";
  }

 private:
  void reset() {
    state_ = State::Idle;
    source_window_ = 0;
    uri_list_offered_ = false;
    action_.clear();
    drop_timestamp_ = 0;
  }

  State state_ = State::Idle;
  std::uint64_t source_window_ = 0;
  bool uri_list_offered_ = false;
  std::string action_;
  std::uint32_t drop_timestamp_ = 0;
  std::size_t enters_ = 0;
  std::size_t positions_ = 0;
  std::size_t leaves_ = 0;
  std::size_t drops_ = 0;
  std::size_t finished_ok_ = 0;
  std::size_t finished_refused_ = 0;
};

inline std::string describe_dragsource122() {
  return "DragSource122 win32=WM_DROPFILES"
         " cocoa=NSDragging x11=Xdnd"
         " real_win32_drag_drop=NOT_VERIFIED"
         " real_cocoa_drag_drop=NOT_VERIFIED"
         " real_x11_drag_drop=NOT_VERIFIED"
         " ole_idroptarget=not_implemented"
         " a3_online_authorized=false";
}

}  // namespace wf::dragsource122

// ---- Guarded platform segments --------------------
// The system headers below are included at
// global scope, outside the namespace (Xlib
// typedefs and windows.h declarations must not
// land inside wf::dragsource122), and the
// segment bodies reopen the namespace. With
// WF_HAVE_X11 defined, include this header
// after the other project headers: Xlib's
// global typedefs (Status, None, ...) break
// project headers included after it, the same
// constraint window_x11.cpp already lives with.
// Compiled only on Windows. This VM has no MSVC
// or mingw: the segment is mock-verified through
// the identical win32_extract122 template above
// and a real Windows compile is NOT_VERIFIED.
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <shellapi.h>

static_assert(sizeof(wchar_t) == sizeof(char16_t),
              "DragQueryFileW wide units are UTF-16");

namespace wf::dragsource122 {

struct Win32Api122 {
  using Hdrop = HDROP;
  static std::uint32_t query_count(Hdrop hdrop) {
    return DragQueryFileW(hdrop, 0xFFFFFFFFu, nullptr, 0);
  }
  static std::uint32_t query_file(Hdrop hdrop,
                                  std::uint32_t index,
                                  char16_t* buffer,
                                  std::uint32_t buffer_cch) {
    return DragQueryFileW(
        hdrop, index, reinterpret_cast<LPWSTR>(buffer),
        buffer_cch);
  }
  static bool query_point(Hdrop hdrop,
                          std::int32_t* x,
                          std::int32_t* y) {
    POINT point{};
    if (DragQueryPoint(hdrop, &point) == FALSE)
      return false;
    *x = static_cast<std::int32_t>(point.x);
    *y = static_cast<std::int32_t>(point.y);
    return true;
  }
  static void finish(Hdrop hdrop) { DragFinish(hdrop); }
};

// DragAcceptFiles opt-in: without it the window
// never receives WM_DROPFILES. hwnd is the
// backend's HWND passed as void* so this header
// stays includable from the window layer.
inline void win32_drag_accept122(void* hwnd, bool accept) {
  if (hwnd == nullptr) return;
  DragAcceptFiles(static_cast<HWND>(hwnd),
                  accept ? TRUE : FALSE);
}

}  // namespace wf::dragsource122
#endif  // _WIN32

// ---- X11 guarded segment --------------------------
// Compiled only when the build found X11
// (WF_HAVE_X11, the window_x11.cpp guard). The
// segment compiles against real Xlib headers in
// this VM; no X server run has happened, so the
// runtime behaviour is NOT_VERIFIED.
#if defined(WF_HAVE_X11)
#include <X11/Xatom.h>
#include <X11/Xlib.h>

namespace wf::dragsource122 {

struct XdndAtoms122 {
  Atom aware = 0;
  Atom enter = 0;
  Atom position = 0;
  Atom status = 0;
  Atom leave = 0;
  Atom drop = 0;
  Atom finished = 0;
  Atom selection = 0;
  Atom type_list = 0;
  Atom action_copy = 0;
  Atom uri_list = 0;
  Atom incr = 0;
};

inline XdndAtoms122 xdnd_intern_atoms122(
    Display* display) {
  XdndAtoms122 atoms;
  atoms.aware = XInternAtom(display, kXdndAware122, False);
  atoms.enter = XInternAtom(display, kXdndEnter122, False);
  atoms.position =
      XInternAtom(display, kXdndPosition122, False);
  atoms.status =
      XInternAtom(display, kXdndStatus122, False);
  atoms.leave = XInternAtom(display, kXdndLeave122, False);
  atoms.drop = XInternAtom(display, kXdndDrop122, False);
  atoms.finished =
      XInternAtom(display, kXdndFinished122, False);
  atoms.selection =
      XInternAtom(display, kXdndSelection122, False);
  atoms.type_list =
      XInternAtom(display, kXdndTypeList122, False);
  atoms.action_copy =
      XInternAtom(display, kXdndActionCopy122, False);
  atoms.uri_list =
      XInternAtom(display, kUriListType122, False);
  atoms.incr = XInternAtom(display, "INCR", False);
  return atoms;
}

// Advertise XdndAware with the protocol version
// this layer speaks; without the property no
// source will start an Xdnd drag over the window.
inline void xdnd_set_aware122(Display* display,
                              ::Window window,
                              const XdndAtoms122& atoms) {
  const long version = static_cast<long>(kXdndVersion122);
  XChangeProperty(display, window, atoms.aware, XA_ATOM,
                  32, PropModeReplace,
                  reinterpret_cast<const unsigned char*>(
                      &version),
                  1);
}

inline XdndAtomIds122 xdnd_atom_ids122(
    const XdndAtoms122& atoms) {
  XdndAtomIds122 ids;
  ids.status = static_cast<std::uint64_t>(atoms.status);
  ids.finished =
      static_cast<std::uint64_t>(atoms.finished);
  ids.action_copy =
      static_cast<std::uint64_t>(atoms.action_copy);
  return ids;
}

namespace detail {
inline bool xdnd_send_client122(
    Display* display, ::Window destination, Atom type,
    const std::array<long, 5>& data) {
  XEvent event{};
  event.xclient.type = ClientMessage;
  event.xclient.window = destination;
  event.xclient.message_type = type;
  event.xclient.format = 32;
  for (std::size_t i = 0; i < data.size(); ++i)
    event.xclient.data.l[i] = data[i];
  return XSendEvent(display, destination, False,
                    NoEventMask, &event) != 0;
}
}  // namespace detail

inline bool xdnd_send_status122(
    Display* display, ::Window source, ::Window target,
    const XdndAtoms122& atoms,
    const XdndStatusReply122& reply) {
  return detail::xdnd_send_client122(
      display, source, atoms.status,
      reply.data_for(static_cast<std::uint64_t>(target),
                     xdnd_atom_ids122(atoms)));
}

inline bool xdnd_send_finished122(
    Display* display, ::Window source, ::Window target,
    const XdndAtoms122& atoms, bool success) {
  XdndFinishedReply122 reply;
  reply.success = success;
  return detail::xdnd_send_client122(
      display, source, atoms.finished,
      reply.data_for(static_cast<std::uint64_t>(target),
                     xdnd_atom_ids122(atoms)));
}

// Ask the source to convert the XdndSelection to
// text/uri-list onto our window's property, with
// the XdndDrop timestamp (never CurrentTime).
inline void xdnd_convert_selection122(
    Display* display, ::Window target,
    const XdndAtoms122& atoms, std::uint32_t timestamp) {
  XConvertSelection(display, atoms.selection,
                    atoms.uri_list, atoms.selection,
                    target, static_cast<Time>(timestamp));
}

// Read a property's bytes. Returns false when the
// property is absent. When the actual type is
// INCR, incremental is set and bytes holds the
// announced total size (the caller deletes the
// property to start the chunk stream and then
// appends PropertyNotify chunks). delete_after
// removes the property as part of the read, the
// INCR chunk-advance step.
inline bool xdnd_read_property122(
    Display* display, ::Window window, Atom property,
    const XdndAtoms122& atoms, bool delete_after,
    std::string* bytes, bool* incremental) {
  *incremental = false;
  bytes->clear();
  Atom actual_type = 0;
  int actual_format = 0;
  unsigned long item_count = 0;
  unsigned long bytes_after = 0;
  unsigned char* data = nullptr;
  const int status = XGetWindowProperty(
      display, window, property, 0, 0x1FFFFFFF,
      delete_after ? True : False, AnyPropertyType,
      &actual_type, &actual_format, &item_count,
      &bytes_after, &data);
  if (status != Success || actual_type == 0) {
    if (data != nullptr) XFree(data);
    return false;
  }
  if (actual_type == atoms.incr) *incremental = true;
  if (data != nullptr && actual_format > 0) {
    const std::size_t byte_count =
        static_cast<std::size_t>(item_count) *
        static_cast<std::size_t>(actual_format / 8);
    bytes->assign(reinterpret_cast<const char*>(data),
                  byte_count);
  }
  if (data != nullptr) XFree(data);
  return true;
}

// Atom names of a 32-bit atom-list property
// (XdndTypeList on the source window).
inline bool xdnd_read_type_list122(
    Display* display, ::Window source,
    const XdndAtoms122& atoms,
    std::vector<std::string>* names) {
  names->clear();
  Atom actual_type = 0;
  int actual_format = 0;
  unsigned long item_count = 0;
  unsigned long bytes_after = 0;
  unsigned char* data = nullptr;
  const int status = XGetWindowProperty(
      display, source, atoms.type_list, 0, 0x1FFFFFFF,
      False, XA_ATOM, &actual_type, &actual_format,
      &item_count, &bytes_after, &data);
  if (status != Success || data == nullptr ||
      actual_format != 32) {
    if (data != nullptr) XFree(data);
    return false;
  }
  const long* atoms_data =
      reinterpret_cast<const long*>(data);
  for (unsigned long i = 0; i < item_count; ++i) {
    char* name = XGetAtomName(
        display, static_cast<Atom>(atoms_data[i]));
    if (name != nullptr) {
      names->emplace_back(name);
      XFree(name);
    }
  }
  XFree(data);
  return true;
}

}  // namespace wf::dragsource122
#endif  // WF_HAVE_X11
