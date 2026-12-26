#pragma once

// Shuttleforge editor step 13 (sixty-third cut,
// 2026-12-26): network panel, data layer.
// A session state machine (offline / host /
// connecting / client) with named transition
// refusals, replication entries (entity, property,
// field type, frequency, reliability) with duplicate
// and illegal-value refusals, and a bandwidth budget
// estimate with an over-limit report. Edits are
// transactional: a refused edit leaves the panel
// untouched, and session config is locked while a
// session is active.
//
// Adaptation, not a rewrite, and no impersonation:
// the real transport lives elsewhere --
// wf::net::udp::UdpSession in net/udp_transport.h
// (Idle/Handshaking/Listening/Connected session over
// real sockets) and wf::net replication in
// net/replication.h (FieldType, delta snapshots,
// reliable channel). This panel opens no socket,
// sends nothing and attaches to no session; its
// state machine is the editor-side authoring model
// of offline/host/client/connecting, field types map
// one-to-one onto wf::net::FieldType, and reliability
// names mirror the udp Channel kinds (Reliable /
// Snapshot / Unreliable) without claiming delivery.
// Header-only; real-window panel rendering and real
// networking NOT_VERIFIED. transport_attached=false
// is written in plain fields, never implied.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/net/replication.h"

namespace wf::editor::network63 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealNetworkingVerified = false;
inline constexpr std::size_t kMaxEntries = 4096;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxAddressLength = 255;
inline constexpr std::uint32_t kMaxPlayers = 64;
inline constexpr float kMaxFrequencyHz = 120.0f;
// Per-update wire overhead assumed by the estimate:
// entity id + property id + framing, bytes. Stated
// here so the estimate is auditable, not magic.
inline constexpr std::uint32_t kUpdateOverheadBytes = 16;
// Reliable entries are budgeted with headroom for
// retransmits: estimated cost x this factor.
inline constexpr double kReliableHeadroom = 1.25;

enum class SessionState {
  Offline,
  Host,        // hosting, accepting clients
  Connecting,  // client handshake in flight (model)
  Client,      // connected as client (model)
};

inline const char* session_state_name(SessionState state) {
  switch (state) {
    case SessionState::Offline: return "offline";
    case SessionState::Host: return "host";
    case SessionState::Connecting: return "connecting";
    case SessionState::Client: return "client";
  }
  return "?";
}

// The only legal edges. Everything else (offline ->
// client skipping connecting, host -> client,
// client -> host, self-transitions, ...) is refused
// by name in transition_session.
inline bool transition_legal(SessionState from,
                             SessionState to) {
  switch (from) {
    case SessionState::Offline:
      return to == SessionState::Host ||
             to == SessionState::Connecting;
    case SessionState::Connecting:
      return to == SessionState::Client ||
             to == SessionState::Offline;
    case SessionState::Host:
    case SessionState::Client:
      return to == SessionState::Offline;
  }
  return false;
}

// Mirrors wf::net::FieldType one-to-one (see
// to_field_type); kept as an editor enum so panel
// validation does not depend on runtime registry
// state.
enum class FieldKind { F32, I32, Bool, Vec3, Quat };

inline const char* field_kind_name(FieldKind kind) {
  switch (kind) {
    case FieldKind::F32: return "f32";
    case FieldKind::I32: return "i32";
    case FieldKind::Bool: return "bool";
    case FieldKind::Vec3: return "vec3";
    case FieldKind::Quat: return "quat";
  }
  return "?";
}

inline wf::net::FieldType to_field_type(FieldKind kind) {
  switch (kind) {
    case FieldKind::F32: return wf::net::FieldType::F32;
    case FieldKind::I32: return wf::net::FieldType::I32;
    case FieldKind::Bool: return wf::net::FieldType::Bool;
    case FieldKind::Vec3: return wf::net::FieldType::Vec3;
    case FieldKind::Quat: return wf::net::FieldType::Quat;
  }
  return wf::net::FieldType::F32;
}

// Payload bytes per update, before overhead. Quat is
// budgeted at the full 16 bytes even though the
// runtime delta snapshot packs smallest-three; the
// estimate stays conservative and says so.
inline std::uint32_t payload_bytes(FieldKind kind) {
  switch (kind) {
    case FieldKind::F32: return 4;
    case FieldKind::I32: return 4;
    case FieldKind::Bool: return 1;
    case FieldKind::Vec3: return 12;
    case FieldKind::Quat: return 16;
  }
  return 4;
}

// Names mirror wf::net::udp Channel kinds; the panel
// records intent only, delivery is the transport's.
enum class Reliability {
  Unreliable,  // udp Channel::Unreliable
  Snapshot,    // udp Channel::Snapshot
  Reliable,    // udp Channel::Reliable
};

inline const char* reliability_name(Reliability reliability) {
  switch (reliability) {
    case Reliability::Unreliable: return "unreliable";
    case Reliability::Snapshot: return "snapshot";
    case Reliability::Reliable: return "reliable";
  }
  return "?";
}

struct SessionConfig {
  std::uint32_t port = 7777;
  std::uint32_t max_players = 8;  // host only
  // Client target; required to enter Connecting.
  std::string server_address;
  // Bandwidth budget for the estimate, bytes/second.
  std::uint64_t budget_bytes_per_sec = 65536;
  bool operator==(const SessionConfig& o) const {
    return port == o.port && max_players == o.max_players &&
           server_address == o.server_address &&
           budget_bytes_per_sec == o.budget_bytes_per_sec;
  }
};

struct ReplicationEntry {
  std::string entity_id;
  std::string property;
  FieldKind kind = FieldKind::Vec3;
  float frequency_hz = 20.0f;
  Reliability reliability = Reliability::Snapshot;
  bool operator==(const ReplicationEntry& o) const {
    return entity_id == o.entity_id &&
           property == o.property && kind == o.kind &&
           frequency_hz == o.frequency_hz &&
           reliability == o.reliability;
  }
};

struct NetworkPanel {
  SessionState state = SessionState::Offline;
  SessionConfig config;
  std::vector<ReplicationEntry> entries;
  // Plain caliber: no socket, no session attached.
  bool transport_attached = false;
  const ReplicationEntry* find_entry(
      const std::string& entity_id,
      const std::string& property) const {
    for (const ReplicationEntry& entry : entries)
      if (entry.entity_id == entity_id &&
          entry.property == property)
        return &entry;
    return nullptr;
  }
  bool operator==(const NetworkPanel& o) const {
    return state == o.state && config == o.config &&
           entries == o.entries &&
           transport_attached == o.transport_attached;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool valid_address(const std::string& address) {
  if (address.empty() ||
      address.size() > kMaxAddressLength)
    return false;
  for (char c : address) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '.' ||
                    c == '-' || c == ':' || c == '[' ||
                    c == ']';
    if (!ok) return false;
  }
  return true;
}
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
}  // namespace detail

inline std::string validate_config(const SessionConfig& config) {
  if (config.port == 0 || config.port > 65535)
    return "NetPortOutOfRange:port=" +
           std::to_string(config.port) + ":range=1..65535";
  if (config.max_players == 0 ||
      config.max_players > kMaxPlayers)
    return "NetMaxPlayersOutOfRange:max_players=" +
           std::to_string(config.max_players) +
           ":range=1.." + std::to_string(kMaxPlayers);
  if (!config.server_address.empty() &&
      !detail::valid_address(config.server_address))
    return "NetServerAddressInvalid:server_address=" +
           config.server_address;
  if (config.budget_bytes_per_sec == 0)
    return "NetBudgetInvalid:budget_bytes_per_sec=0";
  return "";
}

inline std::string validate_entry(
    const ReplicationEntry& entry) {
  if (!detail::valid_id(entry.entity_id))
    return "NetEntryEntityIdInvalid:entity_id=" +
           entry.entity_id;
  const std::string where = "entity_id=" + entry.entity_id;
  if (!detail::valid_id(entry.property))
    return "NetEntryPropertyInvalid:" + where +
           ":property=" + entry.property;
  if (!std::isfinite(entry.frequency_hz) ||
      entry.frequency_hz <= 0.0f ||
      entry.frequency_hz > kMaxFrequencyHz)
    return "NetEntryFrequencyOutOfRange:" + where +
           ":property=" + entry.property +
           ":frequency_hz=" +
           detail::fmt(entry.frequency_hz) +
           ":range=0.." + detail::fmt(kMaxFrequencyHz) +
           ":exclusive_low=true";
  // Reliable delivery at snapshot rates is a design
  // smell the panel refuses instead of budgeting
  // around: reliable entries cap at 10 Hz.
  if (entry.reliability == Reliability::Reliable &&
      entry.frequency_hz > 10.0f)
    return "NetEntryReliableFrequencyTooHigh:" + where +
           ":property=" + entry.property +
           ":frequency_hz=" +
           detail::fmt(entry.frequency_hz) + ":max=10";
  return "";
}

// Whole-panel validation: config, entry cap, every
// entry, duplicate (entity, property) pairs, and the
// state/config consistency a live session would need
// (connecting/client require a server address).
inline std::string validate_panel(const NetworkPanel& panel) {
  const std::string config_err = validate_config(panel.config);
  if (!config_err.empty()) return config_err;
  if (panel.transport_attached)
    return "NetTransportAttachedInDataLayer:"
           "transport_attached=true:real_networking="
           "NOT_VERIFIED";
  if ((panel.state == SessionState::Connecting ||
       panel.state == SessionState::Client) &&
      panel.config.server_address.empty())
    return std::string("NetServerAddressMissing:state=") +
           session_state_name(panel.state);
  if (panel.entries.size() > kMaxEntries)
    return "NetEntryCountInvalid:count=" +
           std::to_string(panel.entries.size()) + ":max=" +
           std::to_string(kMaxEntries);
  for (std::size_t i = 0; i < panel.entries.size(); ++i) {
    const ReplicationEntry& entry = panel.entries[i];
    const std::string err = validate_entry(entry);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.entries.size(); ++j)
      if (panel.entries[j].entity_id == entry.entity_id &&
          panel.entries[j].property == entry.property)
        return "NetEntryDuplicate:entity_id=" +
               entry.entity_id +
               ":property=" + entry.property;
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
// Config edits are refused while a session is active
// so the model never diverges from a running host /
// client description.
inline std::string set_config(NetworkPanel* panel,
                              const SessionConfig& config) {
  if (panel->state != SessionState::Offline)
    return std::string("NetConfigLockedWhileActive:state=") +
           session_state_name(panel->state);
  NetworkPanel next = *panel;
  next.config = config;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_entry(NetworkPanel* panel,
                             const ReplicationEntry& entry) {
  NetworkPanel next = *panel;
  next.entries.push_back(entry);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_entry(
    NetworkPanel* panel, const ReplicationEntry& entry) {
  NetworkPanel next = *panel;
  bool found = false;
  for (ReplicationEntry& current : next.entries)
    if (current.entity_id == entry.entity_id &&
        current.property == entry.property) {
      current = entry;
      found = true;
    }
  if (!found)
    return "NetEntryUnknown:entity_id=" + entry.entity_id +
           ":property=" + entry.property;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_entry(NetworkPanel* panel,
                                const std::string& entity_id,
                                const std::string& property) {
  if (panel->find_entry(entity_id, property) == nullptr)
    return "NetEntryUnknown:entity_id=" + entity_id +
           ":property=" + property;
  NetworkPanel next = *panel;
  std::vector<ReplicationEntry> kept;
  for (const ReplicationEntry& entry : next.entries)
    if (!(entry.entity_id == entity_id &&
          entry.property == property))
      kept.push_back(entry);
  next.entries = kept;
  *panel = next;
  return "";
}

// State machine step, data only: validates the edge
// and the config the target state needs, then moves
// the model. No socket is opened on any edge.
inline std::string transition_session(NetworkPanel* panel,
                                      SessionState to) {
  const SessionState from = panel->state;
  if (!transition_legal(from, to))
    return std::string("NetSessionTransitionInvalid:from=") +
           session_state_name(from) +
           ":to=" + session_state_name(to);
  NetworkPanel next = *panel;
  next.state = to;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct EntryCost {
  std::string entity_id;
  std::string property;
  double bytes_per_sec = 0.0;
};

struct BandwidthReport {
  std::string error;
  double total_bytes_per_sec = 0.0;
  std::uint64_t budget_bytes_per_sec = 0;
  bool over_budget = false;
  double over_by_bytes_per_sec = 0.0;
  // Per-entry costs, most expensive first, so an
  // over-limit report names what to cut.
  std::vector<EntryCost> costs;
  bool ok() const { return error.empty(); }
};

// Estimate only: (payload + overhead) * frequency,
// reliable entries scaled by the retransmit headroom.
// Over-budget is reported, not refused -- the panel
// author decides what to cut.
inline BandwidthReport estimate_bandwidth(
    const NetworkPanel& panel) {
  BandwidthReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.budget_bytes_per_sec =
      panel.config.budget_bytes_per_sec;
  for (const ReplicationEntry& entry : panel.entries) {
    double cost =
        static_cast<double>(payload_bytes(entry.kind) +
                            kUpdateOverheadBytes) *
        static_cast<double>(entry.frequency_hz);
    if (entry.reliability == Reliability::Reliable)
      cost *= kReliableHeadroom;
    report.costs.push_back(
        {entry.entity_id, entry.property, cost});
    report.total_bytes_per_sec += cost;
  }
  std::sort(report.costs.begin(), report.costs.end(),
            [](const EntryCost& a, const EntryCost& b) {
              if (a.bytes_per_sec != b.bytes_per_sec)
                return a.bytes_per_sec > b.bytes_per_sec;
              if (a.entity_id != b.entity_id)
                return a.entity_id < b.entity_id;
              return a.property < b.property;
            });
  if (report.total_bytes_per_sec >
      static_cast<double>(report.budget_bytes_per_sec)) {
    report.over_budget = true;
    report.over_by_bytes_per_sec =
        report.total_bytes_per_sec -
        static_cast<double>(report.budget_bytes_per_sec);
  }
  return report;
}

// Opening a real transport is outside the data layer
// and is refused by name; the UDP session lives in
// net/udp_transport.h and is not driven from here.
inline std::string open_transport(const NetworkPanel& panel) {
  return std::string("NetTransportExecutionRefused:state=") +
         session_state_name(panel.state) +
         ":transport_attached=false"
         ":real_networking=NOT_VERIFIED";
}

inline std::string describe_panel(const NetworkPanel& panel) {
  const BandwidthReport report = estimate_bandwidth(panel);
  return std::string("NetworkPanel state=") +
         session_state_name(panel.state) +
         " port=" + std::to_string(panel.config.port) +
         " max_players=" +
         std::to_string(panel.config.max_players) +
         " entries=" + std::to_string(panel.entries.size()) +
         " estimated_bytes_per_sec=" +
         std::to_string(static_cast<std::uint64_t>(
             report.total_bytes_per_sec)) +
         " budget_bytes_per_sec=" +
         std::to_string(panel.config.budget_bytes_per_sec) +
         " over_budget=" +
         (report.over_budget ? "true" : "false") +
         " transport_attached=false"
         " real_window=NOT_VERIFIED"
         " real_networking=NOT_VERIFIED";
}

}  // namespace wf::editor::network63
