// 122nd cut B group: platform drag-and-drop
// source wiring data layer
// (platform/dragsource122.h parsers +
// editor/editor_dragsource122.h adapter into
// the 121 hover machine and drop entry).
// Covers:
//   - shared decoding: strict UTF-8 validation,
//     UTF-16 to UTF-8 with surrogate pairs and
//     unpaired-surrogate named refusals, strict
//     percent-decoding ('+' stays a plus), file
//     URL rules (localhost only, drive form,
//     query/fragment refused);
//   - Win32 WM_DROPFILES model: DragQueryFileW
//     semantics through a mock HDROP table
//     (count query, wide length excluding NUL,
//     truncation, DragQueryPoint, DragFinish
//     exactly once including refusal paths,
//     oversize counts never enumerated), parse
//     refusals named per entry with isolation;
//   - Cocoa NSDragging model: pasteboard file
//     URL items, non-file item isolation, legacy
//     NSFilenamesPboardType fallback and
//     precedence, source operation mask must
//     offer Copy, view-coordinate y flip;
//   - X11 Xdnd model: Enter version/types and
//     the XdndTypeList path, packed root
//     coordinates, action negotiation (Move is
//     answered accept=false), session order and
//     source-mismatch refusals with state
//     unchanged, XdndStatus/XdndFinished reply
//     bits, text/uri-list parsing (CRLF, '#'
//     comments, malformed lines isolated), INCR
//     chunk assembly and unterminated refusal;
//   - editor adapter: Cocoa hover phases onto
//     the 121 machine with extension kinds,
//     Win32/Xdnd synthesized hover enter at the
//     terminal drop, zone destination folders,
//     outside-zone and malformed terminal drops
//     refused with nothing dispatched, counters;
//   - WindowEvent drag shape and the Cocoa
//     adapter inject_drag122 flip/queue path.
// Fixture paths are neutral placeholders.
// Honest gaps: real Win32 / Cocoa / X11
// drag-and-drop on a real window NOT_VERIFIED
// (mock HDROP, fabricated pasteboard and
// ClientMessage models; the X11 guarded segment
// compiles against real Xlib headers and
// window_x11.cpp drives it, but no X server run
// has happened; the Win32 segment is not
// compiled by MSVC/mingw here and the Cocoa
// segment is not compiled by Xcode); real
// import / GPU NOT_VERIFIED from 121. A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -O0 -Wall -Wextra
//   -Wshadow -Wpedantic -Werror
//   tests/test_editor122.cpp
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/editor/editor_cocoa_window89.h"
#include "weftforge/editor/editor_dragsource122.h"
#include "weftforge/platform/window.h"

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

namespace plat = wf::dragsource122;
namespace ed = wf::editor::dragsource122;
namespace dd = wf::editor::dragdrop121;

std::vector<dd::ZoneRect121> zones122() {
  std::vector<dd::ZoneRect121> zones;
  dd::ZoneRect121 content;
  content.zone = dd::Zone121::ContentBrowser;
  content.x0 = 0.0f;
  content.y0 = 0.0f;
  content.x1 = 400.0f;
  content.y1 = 720.0f;
  content.valid = true;
  zones.push_back(content);
  dd::ZoneRect121 viewport;
  viewport.zone = dd::Zone121::Viewport;
  viewport.x0 = 400.0f;
  viewport.y0 = 0.0f;
  viewport.x1 = 1280.0f;
  viewport.y1 = 720.0f;
  viewport.valid = true;
  zones.push_back(viewport);
  dd::ZoneRect121 outliner;
  outliner.zone = dd::Zone121::Outliner;
  outliner.x0 = 0.0f;
  outliner.y0 = 720.0f;
  outliner.x1 = 1280.0f;
  outliner.y1 = 760.0f;
  outliner.valid = true;
  zones.push_back(outliner);
  return zones;
}

struct DropRecorder {
  std::vector<std::vector<std::string>> calls;
  std::vector<std::string> dests;
  std::string result;
  ed::DropFn122 fn() {
    return [this](const std::vector<std::string>& paths,
                  const std::string& dest) {
      calls.push_back(paths);
      dests.push_back(dest);
      return result;
    };
  }
};

// Mock HDROP table with DragQueryFileW
// semantics: count query, null-buffer length
// query excluding the NUL, too-small buffer
// truncates to buffer_cch-1 units plus NUL.
struct MockHdrop {
  std::vector<std::u16string> files;
  bool has_point = true;
  std::int32_t point_x = 0;
  std::int32_t point_y = 0;
  int finish_count = 0;
  int count_queries = 0;
};
struct MockWin32Api122 {
  using Hdrop = MockHdrop*;
  static std::uint32_t query_count(Hdrop hdrop) {
    ++hdrop->count_queries;
    return static_cast<std::uint32_t>(hdrop->files.size());
  }
  static std::uint32_t query_file(Hdrop hdrop,
                                  std::uint32_t index,
                                  char16_t* buffer,
                                  std::uint32_t buffer_cch) {
    if (index >= hdrop->files.size()) return 0;
    const std::u16string& file = hdrop->files[index];
    if (buffer == nullptr)
      return static_cast<std::uint32_t>(file.size());
    if (buffer_cch == 0) return 0;
    std::size_t copied = file.size();
    if (copied > buffer_cch - 1) copied = buffer_cch - 1;
    for (std::size_t i = 0; i < copied; ++i)
      buffer[i] = file[i];
    buffer[copied] = u'\0';
    return static_cast<std::uint32_t>(copied);
  }
  static bool query_point(Hdrop hdrop, std::int32_t* x,
                          std::int32_t* y) {
    if (!hdrop->has_point) return false;
    *x = hdrop->point_x;
    *y = hdrop->point_y;
    return true;
  }
  static void finish(Hdrop hdrop) {
    ++hdrop->finish_count;
  }
};

plat::Win32FileEntry122 win_entry(std::uint32_t index,
                                  const std::string& path) {
  plat::Win32FileEntry122 entry;
  entry.index = index;
  entry.wide_length =
      static_cast<std::uint32_t>(path.size());
  entry.buffer_cch = entry.wide_length + 1;
  entry.path_utf8 = path;
  return entry;
}

plat::CocoaDragMessage122 cocoa_msg(
    plat::CocoaPhase122 phase,
    std::vector<plat::CocoaItem122> items) {
  plat::CocoaDragMessage122 message;
  message.phase = phase;
  message.items = std::move(items);
  message.source_operation_mask = plat::kCocoaOpCopy122;
  message.has_location = true;
  message.location_x = 100.0;
  message.location_y = 620.0;  // view coords, y up
  message.view_height = 720.0;
  return message;
}

plat::CocoaItem122 file_item(const std::string& url) {
  plat::CocoaItem122 item;
  item.types.push_back(plat::kCocoaFileUrlType122);
  item.file_url = url;
  return item;
}

plat::XdndClientMessage122 xdnd_msg(
    const char* type, long d0, long d1, long d2, long d3,
    long d4) {
  plat::XdndClientMessage122 message;
  message.message_type = type;
  message.data = {d0, d1, d2, d3, d4};
  return message;
}

// Fake atom ids: 100 uri-list, 101 png type,
// 200 copy, 201 move, 300 status, 301 finished.
std::string fake_atom_name(std::uint64_t id) {
  switch (id) {
    case 100: return plat::kUriListType122;
    case 101: return "image/png";
    case 200: return plat::kXdndActionCopy122;
    case 201: return plat::kXdndActionMove122;
    default: return "";
  }
}

void test_shared_decoding() {
  check(!plat::kRealWin32DragDropVerified &&
            !plat::kRealCocoaDragDropVerified &&
            !plat::kRealX11DragDropVerified &&
            !plat::kOleDropTargetImplemented &&
            !plat::kA3Authorized &&
            !ed::kRealOsDragDropVerified &&
            !ed::kRegisteredAsPanel &&
            ed::kAppPanelCount122 == 68,
        "caliber constants");
  check(contains(plat::describe_dragsource122(),
                 "real_x11_drag_drop=NOT_VERIFIED") &&
            contains(plat::describe_dragsource122(),
                     "a3_online_authorized=false"),
        "describe NOT_VERIFIED");
  check(plat::is_wm_dropfiles122(0x0233) &&
            !plat::is_wm_dropfiles122(0x0200),
        "WM_DROPFILES id");

  std::size_t bad = 0;
  check(plat::valid_utf8_122("plain/path.png", &bad),
        "utf8 ascii");
  check(plat::valid_utf8_122("\xE6\xA8\xA1\xE5\x9E\x8B",
                             &bad),
        "utf8 cjk");
  check(plat::valid_utf8_122("\xF0\x9F\x98\x80", &bad),
        "utf8 emoji");
  check(!plat::valid_utf8_122("\xC0\x80", &bad),
        "utf8 overlong refused");
  check(!plat::valid_utf8_122("\xED\xA0\x80", &bad),
        "utf8 surrogate refused");
  check(!plat::valid_utf8_122("\xE6\xA8", &bad),
        "utf8 truncated refused");
  check(!plat::valid_utf8_122("\xF4\x90\x80\x80", &bad),
        "utf8 above U+10FFFF refused");

  plat::Utf16Result122 converted =
      plat::utf16_to_utf8_122(u"C:\\assets\\hero.glb");
  check(converted.error.empty() &&
            converted.utf8 == "C:\\assets\\hero.glb",
        "utf16 ascii");
  converted = plat::utf16_to_utf8_122(
      std::u16string(u"\x6A21\x578B") +
      std::u16string(u"\xD83D\xDE00"));
  check(converted.error.empty() &&
            converted.utf8 ==
                "\xE6\xA8\xA1\xE5\x9E\x8B\xF0\x9F\x98\x80",
        "utf16 cjk + surrogate pair");
  converted =
      plat::utf16_to_utf8_122(std::u16string(u"\xD83D"));
  check(contains(converted.error,
                 "UnpairedSurrogateRefused"),
        "utf16 unpaired high refused");
  converted =
      plat::utf16_to_utf8_122(std::u16string(u"\xDE00"));
  check(contains(converted.error,
                 "UnpairedSurrogateRefused"),
        "utf16 lone low refused");
  std::u16string with_nul(u"a");
  with_nul.push_back(u'\0');
  with_nul += u"b";
  converted = plat::utf16_to_utf8_122(with_nul);
  check(contains(converted.error, "PathNulRefused"),
        "utf16 nul refused");

  std::string decoded;
  check(plat::percent_decode122("a%20b+c%2Fd", &decoded)
                .empty() &&
            decoded == "a b+c/d",
        "percent decode plus literal");
  check(contains(plat::percent_decode122("a%ZZ", &decoded),
                 "MalformedPercentEncodingRefused"),
        "percent bad hex refused");
  check(contains(plat::percent_decode122("a%2", &decoded),
                 "MalformedPercentEncodingRefused"),
        "percent truncated refused");
  check(contains(plat::percent_decode122("a%00b", &decoded),
                 "PathNulRefused"),
        "percent nul refused");

  plat::FileUrlResult122 url =
      plat::parse_file_url122("file:///tmp/a%20b.png");
  check(url.error.empty() && url.path == "/tmp/a b.png",
        "file url basic");
  url = plat::parse_file_url122(
      "file://localhost/tmp/hero.glb");
  check(url.error.empty() && url.path == "/tmp/hero.glb",
        "file url localhost");
  url = plat::parse_file_url122("FILE:///tmp/hero.glb");
  check(url.error.empty(), "file url scheme case");
  url = plat::parse_file_url122("file:/tmp/hero.glb");
  check(url.error.empty() && url.path == "/tmp/hero.glb",
        "file url single slash");
  url = plat::parse_file_url122("file:///C:/assets/x.glb");
  check(url.error.empty() && url.path == "C:/assets/x.glb",
        "file url drive form");
  url = plat::parse_file_url122("file://otherhost/tmp/x");
  check(contains(url.error, "NonLocalFileHostRefused"),
        "file url remote host refused");
  url = plat::parse_file_url122("https://example.com/x");
  check(contains(url.error, "NonFileUrlRefused"),
        "https url refused");
  url = plat::parse_file_url122("file:relative/path.png");
  check(contains(url.error, "RelativeFileUrlRefused"),
        "relative file url refused");
  url = plat::parse_file_url122("file:///tmp/x.png?v=1");
  check(contains(url.error, "MalformedFileUrlRefused"),
        "file url query refused");
  url = plat::parse_file_url122("file:///tmp/x.png#frag");
  check(contains(url.error, "MalformedFileUrlRefused"),
        "file url fragment refused");
  url = plat::parse_file_url122("no-colon-here");
  check(contains(url.error, "MalformedUrlRefused"),
        "url without scheme refused");
}

void test_win32_parse() {
  plat::Win32DropMessage122 message;
  message.has_hdrop = true;
  message.reported_count = 2;
  message.entries.push_back(
      win_entry(0, "C:\\assets\\hero.glb"));
  message.entries.push_back(
      win_entry(1, "\\\\server\\share\\tex.png"));
  message.has_point = true;
  message.point_x = 120;
  message.point_y = 240;
  plat::ParsedDrop122 parsed =
      plat::parse_win32_drop122(message);
  check(parsed.ok() && parsed.paths.size() == 2 &&
            parsed.x == 120.0f && parsed.y == 240.0f &&
            parsed.has_position &&
            parsed.source_count == 2,
        "win32 parse ok incl UNC");

  plat::Win32DropMessage122 null_msg;
  parsed = plat::parse_win32_drop122(null_msg);
  check(contains(parsed.error, "NullDropHandleRefused") &&
            parsed.paths.empty(),
        "win32 null hdrop refused");

  message.reported_count = 0;
  message.entries.clear();
  parsed = plat::parse_win32_drop122(message);
  check(contains(parsed.error, "EmptyDropRefused"),
        "win32 empty refused");

  message.reported_count = 257;
  parsed = plat::parse_win32_drop122(message);
  check(contains(parsed.error, "DropTooLargeRefused"),
        "win32 oversize refused whole");

  message.reported_count = 2;
  message.entries.push_back(win_entry(0, "C:\\a.png"));
  parsed = plat::parse_win32_drop122(message);
  check(contains(parsed.error, "CountMismatchRefused"),
        "win32 count mismatch refused");

  message.entries.push_back(win_entry(1, "C:\\b.png"));
  message.has_point = false;
  parsed = plat::parse_win32_drop122(message);
  check(contains(parsed.error, "MissingDropPointRefused"),
        "win32 missing point refused");
  message.has_point = true;

  // Per-entry isolation: one query failure, one
  // truncated, one directory, one good file.
  message.reported_count = 4;
  message.entries.clear();
  plat::Win32FileEntry122 failed = win_entry(0, "");
  failed.query_failed = true;
  message.entries.push_back(failed);
  plat::Win32FileEntry122 truncated =
      win_entry(1, "C:\\long\\path.png");
  truncated.buffer_cch = truncated.wide_length;
  message.entries.push_back(truncated);
  message.entries.push_back(win_entry(2, "C:\\folder\\"));
  message.entries.push_back(win_entry(3, "C:\\good.glb"));
  parsed = plat::parse_win32_drop122(message);
  check(parsed.ok() && parsed.paths.size() == 1 &&
            parsed.refusals.size() == 3 &&
            contains(parsed.refusals[0],
                     "QueryFileFailedRefused") &&
            contains(parsed.refusals[1],
                     "TruncatedPathRefused") &&
            contains(parsed.refusals[2],
                     "DirectoryDropRefused"),
        "win32 per-entry isolation named");

  message.reported_count = 1;
  message.entries.clear();
  message.entries.push_back(win_entry(7, "C:\\a.png"));
  parsed = plat::parse_win32_drop122(message);
  check(contains(parsed.error, "NoUsableFilesRefused") &&
            contains(parsed.error, "IndexMismatchRefused") &&
            parsed.paths.empty(),
        "win32 index mismatch all-refused");

  message.entries.clear();
  plat::Win32FileEntry122 conv = win_entry(0, "");
  conv.wide_length = 3;
  conv.buffer_cch = 4;
  conv.conversion_error =
      "DragSource122:UnpairedSurrogateRefused:utf16_unit=1";
  message.entries.push_back(conv);
  parsed = plat::parse_win32_drop122(message);
  check(contains(parsed.error, "NoUsableFilesRefused") &&
            contains(parsed.error,
                     "UnpairedSurrogateRefused"),
        "win32 conversion refusal named");

  message.entries.clear();
  message.entries.push_back(win_entry(
      0, "C:\\" + std::string(1100, 'a') + ".png"));
  parsed = plat::parse_win32_drop122(message);
  check(contains(parsed.error, "PathTooLongRefused"),
        "win32 oversize path refused");
}

void test_win32_mock_extraction() {
  MockHdrop hdrop;
  hdrop.files.push_back(u"C:\\assets\\hero.glb");
  hdrop.files.push_back(
      std::u16string(u"C:\\") + std::u16string(u"\x6A21") +
      u".png");
  hdrop.point_x = 500;
  hdrop.point_y = 300;
  plat::Win32DropMessage122 message =
      plat::win32_extract122<MockWin32Api122>(&hdrop);
  check(message.has_hdrop && message.finish_called &&
            hdrop.finish_count == 1 &&
            hdrop.count_queries == 1 &&
            message.reported_count == 2 &&
            message.entries.size() == 2 &&
            message.has_point && message.point_x == 500,
        "mock extraction finish exactly once");
  plat::ParsedDrop122 parsed =
      plat::parse_win32_drop122(message);
  check(parsed.ok() && parsed.paths.size() == 2 &&
            parsed.paths[1] ==
                "C:\\\xE6\xA8\xA1.png",
        "mock extraction utf16 path decoded");

  // Null handle: no finish, named refusal.
  message = plat::win32_extract122<MockWin32Api122>(nullptr);
  check(!message.has_hdrop && !message.finish_called,
        "mock null hdrop no finish");

  // Oversize count is never enumerated.
  MockHdrop big;
  for (int i = 0; i < 300; ++i)
    big.files.push_back(u"C:\\a.png");
  message = plat::win32_extract122<MockWin32Api122>(&big);
  check(message.entries.empty() &&
            message.reported_count == 300 &&
            big.finish_count == 1,
        "mock oversize not enumerated");
  parsed = plat::parse_win32_drop122(message);
  check(contains(parsed.error, "DropTooLargeRefused"),
        "mock oversize parse refusal");

  // Empty name and unpaired surrogate isolate.
  MockHdrop mixed;
  mixed.files.push_back(u"");
  mixed.files.push_back(std::u16string(u"\xD83D.png"));
  mixed.files.push_back(u"C:\\good.wav");
  message = plat::win32_extract122<MockWin32Api122>(&mixed);
  parsed = plat::parse_win32_drop122(message);
  check(parsed.ok() && parsed.paths.size() == 1 &&
            parsed.refusals.size() == 2 &&
            mixed.finish_count == 1,
        "mock mixed isolation");

  // Direct truncation semantics of the mock API
  // surface itself (buffer_cch includes the NUL).
  MockHdrop one;
  one.files.push_back(u"C:\\abcdef.png");
  char16_t buffer[6] = {};
  const std::uint32_t copied =
      MockWin32Api122::query_file(&one, 0, buffer, 6);
  check(copied == 5 && buffer[5] == u'\0',
        "mock DragQueryFile truncation semantics");
}

void test_cocoa_parse() {
  plat::CocoaDragMessage122 message = cocoa_msg(
      plat::CocoaPhase122::Entered,
      {file_item("file:///tmp/hero.glb"),
       file_item("file:///tmp/a%20b.png")});
  plat::ParsedDrop122 parsed =
      plat::parse_cocoa_drag122(message);
  check(parsed.ok() && parsed.paths.size() == 2 &&
            parsed.paths[1] == "/tmp/a b.png" &&
            parsed.x == 100.0f && parsed.y == 100.0f,
        "cocoa parse ok y flipped 720-620");

  plat::CocoaItem122 text;
  text.types.push_back("public.utf8-plain-text");
  message = cocoa_msg(plat::CocoaPhase122::Entered,
                      {text,
                       file_item("file:///tmp/hero.glb")});
  parsed = plat::parse_cocoa_drag122(message);
  check(parsed.ok() && parsed.paths.size() == 1 &&
            parsed.refusals.size() == 1 &&
            contains(parsed.refusals[0],
                     "NonFilePasteboardItemRefused"),
        "cocoa non-file item isolated");

  message = cocoa_msg(plat::CocoaPhase122::Entered, {text});
  parsed = plat::parse_cocoa_drag122(message);
  check(contains(parsed.error, "NoUsableFilesRefused") &&
            contains(parsed.error,
                     "NonFilePasteboardItemRefused"),
        "cocoa all non-file refused");

  message = cocoa_msg(plat::CocoaPhase122::Entered,
                      {file_item("https://example.com/x")});
  parsed = plat::parse_cocoa_drag122(message);
  check(contains(parsed.error, "NonFileUrlRefused"),
        "cocoa https item refused");

  message = cocoa_msg(plat::CocoaPhase122::Entered,
                      {file_item("")});
  parsed = plat::parse_cocoa_drag122(message);
  check(contains(parsed.error, "EmptyFileUrlRefused"),
        "cocoa empty file url refused");

  // Legacy-only fallback.
  message = cocoa_msg(plat::CocoaPhase122::PerformDrop,
                      {text});
  message.has_legacy = true;
  message.legacy_paths = {"/tmp/legacy.wav",
                          "/tmp/other.aicl"};
  parsed = plat::parse_cocoa_drag122(message);
  check(parsed.ok() && parsed.paths.size() == 2 &&
            parsed.ignored_legacy_count == 0,
        "cocoa legacy fallback");

  // Modern file URLs win over legacy.
  message = cocoa_msg(plat::CocoaPhase122::PerformDrop,
                      {file_item("file:///tmp/modern.glb")});
  message.has_legacy = true;
  message.legacy_paths = {"/tmp/legacy.wav"};
  parsed = plat::parse_cocoa_drag122(message);
  check(parsed.ok() && parsed.paths.size() == 1 &&
            parsed.paths[0] == "/tmp/modern.glb" &&
            parsed.ignored_legacy_count == 1,
        "cocoa file url precedence over legacy");

  message = cocoa_msg(plat::CocoaPhase122::Entered, {});
  message.has_legacy = true;
  parsed = plat::parse_cocoa_drag122(message);
  check(contains(parsed.error, "EmptyDragRefused"),
        "cocoa legacy present but empty refused");

  message = cocoa_msg(plat::CocoaPhase122::Entered,
                      {file_item("file:///tmp/x.png")});
  message.source_operation_mask = plat::kCocoaOpMove122;
  parsed = plat::parse_cocoa_drag122(message);
  check(contains(parsed.error,
                 "OperationNotOfferedRefused"),
        "cocoa move-only mask refused");
  check(plat::cocoa_operation_verdict122(
            plat::kCocoaOpCopy122 | plat::kCocoaOpMove122,
            true) == plat::kCocoaOpCopy122 &&
            plat::cocoa_operation_verdict122(
                plat::kCocoaOpMove122, true) == 0 &&
            plat::cocoa_operation_verdict122(
                plat::kCocoaOpCopy122, false) == 0,
        "cocoa operation verdict");

  message = cocoa_msg(plat::CocoaPhase122::Entered,
                      {file_item("file:///tmp/x.png")});
  message.has_location = false;
  parsed = plat::parse_cocoa_drag122(message);
  check(contains(parsed.error,
                 "MissingDragLocationRefused"),
        "cocoa missing location refused");
  message.has_location = true;
  message.location_x =
      std::numeric_limits<double>::quiet_NaN();
  parsed = plat::parse_cocoa_drag122(message);
  check(contains(parsed.error, "InvalidPositionRefused"),
        "cocoa NaN location refused");
  message.location_x = 10.0;
  message.view_height = 0.0;
  parsed = plat::parse_cocoa_drag122(message);
  check(contains(parsed.error, "InvalidViewHeightRefused"),
        "cocoa zero view height refused");

  message = cocoa_msg(plat::CocoaPhase122::Exited, {});
  parsed = plat::parse_cocoa_drag122(message);
  check(contains(parsed.error,
                 "ExitedHasNoPayloadRefused"),
        "cocoa exited has no payload");

  message = cocoa_msg(plat::CocoaPhase122::Entered, {});
  parsed = plat::parse_cocoa_drag122(message);
  check(contains(parsed.error, "EmptyDragRefused"),
        "cocoa empty items refused");

  std::vector<plat::CocoaItem122> many;
  for (int i = 0; i < 257; ++i)
    many.push_back(file_item("file:///tmp/x.png"));
  message = cocoa_msg(plat::CocoaPhase122::Entered, many);
  parsed = plat::parse_cocoa_drag122(message);
  check(contains(parsed.error, "DropTooLargeRefused"),
        "cocoa oversize refused whole");
}

void test_uri_list() {
  plat::ParsedDrop122 parsed = plat::parse_uri_list122(
      "# comment\r\n"
      "file:///tmp/hero.glb\r\n"
      "\r\n"
      "file://localhost/tmp/a%20b.png\r\n");
  check(parsed.ok() && parsed.paths.size() == 2 &&
            parsed.source_count == 2,
        "uri-list CRLF comments empty lines");

  parsed = plat::parse_uri_list122(
      "file:///tmp/a.png\nfile:///tmp/b.png\n");
  check(parsed.ok() && parsed.paths.size() == 2,
        "uri-list bare LF tolerated");

  parsed = plat::parse_uri_list122(
      "file:///tmp/a.png\rfile:///tmp/b.png\r\n"
      "file:///tmp/c.png\r\n");
  check(parsed.ok() && parsed.paths.size() == 1 &&
            parsed.refusals.size() == 1 &&
            contains(parsed.refusals[0],
                     "MalformedUriListLineRefused"),
        "uri-list bare CR line isolated");

  parsed = plat::parse_uri_list122(
      " file:///tmp/a.png\r\nfile:///tmp/b.png\r\n");
  check(parsed.ok() && parsed.paths.size() == 1 &&
            parsed.refusals.size() == 1,
        "uri-list leading space isolated");

  std::string with_nul = "file:///tmp/a.png\r\n";
  with_nul.push_back('\0');
  parsed = plat::parse_uri_list122(with_nul);
  check(contains(parsed.error, "MalformedUriListRefused"),
        "uri-list NUL payload refused whole");

  parsed = plat::parse_uri_list122("# only comments\r\n");
  check(contains(parsed.error, "EmptyUriListRefused"),
        "uri-list empty refused");

  parsed = plat::parse_uri_list122(
      "https://example.com/x\r\n"
      "file://otherhost/tmp/y\r\n"
      "file:///tmp/good.wav\r\n");
  check(parsed.ok() && parsed.paths.size() == 1 &&
            parsed.refusals.size() == 2,
        "uri-list scheme and host isolation");

  std::string many;
  for (int i = 0; i < 257; ++i)
    many += "file:///tmp/x.png\r\n";
  parsed = plat::parse_uri_list122(many);
  check(contains(parsed.error, "DropTooLargeRefused") &&
            parsed.paths.empty(),
        "uri-list oversize refused whole");

  const std::string huge(plat::kMaxPayloadBytes122 + 1,
                         'a');
  parsed = plat::parse_uri_list122(huge);
  check(contains(parsed.error, "PayloadTooLargeRefused"),
        "uri-list payload cap refused");
}

void test_xdnd_parse() {
  const long version5 = static_cast<long>(5) << 24;
  plat::XdndEnter122 enter = plat::parse_xdnd_enter122(
      xdnd_msg(plat::kXdndEnter122, 42, version5, 100, 101,
               0),
      fake_atom_name, false, {});
  check(enter.error.empty() && enter.source_window == 42 &&
            enter.version == 5 &&
            enter.effective_version == 5 &&
            enter.uri_list_offered &&
            enter.types.size() == 2,
        "xdnd enter three types");

  enter = plat::parse_xdnd_enter122(
      xdnd_msg(plat::kXdndEnter122, 42,
               static_cast<long>(9) << 24, 100, 0, 0),
      fake_atom_name, false, {});
  check(enter.error.empty() && enter.version == 9 &&
            enter.effective_version == 5,
        "xdnd enter version clamped");

  enter = plat::parse_xdnd_enter122(
      xdnd_msg(plat::kXdndEnter122, 42, 0, 100, 0, 0),
      fake_atom_name, false, {});
  check(contains(enter.error, "MalformedXdndEnterRefused"),
        "xdnd enter version zero refused");

  enter = plat::parse_xdnd_enter122(
      xdnd_msg(plat::kXdndEnter122, 0, version5, 100, 0, 0),
      fake_atom_name, false, {});
  check(contains(enter.error, "MalformedXdndEnterRefused"),
        "xdnd enter source zero refused");

  const long more = version5 | 1L;
  enter = plat::parse_xdnd_enter122(
      xdnd_msg(plat::kXdndEnter122, 42, more, 101, 0, 0),
      fake_atom_name, true,
      {"image/png", plat::kUriListType122});
  check(enter.error.empty() && enter.more_types &&
            enter.uri_list_offered &&
            enter.types.size() == 2,
        "xdnd enter type list property");
  enter = plat::parse_xdnd_enter122(
      xdnd_msg(plat::kXdndEnter122, 42, more, 101, 0, 0),
      fake_atom_name, false, {});
  check(contains(enter.error,
                 "TypeListUnavailableRefused"),
        "xdnd enter unread type list refused");

  enter = plat::parse_xdnd_enter122(
      xdnd_msg(plat::kXdndPosition122, 42, version5, 100, 0,
               0),
      fake_atom_name, false, {});
  check(contains(enter.error, "WrongXdndMessageRefused"),
        "xdnd wrong message refused");

  std::int32_t root_x = 0;
  std::int32_t root_y = 0;
  plat::xdnd_unpack_position122(
      plat::xdnd_pack_position122(-120, 340), &root_x,
      &root_y);
  check(root_x == -120 && root_y == 340,
        "xdnd packed position negative roundtrip");

  const std::uint32_t packed =
      plat::xdnd_pack_position122(640, 480);
  plat::XdndPosition122 position =
      plat::parse_xdnd_position122(
          xdnd_msg(plat::kXdndPosition122, 42, 0,
                   static_cast<long>(packed), 777, 200),
          fake_atom_name);
  check(position.error.empty() &&
            position.root_x == 640 &&
            position.root_y == 480 &&
            position.timestamp == 777 &&
            position.action == plat::kXdndActionCopy122,
        "xdnd position parse");

  plat::XdndLeave122 leave = plat::parse_xdnd_leave122(
      xdnd_msg(plat::kXdndLeave122, 42, 0, 0, 0, 0));
  check(leave.error.empty() && leave.source_window == 42,
        "xdnd leave parse");
  plat::XdndDrop122 drop = plat::parse_xdnd_drop122(
      xdnd_msg(plat::kXdndDrop122, 42, 0, 888, 0, 0));
  check(drop.error.empty() && drop.timestamp == 888,
        "xdnd drop parse timestamp");

  plat::XdndAtomIds122 atoms;
  atoms.status = 300;
  atoms.finished = 301;
  atoms.action_copy = 200;
  plat::XdndStatusReply122 status;
  status.accept = true;
  status.want_updates = true;
  const std::array<long, 5> status_data =
      status.data_for(99, atoms);
  check(status_data[0] == 99 && status_data[1] == 3 &&
            status_data[2] == 0 && status_data[4] == 200,
        "xdnd status reply bits");
  status.accept = false;
  check(status.data_for(99, atoms)[1] == 2 &&
            status.data_for(99, atoms)[4] == 0,
        "xdnd status reject bits");
  plat::XdndFinishedReply122 finished;
  finished.success = true;
  const std::array<long, 5> finished_data =
      finished.data_for(99, atoms);
  check(finished_data[0] == 99 && finished_data[1] == 1 &&
            finished_data[2] == 200,
        "xdnd finished reply bits");
  finished.success = false;
  check(finished.data_for(99, atoms)[1] == 0 &&
            finished.data_for(99, atoms)[2] == 0,
        "xdnd finished failure bits");
}

plat::XdndEnter122 xdnd_enter_ok(bool uri_list) {
  plat::XdndEnter122 enter;
  enter.source_window = 42;
  enter.version = 5;
  enter.effective_version = 5;
  enter.uri_list_offered = uri_list;
  if (uri_list) enter.types.push_back(plat::kUriListType122);
  return enter;
}
plat::XdndPosition122 xdnd_position_ok(
    const std::string& action) {
  plat::XdndPosition122 position;
  position.source_window = 42;
  position.root_x = 640;
  position.root_y = 480;
  position.timestamp = 777;
  position.action = action;
  return position;
}

void test_xdnd_session() {
  plat::XdndSession122 session;
  check(contains(session.on_position(
                     xdnd_position_ok(plat::kXdndActionCopy122)),
                 "PositionWithoutEnterRefused"),
        "xdnd position without enter refused");
  check(session.on_enter(xdnd_enter_ok(true)).empty() &&
            session.active() && session.enters() == 1,
        "xdnd session enter");
  check(contains(session.on_enter(xdnd_enter_ok(true)),
                 "EnterWhileActiveRefused") &&
            session.enters() == 1,
        "xdnd enter while active refused unchanged");

  plat::XdndPosition122 wrong_source =
      xdnd_position_ok(plat::kXdndActionCopy122);
  wrong_source.source_window = 43;
  check(contains(session.on_position(wrong_source),
                 "SourceMismatchRefused") &&
            session.positions() == 0,
        "xdnd position source mismatch refused");

  check(session
            .on_position(
                xdnd_position_ok(plat::kXdndActionCopy122))
            .empty(),
        "xdnd session position copy");
  check(session.status_reply(true).accept &&
            !session.status_reply(false).accept &&
            session.status_reply(true).want_updates,
        "xdnd status zone verdict folds in");
  check(session
            .on_position(
                xdnd_position_ok(plat::kXdndActionMove122))
            .empty() &&
            !session.status_reply(true).accept,
        "xdnd move action answered reject");
  check(session
            .on_position(
                xdnd_position_ok(plat::kXdndActionCopy122))
            .empty(),
        "xdnd session position copy again");

  plat::XdndDrop122 drop;
  drop.source_window = 42;
  drop.timestamp = 888;
  check(session.on_drop(drop).empty() &&
            session.state() ==
                plat::XdndSession122::State::
                    AwaitingSelection &&
            session.drop_timestamp() == 888,
        "xdnd session drop awaiting selection");

  plat::XdndSelection122 selection;
  selection.target_type = plat::kUriListType122;
  selection.chunks = {"file:///tmp/hero.glb\r\n"};
  plat::ParsedDrop122 parsed = session.on_selection(selection);
  check(parsed.ok() && parsed.paths.size() == 1 &&
            !session.active() && session.finished_ok() == 1,
        "xdnd session selection terminal ok");
  parsed = session.on_selection(selection);
  check(contains(parsed.error,
                 "SelectionWithoutDropRefused"),
        "xdnd selection without drop refused");

  // Leave path and no-uri-list drop refusal.
  check(session.on_enter(xdnd_enter_ok(false)).empty(),
        "xdnd enter without uri-list recorded");
  check(!session.status_reply(true).accept,
        "xdnd no uri-list status reject");
  check(contains(session.on_drop(drop),
                 "NoUriListTypeRefused") &&
            session.active(),
        "xdnd drop without uri-list refused state kept");
  plat::XdndLeave122 leave;
  leave.source_window = 43;
  check(contains(session.on_leave(leave),
                 "SourceMismatchRefused") &&
            session.active(),
        "xdnd leave source mismatch refused");
  leave.source_window = 42;
  check(session.on_leave(leave).empty() &&
            !session.active() && session.leaves() == 1,
        "xdnd session leave resets");
  check(contains(session.on_leave(leave),
                 "LeaveWithoutEnterRefused"),
        "xdnd leave without enter refused");

  // Selection refusals are terminal and counted.
  check(session.on_enter(xdnd_enter_ok(true)).empty() &&
            session.on_drop(drop).empty(),
        "xdnd re-enter and drop");
  plat::XdndSelection122 refused;
  refused.conversion_refused = true;
  refused.target_type = plat::kUriListType122;
  parsed = session.on_selection(refused);
  check(contains(parsed.error,
                 "SelectionRefusedBySourceRefused") &&
            !session.active() &&
            session.finished_refused() == 1,
        "xdnd conversion refused terminal");

  check(session.on_enter(xdnd_enter_ok(true)).empty() &&
            session.on_drop(drop).empty(),
        "xdnd re-enter and drop again");
  plat::XdndSelection122 wrong_type;
  wrong_type.target_type = "image/png";
  wrong_type.chunks = {"x"};
  parsed = session.on_selection(wrong_type);
  check(contains(parsed.error,
                 "SelectionTypeMismatchRefused"),
        "xdnd selection type mismatch refused");

  check(session.on_enter(xdnd_enter_ok(true)).empty() &&
            session.on_drop(drop).empty(),
        "xdnd re-enter for INCR");
  plat::XdndSelection122 incr;
  incr.target_type = plat::kUriListType122;
  incr.incremental = true;
  incr.terminated = true;
  incr.chunks = {"file:///tmp/he", "ro.glb\r\n",
                 "file:///tmp/b.png\r\n"};
  parsed = session.on_selection(incr);
  check(parsed.ok() && parsed.paths.size() == 2,
        "xdnd INCR chunks assembled");

  check(session.on_enter(xdnd_enter_ok(true)).empty() &&
            session.on_drop(drop).empty(),
        "xdnd re-enter for unterminated INCR");
  incr.terminated = false;
  parsed = session.on_selection(incr);
  check(contains(
            parsed.error,
            "IncompleteIncrementalSelectionRefused") &&
            !session.active(),
        "xdnd unterminated INCR refused terminal");
}

void test_adapter_cocoa() {
  ed::PlatformDragAdapter122 adapter;
  adapter.content_dest = "assets/imported";
  dd::Hover121 hover;
  const std::vector<dd::ZoneRect121> zones = zones122();
  DropRecorder recorder;

  // Entered over the Content Browser (x=100,
  // engine y=100 after the flip): accept, kinds
  // derived from extensions.
  ed::DispatchResult122 result = adapter.cocoa_entered(
      cocoa_msg(plat::CocoaPhase122::Entered,
                {file_item("file:///tmp/hero.glb"),
                 file_item("file:///tmp/theme.aicl")}),
      &hover, zones);
  check(result.ok() && result.accepted &&
            hover.hovering() &&
            hover.state == dd::HoverState121::HoverAccept &&
            hover.zone == dd::Zone121::ContentBrowser &&
            hover.file_count == 2 &&
            hover.kinds.size() == 2 &&
            hover.kinds[0] == dd::FileKind121::Model &&
            hover.kinds[1] == dd::FileKind121::Script,
        "adapter cocoa entered accept kinds");

  // Updated into the Viewport, then drop there:
  // destination is the project root.
  plat::CocoaDragMessage122 updated = cocoa_msg(
      plat::CocoaPhase122::Updated,
      {file_item("file:///tmp/hero.glb"),
       file_item("file:///tmp/theme.aicl")});
  updated.location_x = 800.0;
  result = adapter.cocoa_updated(updated, &hover, zones);
  check(result.ok() && result.accepted &&
            hover.zone == dd::Zone121::Viewport,
        "adapter cocoa updated viewport");
  plat::CocoaDragMessage122 drop = cocoa_msg(
      plat::CocoaPhase122::PerformDrop,
      {file_item("file:///tmp/hero.glb"),
       file_item("file:///tmp/theme.aicl")});
  drop.location_x = 800.0;
  result = adapter.cocoa_drop(drop, &hover, zones,
                              recorder.fn());
  check(result.ok() && result.accepted &&
            result.dispatched == 2 &&
            recorder.calls.size() == 1 &&
            recorder.calls[0].size() == 2 &&
            recorder.dests[0].empty() && !hover.hovering() &&
            hover.drops_accepted == 1 &&
            adapter.drops_dispatched() == 1,
        "adapter cocoa drop viewport root dest");

  // Drop over the Content Browser uses the
  // host-set content folder.
  result = adapter.cocoa_entered(
      cocoa_msg(plat::CocoaPhase122::Entered,
                {file_item("file:///tmp/tex.png")}),
      &hover, zones);
  check(result.accepted, "adapter cocoa re-entered");
  result = adapter.cocoa_drop(
      cocoa_msg(plat::CocoaPhase122::PerformDrop,
                {file_item("file:///tmp/tex.png")}),
      &hover, zones, recorder.fn());
  check(result.accepted && recorder.dests.size() == 2 &&
            recorder.dests[1] == "assets/imported",
        "adapter cocoa drop content dest");

  // Entered over the Outliner strip: hover
  // reject, operation answer None.
  plat::CocoaDragMessage122 outliner = cocoa_msg(
      plat::CocoaPhase122::Entered,
      {file_item("file:///tmp/hero.glb")});
  outliner.location_y = -20.0;  // engine y = 740
  result = adapter.cocoa_entered(outliner, &hover, zones);
  check(result.ok() && !result.accepted &&
            hover.state == dd::HoverState121::HoverReject &&
            hover.zone == dd::Zone121::Outliner,
        "adapter cocoa outliner reject");
  result = adapter.cocoa_exited(&hover);
  check(result.ok() && !hover.hovering() &&
            hover.leaves == 1 && hover.cancelled == 1,
        "adapter cocoa exited leave counters");

  // All-unknown kinds hover as reject even over
  // the Content Browser (121 verdict).
  result = adapter.cocoa_entered(
      cocoa_msg(plat::CocoaPhase122::Entered,
                {file_item("file:///tmp/mystery.xyz")}),
      &hover, zones);
  check(result.ok() && !result.accepted &&
            hover.state == dd::HoverState121::HoverReject,
        "adapter cocoa all-unknown reject");
  result = adapter.cocoa_drop(
      cocoa_msg(plat::CocoaPhase122::PerformDrop,
                {file_item("file:///tmp/mystery.xyz")}),
      &hover, zones, recorder.fn());
  check(!result.accepted &&
            contains(result.error,
                     "DropOutsideImportZoneRefused") &&
            recorder.calls.size() == 2 &&
            hover.drops_rejected == 1,
        "adapter cocoa unknown drop refused undispatched");

  // Wrong phase and malformed messages refuse
  // with the hover untouched.
  const dd::Hover121 before = hover;
  result = adapter.cocoa_entered(
      cocoa_msg(plat::CocoaPhase122::Updated,
                {file_item("file:///tmp/hero.glb")}),
      &hover, zones);
  check(contains(result.error, "WrongCocoaPhaseRefused") &&
            hover == before,
        "adapter cocoa wrong phase refused unchanged");
  plat::CocoaDragMessage122 malformed = cocoa_msg(
      plat::CocoaPhase122::Entered,
      {file_item("file:///tmp/hero.glb")});
  malformed.source_operation_mask = plat::kCocoaOpMove122;
  result = adapter.cocoa_entered(malformed, &hover, zones);
  check(contains(result.error,
                 "OperationNotOfferedRefused") &&
            hover == before,
        "adapter cocoa malformed enter unchanged");

  // Malformed terminal drop while hovering ends
  // the drag as a rejected drop.
  result = adapter.cocoa_entered(
      cocoa_msg(plat::CocoaPhase122::Entered,
                {file_item("file:///tmp/hero.glb")}),
      &hover, zones);
  check(result.accepted && hover.hovering(),
        "adapter cocoa entered before malformed drop");
  plat::CocoaDragMessage122 bad_drop = cocoa_msg(
      plat::CocoaPhase122::PerformDrop,
      {file_item("https://example.com/x")});
  result = adapter.cocoa_drop(bad_drop, &hover, zones,
                              recorder.fn());
  check(!result.accepted &&
            contains(result.error, "NonFileUrlRefused") &&
            !hover.hovering() &&
            hover.drops_rejected == 2 &&
            recorder.calls.size() == 2,
        "adapter malformed terminal drop ends rejected");
  check(adapter.malformed_refused() >= 3 &&
            adapter.drops_refused() >= 2,
        "adapter counters explicit");
  check(contains(adapter.describe122(),
                 "real_os_drag_drop=NOT_VERIFIED") &&
            contains(adapter.describe122(), "panels=68"),
        "adapter describe caliber");
}

void test_adapter_win32_xdnd() {
  ed::PlatformDragAdapter122 adapter;
  adapter.content_dest = "assets/imported";
  dd::Hover121 hover;
  const std::vector<dd::ZoneRect121> zones = zones122();
  DropRecorder recorder;

  // Win32 drop-only: synthesized enter at the
  // drop point over the Viewport.
  plat::Win32DropMessage122 message;
  message.has_hdrop = true;
  message.reported_count = 1;
  message.entries.push_back(
      win_entry(0, "C:\\assets\\hero.glb"));
  message.has_point = true;
  message.point_x = 800;
  message.point_y = 300;
  ed::DispatchResult122 result =
      adapter.win32_drop(message, &hover, zones,
                         recorder.fn());
  check(result.ok() && result.accepted &&
            result.dispatched == 1 &&
            adapter.synthesized_enters() == 1 &&
            hover.enters == 1 &&
            hover.drops_accepted == 1 &&
            recorder.dests[0].empty(),
        "adapter win32 synthesized enter dispatch");

  // Win32 drop outside every import zone.
  message.point_y = 740;  // Outliner strip
  result = adapter.win32_drop(message, &hover, zones,
                              recorder.fn());
  check(!result.accepted &&
            contains(result.error,
                     "DropOutsideImportZoneRefused") &&
            recorder.calls.size() == 1 &&
            hover.drops_rejected == 1,
        "adapter win32 outside-zone refused");

  // Generic paths drop with a platform refusal.
  result = adapter.paths_drop({}, 100.0f, 100.0f,
                              "DragSource122:EmptyDropRefused"
                              ":files=0",
                              &hover, zones, recorder.fn());
  check(!result.accepted &&
            contains(result.error, "EmptyDropRefused") &&
            recorder.calls.size() == 1,
        "adapter paths platform refusal undispatched");

  // A per-entry refusal beside usable paths
  // dispatches the usable paths and still names
  // the refusal.
  result = adapter.paths_drop(
      {"/tmp/good.png"}, 800.0f, 300.0f,
      "DragSource122:EntryRefused:index=1:inner="
      "DragSource122:NonFileUrlRefused:scheme=https",
      &hover, zones, recorder.fn());
  check(result.accepted && result.dispatched == 1 &&
            contains(result.error, "NonFileUrlRefused") &&
            recorder.calls.size() == 2,
        "adapter paths partial refusal still dispatched");

  // Xdnd full flow: enter, position verdicts,
  // drop plus selection dispatch.
  result = adapter.xdnd_enter(xdnd_enter_ok(true));
  check(result.ok() && result.accepted &&
            adapter.xdnd_pending(),
        "adapter xdnd enter pending");
  plat::XdndStatusReply122 status;
  plat::XdndPosition122 position =
      xdnd_position_ok(plat::kXdndActionCopy122);
  position.root_x = 1100;  // window origin 1000,200
  position.root_y = 300;   // client (100,100) content
  result = adapter.xdnd_position(position, 1000, 200,
                                 zones, &status);
  check(result.ok() && result.accepted && status.accept &&
            result.zone == dd::Zone121::ContentBrowser &&
            adapter.xdnd_pending_accept(),
        "adapter xdnd position status accept");
  position.root_y = 940;  // client y 740 outliner
  result = adapter.xdnd_position(position, 1000, 200,
                                 zones, &status);
  check(result.ok() && !result.accepted &&
            !status.accept &&
            result.zone == dd::Zone121::Outliner,
        "adapter xdnd position outliner status reject");
  position.root_y = 300;
  result = adapter.xdnd_position(position, 1000, 200,
                                 zones, &status);
  check(result.accepted, "adapter xdnd position back");

  plat::XdndDrop122 drop;
  drop.source_window = 42;
  drop.timestamp = 888;
  plat::XdndSelection122 selection;
  selection.target_type = plat::kUriListType122;
  selection.chunks = {"file:///tmp/hero.glb\r\n"
                      "file:///tmp/song.wav\r\n"};
  result = adapter.xdnd_drop(drop, selection, 100.0f,
                             100.0f, &hover, zones,
                             recorder.fn());
  check(result.ok() && result.accepted &&
            result.dispatched == 2 &&
            recorder.calls.size() == 3 &&
            recorder.dests[2] == "assets/imported" &&
            !adapter.xdnd_pending(),
        "adapter xdnd drop dispatch content dest");

  // Xdnd malformed selection: finished false.
  result = adapter.xdnd_enter(xdnd_enter_ok(true));
  check(result.accepted, "adapter xdnd re-enter");
  plat::XdndSelection122 bad_selection;
  bad_selection.conversion_refused = true;
  bad_selection.target_type = plat::kUriListType122;
  result = adapter.xdnd_drop(drop, bad_selection, 100.0f,
                             100.0f, &hover, zones,
                             recorder.fn());
  check(!result.accepted &&
            contains(result.error,
                     "SelectionRefusedBySourceRefused") &&
            recorder.calls.size() == 3,
        "adapter xdnd malformed selection finished false");

  // Xdnd leave clears pending.
  result = adapter.xdnd_enter(xdnd_enter_ok(true));
  plat::XdndLeave122 leave;
  leave.source_window = 42;
  result = adapter.xdnd_leave(leave);
  check(result.ok() && !adapter.xdnd_pending(),
        "adapter xdnd leave clears pending");

  check(ed::kind_for_path122("/tmp/x.aicl") ==
                dd::FileKind121::Script &&
            ed::kind_for_path122("/tmp/x.aijs") ==
                dd::FileKind121::Script &&
            ed::kind_for_path122("/tmp/x.wmfproj") ==
                dd::FileKind121::Pack &&
            ed::kind_for_path122("/tmp/x.unknown") ==
                dd::FileKind121::Unknown,
        "adapter kind derivation aicl aijs identical");
}

void test_window_event_and_cocoa_inject() {
  wf::WindowEvent event;
  check(event.drop_paths.empty() &&
            event.drop_file_count == 0 &&
            event.drop_error.empty(),
        "window event drag defaults");
  check(wf::WindowEventType::DragEntered !=
                wf::WindowEventType::FilesDropped &&
            static_cast<int>(
                wf::WindowEventType::FilesDropped) >
                static_cast<int>(
                    wf::WindowEventType::DisplayChanged),
        "window event drag types appended");

  wf::editor::cocoa89::CocoaEditorWindowAdapter adapter;
  check(!adapter.inject_drag122(
                 wf::WindowEventType::DragEntered,
                 {"/tmp/hero.glb"}, 1, 100.0f, 620.0f, "")
             .empty(),
        "cocoa inject drag before open refused");
  check(adapter.open("drag122", 1280, 720),
        "cocoa adapter open");
  check(adapter
            .inject_drag122(wf::WindowEventType::DragEntered,
                            {"/tmp/hero.glb"}, 1, 100.0f,
                            620.0f, "")
            .empty(),
        "cocoa inject drag entered");
  const std::vector<wf::WindowEvent> events =
      adapter.drain_window_events();
  check(events.size() == 1 &&
            events[0].type ==
                wf::WindowEventType::DragEntered &&
            events[0].mouse_x == 100.0f &&
            events[0].mouse_y == 100.0f &&
            events[0].drop_paths.size() == 1 &&
            events[0].drop_file_count == 1,
        "cocoa inject drag flipped and queued");
}

}  // namespace

int main() {
  test_shared_decoding();
  test_win32_parse();
  test_win32_mock_extraction();
  test_cocoa_parse();
  test_uri_list();
  test_xdnd_parse();
  test_xdnd_session();
  test_adapter_cocoa();
  test_adapter_win32_xdnd();
  test_window_event_and_cocoa_inject();
  std::printf("editor122 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
