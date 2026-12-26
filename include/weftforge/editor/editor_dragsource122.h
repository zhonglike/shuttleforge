#pragma once

// Shuttleforge editor, 122nd cut B group
// (2026-12-27): platform drag-source adapter.
// The 121st cut mounted the drag-drop import
// layer in EditorApp (hover state machine, drop
// queue, drop_files121 OS-path entry) with no
// platform drag source wired; this cut wires
// the three platform sources modelled in
// platform/dragsource122.h into that layer:
//
//   1. Cocoa NSDragging is the only source with
//      a real hover phase carrying file URLs, so
//      draggingEntered / Updated / Exited map
//      directly onto hover_enter121 /
//      hover_over121 / hover_leave121 with the
//      count and extension-derived kinds the
//      pasteboard reported (an all-unknown drag
//      hovers as reject, the 121 verdict), and
//      performDragOperation terminates through
//      hover_drop121 into the drop entry.
//   2. Win32 WM_DROPFILES is drop-only (legacy
//      DragAcceptFiles; OLE IDropTarget hover is
//      not implemented), so the adapter
//      synthesizes the hover enter at the drop
//      point with the parsed count and kinds,
//      then terminates through the same
//      hover_drop121 path. A drop that lands
//      outside an import zone is the 121 named
//      terminal refusal and nothing is
//      dispatched to the import queue.
//   3. X11 Xdnd knows neither count nor kinds
//      until the selection is read at drop time,
//      so Enter/Position only track a pending
//      zone verdict for the XdndStatus reply
//      (no hover overlay during an Xdnd drag --
//      a named gap, not a faked one-file hover),
//      and the drop synthesizes the enter with
//      the real parsed count and kinds before
//      terminating. The XdndFinished success the
//      host answers is the dispatch verdict, so
//      a zone-rejected or malformed drop finishes
//      false, never a silent success.
//   4. Destination folder follows the 121 zone
//      contract: Content Browser drops go to
//      the host-set content folder, Viewport
//      drops to the project root. EditorApp has
//      no current-folder state yet, so it leaves
//      the content folder at the root until that
//      state exists (named gap).
//
// The drop entry is a callback with the
// drop_files121 shape (OS paths + destination
// folder -> first named refusal or ""), so the
// adapter is testable headlessly and EditorApp
// binds it to EditorApp::drop_files121, which
// stats, classifies, queues, drains and toasts
// exactly as the 121 cut defined. Malformed
// platform messages refuse by name with the
// hover state untouched, except a malformed
// terminal drop, which ends the drag counted
// as a rejected drop (the OS drag is over; the
// 121 machine has no malformed-terminal entry,
// so the adapter mirrors its terminal-rejection
// field updates exactly).
//
// Registration verdict unchanged from 121:
// behaviour plus overlay, not a panel; the app
// registry stays at 68 and no View / dock /
// settings / i18n / palette surface ripples (no
// new authored copy in this cut).
//
// Honest gaps: real Win32 / Cocoa / X11 drag-
// and-drop on a real window NOT_VERIFIED (mock
// HDROP, fabricated pasteboard and ClientMessage
// models, X11 segment compiled against real
// Xlib headers with no X server run, Win32
// segment not compiled by MSVC/mingw here,
// Cocoa segment not compiled by Xcode); real
// import and GPU upload stay NOT_VERIFIED from
// 121. A3 is not authorised
// (a3_online_authorized=false); no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path (through
// editor_dragdrop121.h); only .cpp files and
// tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <cstddef>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/editor/editor_dragdrop121.h"
#include "weftforge/platform/dragsource122.h"

namespace wf::editor::dragsource122 {

namespace plat = ::wf::dragsource122;
namespace dd = dragdrop121;

// The platform caps mirror the 121 caps; if
// either layer moves, this fails to compile
// instead of the layers drifting apart.
static_assert(plat::kMaxDropFiles122 ==
                  dd::kMaxDropFiles121,
              "drag file cap drifted from the 121 layer");
static_assert(plat::kMaxPathBytes122 ==
                  dd::kMaxPathBytes121,
              "drag path cap drifted from the 121 layer");

inline constexpr bool kRealOsDragDropVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr std::size_t kAppPanelCount122 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("DragSource122:") + name + ":" + ctx;
}
// End a hover as a rejected terminal drop,
// mirroring hover_drop121's field updates for
// the malformed-terminal case (see header note).
inline void end_hover_rejected122(dd::Hover121* hover) {
  hover->state = dd::HoverState121::Idle;
  hover->zone = dd::Zone121::None;
  hover->zone_rect = dd::ZoneRect121();
  hover->file_count = 0;
  hover->kinds.clear();
  ++hover->drops_rejected;
}
}  // namespace detail

// Extension-derived kind for hover verdicts;
// the 121 classification at drop time remains
// the authority (magic cross-check included).
inline dd::FileKind121 kind_for_path122(
    const std::string& path) {
  const dd::Format121* format =
      dd::format_for_extension121(dd::extension121(path));
  return format == nullptr ? dd::FileKind121::Unknown
                           : format->kind;
}

inline std::vector<dd::FileKind121> kinds_for_paths122(
    const std::vector<std::string>& paths) {
  std::vector<dd::FileKind121> kinds;
  kinds.reserve(paths.size());
  for (const std::string& path : paths)
    kinds.push_back(kind_for_path122(path));
  return kinds;
}

// The drop_files121 entry shape.
using DropFn122 = std::function<std::string(
    const std::vector<std::string>& paths,
    const std::string& dest_folder)>;

struct DispatchResult122 {
  std::string error;  // first named refusal, or ""
  std::vector<std::string> refusals;
  std::size_t dispatched = 0;
  dd::Zone121 zone = dd::Zone121::None;
  // The platform answer: NSDragOperationCopy /
  // performDragOperation YES / XdndStatus accept
  // / XdndFinished success, per call site.
  bool accepted = false;
  bool ok() const { return error.empty(); }
};

class PlatformDragAdapter122 {
 public:
  // Host-set Content Browser destination folder
  // (project-relative, "" = root). Viewport
  // drops always land at the root (121 contract).
  std::string content_dest;

  std::size_t synthesized_enters() const {
    return synthesized_enters_;
  }
  std::size_t drops_dispatched() const {
    return drops_dispatched_;
  }
  std::size_t drops_refused() const {
    return drops_refused_;
  }
  std::size_t malformed_refused() const {
    return malformed_refused_;
  }
  bool xdnd_pending() const { return xdnd_pending_; }
  bool xdnd_pending_accept() const {
    return xdnd_pending_accept_;
  }
  const plat::XdndSession122& xdnd_session() const {
    return xdnd_session_;
  }

  // ---- Cocoa NSDragging ---------------------------
  DispatchResult122 cocoa_entered(
      const plat::CocoaDragMessage122& message,
      dd::Hover121* hover,
      const std::vector<dd::ZoneRect121>& zones) {
    DispatchResult122 out;
    if (hover == nullptr) {
      out.error = detail::err("NullTarget",
                              "cocoa_entered");
      return out;
    }
    if (message.phase != plat::CocoaPhase122::Entered) {
      out.error = detail::err(
          "WrongCocoaPhaseRefused",
          "expected=entered:got=" +
              std::string(
                  plat::cocoa_phase_name122(message.phase)));
      ++malformed_refused_;
      return out;
    }
    const plat::ParsedDrop122 parsed =
        plat::parse_cocoa_drag122(message);
    if (!parsed.error.empty()) {
      out.error = parsed.error;
      out.refusals = parsed.refusals;
      ++malformed_refused_;
      return out;
    }
    out.refusals = parsed.refusals;
    out.error = dd::hover_enter121(
        hover, parsed.paths.size(),
        kinds_for_paths122(parsed.paths), zones, parsed.x,
        parsed.y);
    if (!out.error.empty()) {
      ++malformed_refused_;
      return out;
    }
    out.zone = hover->zone;
    out.accepted =
        hover->state == dd::HoverState121::HoverAccept;
    return out;
  }

  DispatchResult122 cocoa_updated(
      const plat::CocoaDragMessage122& message,
      dd::Hover121* hover,
      const std::vector<dd::ZoneRect121>& zones) {
    DispatchResult122 out;
    if (hover == nullptr) {
      out.error = detail::err("NullTarget",
                              "cocoa_updated");
      return out;
    }
    if (message.phase != plat::CocoaPhase122::Updated) {
      out.error = detail::err(
          "WrongCocoaPhaseRefused",
          "expected=updated:got=" +
              std::string(
                  plat::cocoa_phase_name122(message.phase)));
      ++malformed_refused_;
      return out;
    }
    const plat::ParsedDrop122 parsed =
        plat::parse_cocoa_drag122(message);
    if (!parsed.error.empty()) {
      out.error = parsed.error;
      out.refusals = parsed.refusals;
      ++malformed_refused_;
      return out;
    }
    out.refusals = parsed.refusals;
    out.error =
        dd::hover_over121(hover, zones, parsed.x, parsed.y);
    if (!out.error.empty()) {
      ++malformed_refused_;
      return out;
    }
    out.zone = hover->zone;
    out.accepted =
        hover->state == dd::HoverState121::HoverAccept;
    return out;
  }

  DispatchResult122 cocoa_exited(dd::Hover121* hover) {
    DispatchResult122 out;
    if (hover == nullptr) {
      out.error =
          detail::err("NullTarget", "cocoa_exited");
      return out;
    }
    out.error = dd::hover_leave121(hover);
    if (!out.error.empty()) ++malformed_refused_;
    return out;
  }

  DispatchResult122 cocoa_drop(
      const plat::CocoaDragMessage122& message,
      dd::Hover121* hover,
      const std::vector<dd::ZoneRect121>& zones,
      const DropFn122& drop_fn) {
    if (message.phase !=
        plat::CocoaPhase122::PerformDrop) {
      DispatchResult122 out;
      out.error = detail::err(
          "WrongCocoaPhaseRefused",
          "expected=perform_drop:got=" +
              std::string(
                  plat::cocoa_phase_name122(message.phase)));
      ++malformed_refused_;
      return out;
    }
    return terminal_dispatch122(
        plat::parse_cocoa_drag122(message), hover, zones,
        drop_fn);
  }

  // ---- Win32 WM_DROPFILES -------------------------
  // Drop-only: the hover enter is synthesized at
  // the drop point (see header note 2).
  DispatchResult122 win32_drop(
      const plat::Win32DropMessage122& message,
      dd::Hover121* hover,
      const std::vector<dd::ZoneRect121>& zones,
      const DropFn122& drop_fn) {
    return terminal_dispatch122(
        plat::parse_win32_drop122(message), hover, zones,
        drop_fn);
  }

  // ---- Generic parsed paths -----------------------
  // The WindowEvent FilesDropped path (backends
  // already parsed) and the headless injection
  // path share this terminal dispatch.
  DispatchResult122 paths_drop(
      const std::vector<std::string>& paths, float x,
      float y, const std::string& platform_error,
      dd::Hover121* hover,
      const std::vector<dd::ZoneRect121>& zones,
      const DropFn122& drop_fn) {
    plat::ParsedDrop122 parsed;
    // A platform refusal beside usable paths is a
    // per-entry refusal (the backend queues the
    // first refusal name with the accepted paths);
    // only a refusal with no paths is whole.
    if (paths.empty()) {
      parsed.error = platform_error;
    } else if (!platform_error.empty()) {
      parsed.refusals.push_back(platform_error);
    }
    parsed.paths = paths;
    parsed.x = x;
    parsed.y = y;
    parsed.has_position = true;
    parsed.source_count = paths.size();
    if (parsed.error.empty() && paths.empty()) {
      parsed.error =
          detail::err("EmptyDropRefused", "files=0");
    }
    if (parsed.error.empty() &&
        paths.size() > plat::kMaxDropFiles122) {
      parsed.error = detail::err(
          "DropTooLargeRefused",
          "files=" + std::to_string(paths.size()) +
              ":max=" +
              std::to_string(plat::kMaxDropFiles122));
      parsed.paths.clear();
    }
    return terminal_dispatch122(parsed, hover, zones,
                                drop_fn);
  }

  // Hover enter from already-parsed paths (the
  // Cocoa WindowEvent DragEntered path).
  DispatchResult122 paths_entered(
      const std::vector<std::string>& paths, float x,
      float y, dd::Hover121* hover,
      const std::vector<dd::ZoneRect121>& zones) {
    DispatchResult122 out;
    if (hover == nullptr) {
      out.error =
          detail::err("NullTarget", "paths_entered");
      return out;
    }
    out.error = dd::hover_enter121(
        hover, paths.size(), kinds_for_paths122(paths),
        zones, x, y);
    if (!out.error.empty()) {
      ++malformed_refused_;
      return out;
    }
    out.zone = hover->zone;
    out.accepted =
        hover->state == dd::HoverState121::HoverAccept;
    return out;
  }

  // ---- X11 Xdnd -----------------------------------
  DispatchResult122 xdnd_enter(
      const plat::XdndEnter122& enter) {
    DispatchResult122 out;
    out.error = xdnd_session_.on_enter(enter);
    if (!out.error.empty()) {
      ++malformed_refused_;
      return out;
    }
    xdnd_pending_ = true;
    xdnd_pending_accept_ = false;
    out.accepted = enter.uri_list_offered;
    if (!enter.uri_list_offered) {
      out.error = detail::err(
          "NoUriListTypeRefused",
          "enter_without_text_uri_list_offer");
    }
    return out;
  }

  // Position: root coordinates minus the window
  // origin give client coordinates; the status
  // verdict folds the zone verdict in. No hover
  // overlay is entered (header note 3).
  DispatchResult122 xdnd_position(
      const plat::XdndPosition122& position,
      std::int32_t window_origin_x,
      std::int32_t window_origin_y,
      const std::vector<dd::ZoneRect121>& zones,
      plat::XdndStatusReply122* status_out) {
    DispatchResult122 out;
    out.error = xdnd_session_.on_position(position);
    if (!out.error.empty()) {
      ++malformed_refused_;
      if (status_out != nullptr)
        *status_out = xdnd_session_.status_reply(false);
      return out;
    }
    const float x = static_cast<float>(position.root_x -
                                       window_origin_x);
    const float y = static_cast<float>(position.root_y -
                                       window_origin_y);
    dd::Zone121 zone = dd::Zone121::None;
    const std::string zone_error =
        dd::zone_at121(zones, x, y, &zone);
    if (!zone_error.empty()) {
      out.error = zone_error;
      ++malformed_refused_;
      if (status_out != nullptr)
        *status_out = xdnd_session_.status_reply(false);
      return out;
    }
    out.zone = zone;
    const plat::XdndStatusReply122 status =
        xdnd_session_.status_reply(
            dd::zone_accepts121(zone));
    xdnd_pending_accept_ = status.accept;
    out.accepted = status.accept;
    if (status_out != nullptr) *status_out = status;
    return out;
  }

  DispatchResult122 xdnd_leave(
      const plat::XdndLeave122& leave) {
    DispatchResult122 out;
    out.error = xdnd_session_.on_leave(leave);
    if (!out.error.empty()) {
      ++malformed_refused_;
      return out;
    }
    xdnd_pending_ = false;
    xdnd_pending_accept_ = false;
    return out;
  }

  // Drop plus the selection the host converted:
  // session terminal, synthesized hover enter
  // with the real count/kinds, dispatch. The
  // result's accepted flag is the XdndFinished
  // success the host must answer.
  DispatchResult122 xdnd_drop(
      const plat::XdndDrop122& drop,
      const plat::XdndSelection122& selection,
      float client_x, float client_y, dd::Hover121* hover,
      const std::vector<dd::ZoneRect121>& zones,
      const DropFn122& drop_fn) {
    DispatchResult122 out;
    const std::string drop_error =
        xdnd_session_.on_drop(drop);
    xdnd_pending_ = false;
    xdnd_pending_accept_ = false;
    if (!drop_error.empty()) {
      out.error = drop_error;
      ++malformed_refused_;
      ++drops_refused_;
      if (hover != nullptr && hover->hovering())
        detail::end_hover_rejected122(hover);
      return out;
    }
    plat::ParsedDrop122 parsed =
        xdnd_session_.on_selection(selection);
    parsed.x = client_x;
    parsed.y = client_y;
    parsed.has_position = true;
    return terminal_dispatch122(parsed, hover, zones,
                                drop_fn);
  }

  std::string describe122() const {
    return "DragSource122 adapter"
           " synthesized_enters=" +
           std::to_string(synthesized_enters_) +
           " drops_dispatched=" +
           std::to_string(drops_dispatched_) +
           " drops_refused=" +
           std::to_string(drops_refused_) +
           " malformed_refused=" +
           std::to_string(malformed_refused_) +
           " xdnd_state=" +
           plat::XdndSession122::state_name(
               xdnd_session_.state()) +
           " registered=false panels=68" +
           " real_os_drag_drop=NOT_VERIFIED" +
           " a3_online_authorized=false";
  }

 private:
  DispatchResult122 terminal_dispatch122(
      const plat::ParsedDrop122& parsed,
      dd::Hover121* hover,
      const std::vector<dd::ZoneRect121>& zones,
      const DropFn122& drop_fn) {
    DispatchResult122 out;
    out.refusals = parsed.refusals;
    if (hover == nullptr) {
      out.error = detail::err("NullTarget",
                              "terminal_dispatch122");
      return out;
    }
    if (!drop_fn) {
      out.error = detail::err("NullDropEntryRefused",
                              "drop_fn_unbound");
      return out;
    }
    if (!parsed.error.empty()) {
      out.error = parsed.error;
      ++malformed_refused_;
      ++drops_refused_;
      if (hover->hovering())
        detail::end_hover_rejected122(hover);
      return out;
    }
    if (!parsed.has_position) {
      out.error = detail::err("MissingDropPointRefused",
                              "terminal_dispatch122");
      ++malformed_refused_;
      ++drops_refused_;
      if (hover->hovering())
        detail::end_hover_rejected122(hover);
      return out;
    }
    if (!hover->hovering()) {
      const std::string enter_error = dd::hover_enter121(
          hover, parsed.paths.size(),
          kinds_for_paths122(parsed.paths), zones,
          parsed.x, parsed.y);
      if (!enter_error.empty()) {
        out.error = enter_error;
        ++malformed_refused_;
        ++drops_refused_;
        return out;
      }
      ++synthesized_enters_;
    }
    const dd::HoverDrop121 terminal =
        dd::hover_drop121(hover, zones, parsed.x, parsed.y);
    out.zone = terminal.zone;
    if (!terminal.ok()) {
      out.error = terminal.error;
      ++drops_refused_;
      return out;
    }
    const std::string dest =
        terminal.zone == dd::Zone121::ContentBrowser
            ? content_dest
            : std::string();
    out.error = drop_fn(parsed.paths, dest);
    out.dispatched = parsed.paths.size();
    out.accepted = true;
    ++drops_dispatched_;
    if (out.error.empty())
      out.error = parsed.first_refusal();
    return out;
  }

  plat::XdndSession122 xdnd_session_;
  bool xdnd_pending_ = false;
  bool xdnd_pending_accept_ = false;
  std::size_t synthesized_enters_ = 0;
  std::size_t drops_dispatched_ = 0;
  std::size_t drops_refused_ = 0;
  std::size_t malformed_refused_ = 0;
};

}  // namespace wf::editor::dragsource122
