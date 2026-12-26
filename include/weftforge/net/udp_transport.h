#pragma once

// Shuttleforge net: UDP transport (2026-12-25, clean-room).
// Real POSIX UDP sockets wired to the replication core in
// replication.h: nonblocking datagram socket, MTU
// fragmentation/reassembly with CRC + incomplete-set
// timeout, token-bucket send-rate budget, a
// hello/challenge(cookie)/accept handshake (challenge is
// never larger than the hello, so a spoofed source cannot
// be amplified; the cookie is a keyed hash, NOT
// cryptography), heartbeat + timeout, reliable-ordered
// events over ReliableSender/Receiver, snapshot deltas
// over the unreliable path with ack/resync control on the
// reliable channel, RTT EWMA from piggybacked ack_seq,
// sequence-gap loss estimate, and named malformed-drop
// counters.
//
// Security boundary, stated plainly: NO encryption, NO
// NAT traversal, NO anti-cheat, NO authentication beyond
// the handshake cookie proving the peer can receive at
// its claimed address. This is a loopback/LAN development
// transport. Public-internet play is NOT_VERIFIED and
// must not be claimed. Sockets use connected-UDP send
// (connect()+send): unconnected sendto is policy-blocked
// with EPERM in the Muse VM (observed 2026-12-25, even on
// loopback), while connected send works; the server
// connects to the hello source and holds that as the
// single pending handshake until the cookie validates
// or the pending window times out (then it rebinds its
// listen socket: AF_UNSPEC disconnect was observed to
// break later receives in this environment).
// The server side holds ONE session;
// multi-client hosting is not implemented. POSIX is the
// tested path, loopback 127.0.0.1 only in tests. The
// Windows path uses Winsock2 (WSAStartup once, FIONBIO
// nonblocking, closesocket, WSA error codes); it was
// added 2026-12-26 after the Windows-host reverify crashed
// here (the old stub returned Unavailable and the test
// fixture dereferenced the error Result). Windows
// runtime behaviour is NOT_VERIFIED until a Windows-host
// re-run passes; do not claim it from the POSIX evidence.

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <map>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/net/replication.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#if defined(_MSC_VER)
#pragma comment(lib, "ws2_32.lib")
#endif
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace wf::net::udp {

// --- small utilities -----------------------------------
inline std::uint64_t splitmix64(std::uint64_t x) {
  x += 0x9e3779b97f4a7c15ull;
  x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
  x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
  return x ^ (x >> 31);
}
inline std::uint32_t crc32_ieee(const std::uint8_t* data, std::size_t n) {
  std::uint32_t crc = 0xffffffffu;
  for (std::size_t i = 0; i < n; ++i) {
    crc ^= data[i];
    for (int k = 0; k < 8; ++k)
      crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
  }
  return crc ^ 0xffffffffu;
}
inline std::uint64_t random_nonce() {
  static std::random_device rd;
  auto now = std::chrono::steady_clock::now().time_since_epoch().count();
  std::uint64_t seed = (static_cast<std::uint64_t>(rd()) << 32) ^ rd() ^
                       static_cast<std::uint64_t>(now);
#if !defined(_WIN32)
  seed ^= static_cast<std::uint64_t>(::getpid()) << 17;
#endif
  std::uint64_t v = splitmix64(seed);
  return v ? v : 1;
}
namespace detail {
inline void put_u16(std::vector<std::uint8_t>* out, std::uint16_t v) {
  out->push_back(static_cast<std::uint8_t>(v));
  out->push_back(static_cast<std::uint8_t>(v >> 8));
}
inline void put_u32(std::vector<std::uint8_t>* out, std::uint32_t v) {
  for (int i = 0; i < 4; ++i)
    out->push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}
inline void put_u64(std::vector<std::uint8_t>* out, std::uint64_t v) {
  for (int i = 0; i < 8; ++i)
    out->push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}
inline std::uint16_t get_u16(const std::uint8_t* p) {
  return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
}
inline std::uint32_t get_u32(const std::uint8_t* p) {
  std::uint32_t v = 0;
  for (int i = 0; i < 4; ++i) v |= static_cast<std::uint32_t>(p[i]) << (8 * i);
  return v;
}
inline std::uint64_t get_u64(const std::uint8_t* p) {
  std::uint64_t v = 0;
  for (int i = 0; i < 8; ++i) v |= static_cast<std::uint64_t>(p[i]) << (8 * i);
  return v;
}
}  // namespace detail

// --- address -------------------------------------------
struct UdpAddress {
  std::uint32_t ipv4_host = 0x7f000001u;  // 127.0.0.1
  std::uint16_t port = 0;
  static UdpAddress loopback(std::uint16_t p) { return {0x7f000001u, p}; }
  static UdpAddress any(std::uint16_t p) { return {0u, p}; }
  static Result<UdpAddress> parse(const std::string& dotted,
                                  std::uint16_t p) {
    std::uint32_t ip = 0;
    std::size_t start = 0;
    for (int part = 0; part < 4; ++part) {
      std::size_t dot = dotted.find('.', start);
      if (part < 3 && dot == std::string::npos)
        return make_error(ErrorCode::InvalidArgument,
                          "udp: BadAddress " + dotted);
      std::string tok = dotted.substr(
          start, part < 3 ? dot - start : std::string::npos);
      if (tok.empty() || tok.size() > 3)
        return make_error(ErrorCode::InvalidArgument,
                          "udp: BadAddress " + dotted);
      unsigned v = 0;
      for (char c : tok) {
        if (c < '0' || c > '9')
          return make_error(ErrorCode::InvalidArgument,
                            "udp: BadAddress " + dotted);
        v = v * 10 + static_cast<unsigned>(c - '0');
      }
      if (v > 255)
        return make_error(ErrorCode::InvalidArgument,
                          "udp: BadAddress " + dotted);
      ip = (ip << 8) | v;
      start = dot + 1;
    }
    return UdpAddress{ip, p};
  }
  std::string to_string() const {
    return std::to_string((ipv4_host >> 24) & 255) + "." +
           std::to_string((ipv4_host >> 16) & 255) + "." +
           std::to_string((ipv4_host >> 8) & 255) + "." +
           std::to_string(ipv4_host & 255) + ":" + std::to_string(port);
  }
  bool operator==(const UdpAddress& o) const {
    return ipv4_host == o.ipv4_host && port == o.port;
  }
  bool operator!=(const UdpAddress& o) const { return !(*this == o); }
};

// --- token bucket send-rate budget ---------------------
class TokenBucket {
 public:
  // rate 0 = unlimited.
  TokenBucket(std::uint64_t rate_bytes_per_sec, std::uint64_t burst_bytes)
      : rate_(rate_bytes_per_sec),
        burst_(burst_bytes ? burst_bytes : rate_bytes_per_sec),
        tokens_(static_cast<double>(burst_)) {}
  bool try_consume(std::uint64_t now_ms, std::size_t bytes) {
    if (rate_ == 0) return true;
    refill(now_ms);
    if (tokens_ < static_cast<double>(bytes)) return false;
    tokens_ -= static_cast<double>(bytes);
    return true;
  }
  double tokens(std::uint64_t now_ms) {
    refill(now_ms);
    return tokens_;
  }

 private:
  void refill(std::uint64_t now_ms) {
    if (last_ms_ && now_ms > *last_ms_) {
      tokens_ = std::min(static_cast<double>(burst_),
                         tokens_ + static_cast<double>(rate_) *
                                       static_cast<double>(now_ms - *last_ms_) /
                                       1000.0);
    }
    last_ms_ = now_ms;
  }
  std::uint64_t rate_, burst_;
  double tokens_;
  std::optional<std::uint64_t> last_ms_;
};

// --- fragmentation / reassembly ------------------------
// Fragment wire format (16-byte header, little-endian):
// msg_id u32 | frag_idx u16 | frag_count u16 |
// total_len u32 | crc32(whole message) u32 | chunk bytes.
inline constexpr std::size_t kFragmentHeaderBytes = 16;
inline constexpr std::size_t kMaxMessageBytes = 1u << 20;  // 1 MiB

class Fragmenter {
 public:
  // mtu: max datagram size; header_reserve: bytes the
  // caller wraps around each fragment (session header +
  // channel byte).
  Fragmenter(std::size_t mtu, std::size_t header_reserve)
      : mtu_(mtu), reserve_(header_reserve) {}
  std::size_t chunk_capacity() const {
    if (mtu_ <= reserve_ + kFragmentHeaderBytes) return 0;
    return mtu_ - reserve_ - kFragmentHeaderBytes;
  }
  Result<std::vector<std::vector<std::uint8_t>>> split(
      std::uint32_t msg_id, const std::vector<std::uint8_t>& payload) const {
    std::size_t cap = chunk_capacity();
    if (cap == 0)
      return make_error(ErrorCode::InvalidArgument,
                        "udp: MtuTooSmall for fragment header+reserve");
    if (payload.size() > kMaxMessageBytes)
      return make_error(ErrorCode::CapacityExceeded,
                        "udp: MessageTooLarge over 1MiB fragment cap");
    std::size_t count =
        payload.empty() ? 1 : (payload.size() + cap - 1) / cap;
    if (count > 0xffff)
      return make_error(ErrorCode::CapacityExceeded,
                        "udp: TooManyFragments");
    std::uint32_t crc = crc32_ieee(payload.data(), payload.size());
    std::vector<std::vector<std::uint8_t>> out;
    for (std::size_t i = 0; i < count; ++i) {
      std::size_t off = i * cap;
      std::size_t n = std::min(cap, payload.size() - off);
      std::vector<std::uint8_t> frag;
      frag.reserve(kFragmentHeaderBytes + n);
      detail::put_u32(&frag, msg_id);
      detail::put_u16(&frag, static_cast<std::uint16_t>(i));
      detail::put_u16(&frag, static_cast<std::uint16_t>(count));
      detail::put_u32(&frag, static_cast<std::uint32_t>(payload.size()));
      detail::put_u32(&frag, crc);
      frag.insert(frag.end(), payload.begin() + off,
                  payload.begin() + off + n);
      out.push_back(std::move(frag));
    }
    return out;
  }

 private:
  std::size_t mtu_, reserve_;
};

class Reassembler {
 public:
  struct Stats {
    std::uint64_t completed = 0, duplicate_fragments = 0,
                  malformed = 0, crc_failures = 0, expired_sets = 0,
                  inconsistent_sets = 0;
  };
  explicit Reassembler(std::uint64_t timeout_ms = 2000,
                       std::size_t max_concurrent = 64)
      : timeout_ms_(timeout_ms), max_concurrent_(max_concurrent) {}
  // Returns the whole message when this fragment completes
  // a set; nullopt while incomplete or on a dropped
  // malformed fragment (counted, never fatal).
  std::optional<std::vector<std::uint8_t>> feed(
      const std::uint8_t* data, std::size_t n, std::uint64_t now_ms) {
    sweep(now_ms);
    if (n < kFragmentHeaderBytes) { ++stats_.malformed; return std::nullopt; }
    std::uint32_t msg_id = detail::get_u32(data);
    std::uint16_t idx = detail::get_u16(data + 4);
    std::uint16_t count = detail::get_u16(data + 6);
    std::uint32_t total = detail::get_u32(data + 8);
    std::uint32_t crc = detail::get_u32(data + 12);
    if (count == 0 || idx >= count || total > kMaxMessageBytes ||
        (total == 0 && count != 1)) {
      ++stats_.malformed;
      return std::nullopt;
    }
    auto it = sets_.find(msg_id);
    if (it == sets_.end()) {
      if (sets_.size() >= max_concurrent_) {
        ++stats_.malformed;
        return std::nullopt;
      }
      it = sets_.emplace(msg_id, Partial{count, total, crc, now_ms, {}, 0})
               .first;
    }
    Partial& p = it->second;
    if (p.count != count || p.total != total || p.crc != crc) {
      ++stats_.inconsistent_sets;
      sets_.erase(it);
      return std::nullopt;
    }
    std::vector<std::uint8_t> chunk(data + kFragmentHeaderBytes, data + n);
    auto inserted = p.parts.emplace(idx, std::move(chunk));
    if (!inserted.second) {
      ++stats_.duplicate_fragments;
      return std::nullopt;
    }
    p.bytes += n - kFragmentHeaderBytes;
    if (p.parts.size() < p.count) return std::nullopt;
    std::vector<std::uint8_t> whole;
    whole.reserve(p.total);
    for (std::uint16_t i = 0; i < p.count; ++i) {
      const auto& part = p.parts.at(i);
      whole.insert(whole.end(), part.begin(), part.end());
    }
    sets_.erase(it);
    if (whole.size() != total) { ++stats_.malformed; return std::nullopt; }
    if (crc32_ieee(whole.data(), whole.size()) != crc) {
      ++stats_.crc_failures;
      return std::nullopt;
    }
    ++stats_.completed;
    return whole;
  }
  std::size_t sweep(std::uint64_t now_ms) {
    std::size_t expired = 0;
    for (auto it = sets_.begin(); it != sets_.end();) {
      if (now_ms > it->second.first_seen_ms &&
          now_ms - it->second.first_seen_ms > timeout_ms_) {
        it = sets_.erase(it);
        ++expired;
        ++stats_.expired_sets;
      } else {
        ++it;
      }
    }
    return expired;
  }
  std::size_t pending_sets() const { return sets_.size(); }
  const Stats& stats() const { return stats_; }

 private:
  struct Partial {
    std::uint16_t count;
    std::uint32_t total, crc;
    std::uint64_t first_seen_ms;
    std::map<std::uint16_t, std::vector<std::uint8_t>> parts;
    std::size_t bytes;
  };
  std::uint64_t timeout_ms_;
  std::size_t max_concurrent_;
  std::map<std::uint32_t, Partial> sets_;
  Stats stats_;
};

// --- socket --------------------------------------------
struct Datagram {
  UdpAddress from;
  std::vector<std::uint8_t> bytes;
};

class UdpSocket {
 public:
#if defined(_WIN32)
  using Handle = SOCKET;
  static constexpr Handle kInvalidHandle = INVALID_SOCKET;
#else
  using Handle = int;
  static constexpr Handle kInvalidHandle = -1;
#endif

  UdpSocket() = default;
  UdpSocket(const UdpSocket&) = delete;
  UdpSocket& operator=(const UdpSocket&) = delete;
  UdpSocket(UdpSocket&& o) noexcept
      : fd_(o.fd_), local_(o.local_), connected_peer_(o.connected_peer_) {
    o.fd_ = kInvalidHandle;
    o.connected_peer_.reset();
  }
  UdpSocket& operator=(UdpSocket&& o) noexcept {
    if (this != &o) {
      close();
      fd_ = o.fd_;
      local_ = o.local_;
      connected_peer_ = o.connected_peer_;
      o.fd_ = kInvalidHandle;
      o.connected_peer_.reset();
    }
    return *this;
  }
  ~UdpSocket() { close(); }

  static Result<UdpSocket> bind_to(UdpAddress addr) {
    if (int e = ensure_runtime(); e != 0)
      return make_error(ErrorCode::Unavailable,
                        "udp: SocketRuntimeInitFailed" + err_suffix(e));
    Handle fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd == kInvalidHandle)
      return make_error(ErrorCode::IoError,
                        "udp: SocketCreateFailed" +
                            err_suffix(last_os_error()));
    if (!set_nonblocking(fd)) {
      int e = last_os_error();
      close_handle(fd);
      return make_error(ErrorCode::IoError,
                        "udp: SetNonblockingFailed" + err_suffix(e));
    }
    sockaddr_in sin = make_sockaddr(addr);
    if (::bind(fd, reinterpret_cast<sockaddr*>(&sin), sizeof(sin)) != 0) {
      int e = last_os_error();
      close_handle(fd);
      return make_error(ErrorCode::IoError,
                        "udp: BindFailed " + addr.to_string() +
                            err_suffix(e));
    }
    sockaddr_in bound{};
    AddrLen len = sizeof(bound);
    if (::getsockname(fd, reinterpret_cast<sockaddr*>(&bound), &len) != 0) {
      int e = last_os_error();
      close_handle(fd);
      return make_error(ErrorCode::IoError,
                        "udp: GetsocknameFailed" + err_suffix(e));
    }
    UdpSocket s;
    s.fd_ = fd;
    s.local_ = UdpAddress{ntohl(bound.sin_addr.s_addr),
                          ntohs(bound.sin_port)};
    return s;
  }
  bool valid() const { return fd_ != kInvalidHandle; }
  UdpAddress local_address() const { return local_; }
  std::optional<UdpAddress> connected_peer() const {
    return connected_peer_;
  }
  void close() {
    if (fd_ != kInvalidHandle) close_handle(fd_);
    fd_ = kInvalidHandle;
    connected_peer_.reset();
  }
  // Connected-UDP: kernel filters inbound to this peer
  // and send() needs no destination. Required in
  // environments where unconnected sendto is blocked.
  Status connect_peer(UdpAddress to) {
    if (fd_ == kInvalidHandle)
      return make_error(ErrorCode::NotInitialized, "udp: SocketClosed");
    sockaddr_in sin = make_sockaddr(to);
    if (::connect(fd_, reinterpret_cast<sockaddr*>(&sin), sizeof(sin)) != 0)
      return make_error(ErrorCode::IoError,
                        "udp: ConnectFailed" +
                            err_suffix(last_os_error()) + " to " +
                            to.to_string());
    connected_peer_ = to;
    return Status{};
  }
  Status disconnect_peer() {
    if (fd_ == kInvalidHandle)
      return make_error(ErrorCode::NotInitialized, "udp: SocketClosed");
    sockaddr unspec{};
    unspec.sa_family = AF_UNSPEC;
    if (::connect(fd_, &unspec, sizeof(unspec)) != 0)
      return make_error(ErrorCode::IoError,
                        "udp: DisconnectFailed" +
                            err_suffix(last_os_error()));
    connected_peer_.reset();
    return Status{};
  }
  Status send_to(UdpAddress to, const std::vector<std::uint8_t>& bytes) {
    if (fd_ == kInvalidHandle)
      return make_error(ErrorCode::NotInitialized, "udp: SocketClosed");
    if (connected_peer_ && *connected_peer_ != to)
      return make_error(ErrorCode::InvalidArgument,
                        "udp: PeerMismatch socket connected to " +
                            connected_peer_->to_string() + ", send to " +
                            to.to_string());
#if defined(_WIN32)
    if (bytes.size() > 0x7fffffffu)
      return make_error(ErrorCode::InvalidArgument,
                        "udp: DatagramTooLargeForWinsock");
#endif
    long long sent = 0;
    if (!connected_peer_) {
      sockaddr_in sin = make_sockaddr(to);
      sent = ::sendto(fd_,
                      reinterpret_cast<const char*>(bytes.data()),
                      static_cast<SendLen>(bytes.size()), 0,
                      reinterpret_cast<sockaddr*>(&sin), sizeof(sin));
      if (sent < 0)
        return make_error(ErrorCode::IoError,
                          "udp: SendFailed" +
                              err_suffix(last_os_error()) + " to " +
                              to.to_string() +
                              " (unconnected sendto; connect_peer "
                              "first in restricted environments)");
    } else {
      sent = ::send(fd_, reinterpret_cast<const char*>(bytes.data()),
                    static_cast<SendLen>(bytes.size()), 0);
      if (sent < 0)
        return make_error(ErrorCode::IoError,
                          "udp: SendFailed" +
                              err_suffix(last_os_error()) + " to " +
                              to.to_string());
    }
    if (static_cast<std::size_t>(sent) != bytes.size())
      return make_error(ErrorCode::IoError, "udp: ShortSend");
    return Status{};
  }
  // nullopt = nothing available right now (nonblocking).
  Result<std::optional<Datagram>> recv() {
    if (fd_ == kInvalidHandle)
      return make_error(ErrorCode::NotInitialized, "udp: SocketClosed");
    std::array<std::uint8_t, 2048> buf;
    sockaddr_in from{};
    AddrLen len = sizeof(from);
    long long n = ::recvfrom(
        fd_, reinterpret_cast<char*>(buf.data()),
        static_cast<SendLen>(buf.size()), 0,
        reinterpret_cast<sockaddr*>(&from), &len);
    if (n < 0) {
      int e = last_os_error();
      if (is_would_block(e)) return std::optional<Datagram>{};
#if defined(_WIN32)
      // Connected UDP on Windows queues WSAECONNRESET when
      // an ICMP port-unreachable arrives for a prior send.
      // That is a peer-reachability signal, not a datagram
      // and not fatal: report "nothing now" and let the
      // session heartbeat/timeout logic judge the peer.
      if (e == WSAECONNRESET) return std::optional<Datagram>{};
#endif
      return make_error(ErrorCode::IoError,
                        "udp: RecvFailed" + err_suffix(e));
    }
    Datagram d;
    d.from = UdpAddress{ntohl(from.sin_addr.s_addr), ntohs(from.sin_port)};
    d.bytes.assign(buf.begin(), buf.begin() + n);
    return std::optional<Datagram>{std::move(d)};
  }

 private:
#if defined(_WIN32)
  using AddrLen = int;
  using SendLen = int;
#else
  using AddrLen = socklen_t;
  using SendLen = std::size_t;
#endif

  static int ensure_runtime() {
#if defined(_WIN32)
    // Winsock must be initialised before any socket call;
    // once per process, intentionally never WSACleanup'd
    // (sockets may outlive any single owner).
    static const int init_error = [] {
      WSADATA data{};
      return ::WSAStartup(MAKEWORD(2, 2), &data);
    }();
    return init_error;
#else
    return 0;
#endif
  }
  static int last_os_error() {
#if defined(_WIN32)
    return ::WSAGetLastError();
#else
    return errno;
#endif
  }
  static std::string err_suffix(int e) {
#if defined(_WIN32)
    return " wsa_error=" + std::to_string(e);
#else
    return " errno=" + std::to_string(e);
#endif
  }
  static bool is_would_block(int e) {
#if defined(_WIN32)
    return e == WSAEWOULDBLOCK;
#else
    return e == EAGAIN || e == EWOULDBLOCK;
#endif
  }
  static void close_handle(Handle fd) {
#if defined(_WIN32)
    ::closesocket(fd);
#else
    ::close(fd);
#endif
  }
  static bool set_nonblocking(Handle fd) {
#if defined(_WIN32)
    u_long nonblocking = 1;
    return ::ioctlsocket(fd, FIONBIO, &nonblocking) == 0;
#else
    int flags = ::fcntl(fd, F_GETFL, 0);
    return flags >= 0 && ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) >= 0;
#endif
  }
  static sockaddr_in make_sockaddr(UdpAddress addr) {
    sockaddr_in sin{};
    sin.sin_family = AF_INET;
    sin.sin_port = htons(addr.port);
    sin.sin_addr.s_addr = htonl(addr.ipv4_host);
    return sin;
  }

  Handle fd_ = kInvalidHandle;
  UdpAddress local_{};
  std::optional<UdpAddress> connected_peer_;
};

// --- session -------------------------------------------
inline constexpr std::size_t kSessionHeaderBytes = 24;
inline constexpr std::size_t kHelloDatagramBytes = 64;      // padded
inline constexpr std::size_t kChallengeDatagramBytes = 48;  // <= hello

enum class SessionState { Idle, Handshaking, Listening, Connected, Closed, Failed };
enum class DropReason {
  BadMagic, BadVersion, BadType, Truncated, WrongSession,
  PeerMismatch, NotConnected, BadCookie, BadNonce, Oversized
};
struct SessionStats {
  std::uint64_t datagrams_sent = 0, datagrams_received = 0;
  std::uint64_t bytes_sent = 0, bytes_received = 0;
  std::uint64_t malformed_dropped = 0;
  std::map<DropReason, std::uint64_t> drops_by_reason;
  std::uint64_t seq_gaps = 0;        // estimated lost peer datagrams
  std::uint64_t out_of_order = 0;
  std::uint64_t reliable_retransmits = 0;
  std::uint64_t snapshot_dropped_queue_full = 0;
  std::uint64_t send_errors = 0;
  double rtt_ms_ewma = -1;            // -1 = no sample yet
  std::uint64_t rtt_samples = 0;
  double loss_permille() const {
    std::uint64_t denom = datagrams_received + seq_gaps;
    return denom ? 1000.0 * static_cast<double>(seq_gaps) /
                       static_cast<double>(denom)
                 : 0.0;
  }
};
struct SessionEvent {
  enum class Kind {
    Connected, ReliableMessage, SnapshotMessage,
    UnreliableMessage, PeerDisconnected, TimedOut,
    HandshakeFailed
  };
  Kind kind;
  std::vector<std::uint8_t> payload;
};
struct SessionConfig {
  std::size_t mtu = 1200;
  std::uint64_t heartbeat_ms = 250;
  std::uint64_t timeout_ms = 2000;
  std::uint64_t handshake_retry_ms = 200;
  std::uint64_t handshake_timeout_ms = 5000;
  std::uint64_t reliable_rto_ms = 200;
  std::uint64_t fragment_timeout_ms = 2000;
  std::uint64_t send_rate_bytes_per_sec = 0;  // 0 = unlimited
  std::uint64_t send_burst_bytes = 65536;
  std::size_t max_pending_datagrams = 4096;
  std::uint64_t server_secret = 0;   // 0 = random per session object
  std::uint64_t fixed_client_nonce = 0;  // tests only; 0 = random
};

class UdpSession {
 public:
  UdpSession(UdpSession&&) = default;
  UdpSession& operator=(UdpSession&&) = default;
  UdpSession(const UdpSession&) = delete;
  UdpSession& operator=(const UdpSession&) = delete;

  // Server: bind (default loopback, port 0 = ephemeral),
  // accept ONE session via cookie handshake.
  static Result<UdpSession> listen(UdpAddress bind,
                                   SessionConfig cfg = {}) {
    auto sock = UdpSocket::bind_to(bind);
    if (!sock.ok()) return sock.error();
    UdpSession s(std::move(sock.value()), cfg, /*is_server=*/true);
    s.state_ = SessionState::Listening;
    return s;
  }
  // Client: bind ephemeral, handshake with `server` on
  // start_handshake()/poll().
  static Result<UdpSession> connect_to(UdpAddress server,
                                       SessionConfig cfg = {}) {
    auto sock = UdpSocket::bind_to(UdpAddress::any(0));
    if (!sock.ok()) return sock.error();
    Status connected = sock.value().connect_peer(server);
    if (!connected.ok()) return connected.error();
    UdpSession s(std::move(sock.value()), cfg, /*is_server=*/false);
    s.peer_ = server;
    s.client_nonce_ = cfg.fixed_client_nonce ? cfg.fixed_client_nonce
                                             : random_nonce();
    return s;
  }

  SessionState state() const { return state_; }
  bool connected() const { return state_ == SessionState::Connected; }
  UdpAddress local_address() const { return socket_.local_address(); }
  UdpAddress peer_address() const { return peer_; }
  std::uint32_t session_id() const { return session_id_; }
  const SessionStats& stats() const { return stats_; }
  std::size_t reliable_pending() const { return reliable_sender_.pending_count(); }

  Status start_handshake(std::uint64_t now_ms) {
    if (is_server_)
      return make_error(ErrorCode::InvalidArgument,
                        "udp: server does not initiate handshake");
    if (state_ != SessionState::Idle)
      return make_error(ErrorCode::InvalidArgument,
                        "udp: HandshakeAlreadyStarted");
    state_ = SessionState::Handshaking;
    handshake_started_ms_ = now_ms;
    last_handshake_send_ms_ = 0;
    send_hello(now_ms);
    return Status{};
  }

  Status send_reliable(std::vector<std::uint8_t> payload,
                       std::uint64_t now_ms) {
    if (!connected())
      return make_error(ErrorCode::NotInitialized,
                        "udp: NotConnected (send_reliable)");
    reliable_sender_.enqueue(std::move(payload));
    flush(now_ms);
    return Status{};
  }
  Status send_snapshot(const std::vector<std::uint8_t>& bytes,
                       std::uint64_t now_ms) {
    return send_message(Channel::Snapshot, bytes, now_ms);
  }
  Status send_unreliable(const std::vector<std::uint8_t>& bytes,
                         std::uint64_t now_ms) {
    return send_message(Channel::Unreliable, bytes, now_ms);
  }
  void disconnect(std::uint64_t now_ms) {
    if (connected() || state_ == SessionState::Handshaking) {
      std::vector<std::uint8_t> payload{0};
      send_packet(PacketType::Disconnect, payload, now_ms,
                  /*bypass_rate=*/true);
    }
    state_ = SessionState::Closed;
  }

  // Drive receive, retransmit, heartbeat, timeouts.
  // now_ms: caller monotonic clock.
  std::vector<SessionEvent> poll(std::uint64_t now_ms) {
    std::vector<SessionEvent> events;
    // Receive all available datagrams.
    for (int guard = 0; guard < 1024; ++guard) {
      auto got = socket_.recv();
      if (!got.ok() || !got.value().has_value()) break;
      handle_datagram(got.value().value(), now_ms, &events);
      if (state_ == SessionState::Closed) break;
    }
    reassembler_.sweep(now_ms);
    if (is_server_ && state_ == SessionState::Listening && pending_peer_ &&
        now_ms - pending_since_ms_ > cfg_.handshake_timeout_ms) {
      // Pending handshake abandoned: rebind the listen
      // socket (AF_UNSPEC disconnect breaks later receives
      // in restricted environments, observed 2026-12-25).
      UdpAddress local = socket_.local_address();
      socket_.close();
      auto fresh = UdpSocket::bind_to(local);
      if (fresh.ok()) socket_ = std::move(fresh.value());
      pending_peer_.reset();
    }
    if (state_ == SessionState::Handshaking) {
      if (now_ms - handshake_started_ms_ > cfg_.handshake_timeout_ms) {
        state_ = SessionState::Failed;
        events.push_back({SessionEvent::Kind::HandshakeFailed, {}});
      } else if (now_ms - last_handshake_send_ms_ >=
                 cfg_.handshake_retry_ms) {
        if (have_challenge_) send_cookie_echo(now_ms);
        else send_hello(now_ms);
      }
    }
    if (connected()) {
      if (last_recv_ms_ && now_ms - *last_recv_ms_ > cfg_.timeout_ms) {
        state_ = SessionState::Closed;
        events.push_back({SessionEvent::Kind::TimedOut, {}});
      } else {
        flush(now_ms);
        if (now_ms - last_send_ms_ >= cfg_.heartbeat_ms)
          send_packet(PacketType::Heartbeat, {}, now_ms,
                      /*bypass_rate=*/true);
      }
    }
    stats_.reliable_retransmits = reliable_sender_.retransmits();
    return events;
  }

 private:
  enum class PacketType : std::uint8_t {
    Hello = 1, Challenge = 2, CookieEcho = 3, Accept = 4,
    Heartbeat = 5, Data = 6, Disconnect = 7
  };
  enum class Channel : std::uint8_t {
    Reliable = 0, Snapshot = 1, Unreliable = 2, Ack = 3
  };
  UdpSession(UdpSocket sock, SessionConfig cfg, bool is_server)
      : socket_(std::move(sock)),
        cfg_(cfg),
        is_server_(is_server),
        secret_(cfg.server_secret ? cfg.server_secret : random_nonce()),
        bucket_(cfg.send_rate_bytes_per_sec, cfg.send_burst_bytes),
        fragmenter_(cfg.mtu, kSessionHeaderBytes + 1),
        reassembler_(cfg.fragment_timeout_ms) {}

  void drop(DropReason r) {
    ++stats_.malformed_dropped;
    ++stats_.drops_by_reason[r];
  }
  std::uint64_t cookie_for(UdpAddress from, std::uint64_t client_nonce,
                           std::uint64_t server_nonce) const {
    std::uint64_t h = secret_ ^ client_nonce ^
                      (static_cast<std::uint64_t>(from.ipv4_host) << 32) ^
                      from.port;
    h = splitmix64(h ^ server_nonce);
    return h ? h : 1;
  }
  std::uint64_t server_nonce_for(UdpAddress from,
                                 std::uint64_t client_nonce) const {
    // Stateless: derived, so the server allocates nothing
    // for a hello (spoofed-source flood resistance).
    return splitmix64(secret_ ^ 0x5eed5eedull ^ client_nonce ^
                      (static_cast<std::uint64_t>(from.ipv4_host) << 16) ^
                      from.port);
  }

  std::vector<std::uint8_t> build_packet(
      PacketType type, const std::vector<std::uint8_t>& payload,
      std::uint32_t session_override = 0) {
    std::vector<std::uint8_t> out;
    out.reserve(kSessionHeaderBytes + payload.size());
    out.push_back('W'); out.push_back('F');
    out.push_back('S'); out.push_back('1');
    out.push_back(1);  // version
    out.push_back(static_cast<std::uint8_t>(type));
    detail::put_u16(&out, 0);  // flags
    detail::put_u32(&out, session_override ? session_override : session_id_);
    detail::put_u32(&out, next_seq_++);
    detail::put_u32(&out, last_peer_seq_);
    detail::put_u16(&out, static_cast<std::uint16_t>(payload.size()));
    detail::put_u16(&out, 0);
    out.insert(out.end(), payload.begin(), payload.end());
    return out;
  }
  void queue_datagram(std::vector<std::uint8_t> datagram, bool droppable) {
    if (pending_.size() >= cfg_.max_pending_datagrams) {
      if (droppable) { ++stats_.snapshot_dropped_queue_full; return; }
      // Reliable/control must not silently vanish: evict
      // droppable snapshot datagrams first.
      for (auto it = pending_.begin(); it != pending_.end();) {
        if (it->droppable) {
          it = pending_.erase(it);
          ++stats_.snapshot_dropped_queue_full;
          if (pending_.size() < cfg_.max_pending_datagrams) break;
        } else ++it;
      }
      if (pending_.size() >= cfg_.max_pending_datagrams) return;
    }
    pending_.push_back(Pending{std::move(datagram), droppable});
  }
  void send_packet(PacketType type,
                   const std::vector<std::uint8_t>& payload,
                   std::uint64_t now_ms, bool bypass_rate,
                   std::uint32_t session_override = 0,
                   std::optional<UdpAddress> to = std::nullopt) {
    auto datagram = build_packet(type, payload, session_override);
    std::uint32_t seq = detail::get_u32(datagram.data() + 12);
    sent_times_[seq] = now_ms;
    if (sent_times_.size() > 4096) sent_times_.erase(sent_times_.begin());
    UdpAddress dest = to.value_or(peer_);
    if (bypass_rate || bucket_.try_consume(now_ms, datagram.size())) {
      if (socket_.send_to(dest, datagram).ok()) {
        ++stats_.datagrams_sent;
        stats_.bytes_sent += datagram.size();
        last_send_ms_ = now_ms;
      } else {
        ++stats_.send_errors;
      }
    } else {
      queue_datagram(std::move(datagram), /*droppable=*/false);
    }
  }
  void send_hello(std::uint64_t now_ms) {
    std::vector<std::uint8_t> payload;
    detail::put_u64(&payload, client_nonce_);
    payload.resize(kHelloDatagramBytes - kSessionHeaderBytes, 0);
    last_handshake_send_ms_ = now_ms;
    send_packet(PacketType::Hello, payload, now_ms, /*bypass_rate=*/true);
  }
  void send_cookie_echo(std::uint64_t now_ms) {
    std::vector<std::uint8_t> payload;
    detail::put_u64(&payload, client_nonce_);
    detail::put_u64(&payload, server_nonce_);
    detail::put_u64(&payload, cookie_);
    last_handshake_send_ms_ = now_ms;
    send_packet(PacketType::CookieEcho, payload, now_ms,
                /*bypass_rate=*/true);
  }
  Status send_message(Channel channel,
                      const std::vector<std::uint8_t>& bytes,
                      std::uint64_t now_ms) {
    if (!connected())
      return make_error(ErrorCode::NotInitialized,
                        "udp: NotConnected (send_message)");
    auto frags = fragmenter_.split(next_msg_id_++, bytes);
    if (!frags.ok()) return frags.error();
    bool droppable = channel == Channel::Snapshot;
    for (auto& frag : frags.value()) {
      std::vector<std::uint8_t> payload;
      payload.push_back(static_cast<std::uint8_t>(channel));
      payload.insert(payload.end(), frag.begin(), frag.end());
      auto datagram = build_packet(PacketType::Data, payload);
      std::uint32_t seq = detail::get_u32(datagram.data() + 12);
      sent_times_[seq] = now_ms;
      if (sent_times_.size() > 4096) sent_times_.erase(sent_times_.begin());
      if (bucket_.try_consume(now_ms, datagram.size())) {
        if (socket_.send_to(peer_, datagram).ok()) {
          ++stats_.datagrams_sent;
          stats_.bytes_sent += datagram.size();
          last_send_ms_ = now_ms;
        } else {
          ++stats_.send_errors;
        }
      } else {
        queue_datagram(std::move(datagram), droppable);
      }
    }
    return Status{};
  }
  void flush(std::uint64_t now_ms) {
    if (!connected()) return;
    std::uint64_t rto = cfg_.reliable_rto_ms;
    if (stats_.rtt_ms_ewma > 0)
      rto = std::max<std::uint64_t>(
          50, static_cast<std::uint64_t>(stats_.rtt_ms_ewma * 2.5));
    for (auto& pkt : reliable_sender_.poll_outgoing(now_ms, rto)) {
      std::vector<std::uint8_t> content;
      detail::put_u32(&content, pkt.id);
      content.insert(content.end(), pkt.payload.begin(), pkt.payload.end());
      send_message(Channel::Reliable, content, now_ms);
    }
    if (ack_dirty_) {
      ReliableAck ack = reliable_receiver_.make_ack();
      std::vector<std::uint8_t> content;
      detail::put_u32(&content, ack.base);
      detail::put_u32(&content, ack.bitfield);
      // Acks are tiny and unfragmented in practice; route
      // through the same message path for uniformity.
      send_message(Channel::Ack, content, now_ms);
      ack_dirty_ = false;
    }
    while (!pending_.empty()) {
      auto& front = pending_.front();
      if (!bucket_.try_consume(now_ms, front.datagram.size())) break;
      if (socket_.send_to(peer_, front.datagram).ok()) {
        ++stats_.datagrams_sent;
        stats_.bytes_sent += front.datagram.size();
        last_send_ms_ = now_ms;
      } else {
        ++stats_.send_errors;
      }
      pending_.pop_front();
    }
  }

  void note_peer_seq(std::uint32_t seq) {
    if (!peer_seq_seen_) {
      peer_seq_seen_ = true;
      expected_peer_seq_ = seq + 1;
      last_peer_seq_ = seq;
      return;
    }
    if (seq >= expected_peer_seq_) {
      stats_.seq_gaps += seq - expected_peer_seq_;
      expected_peer_seq_ = seq + 1;
      last_peer_seq_ = seq;
    } else {
      ++stats_.out_of_order;
    }
  }
  void note_ack(std::uint32_t ack_seq, std::uint64_t now_ms) {
    if (ack_seq == 0 || ack_seq <= last_acked_seq_) return;
    last_acked_seq_ = ack_seq;
    auto it = sent_times_.find(ack_seq);
    if (it == sent_times_.end()) return;
    double sample = static_cast<double>(now_ms - it->second);
    stats_.rtt_ms_ewma = stats_.rtt_ms_ewma < 0
                              ? sample
                              : stats_.rtt_ms_ewma * 0.875 + sample * 0.125;
    ++stats_.rtt_samples;
  }

  void handle_datagram(const Datagram& d, std::uint64_t now_ms,
                       std::vector<SessionEvent>* events) {
    const auto& b = d.bytes;
    if (b.size() < kSessionHeaderBytes) { drop(DropReason::Truncated); return; }
    if (b.size() > cfg_.mtu + kSessionHeaderBytes) {
      drop(DropReason::Oversized);
      return;
    }
    if (b[0] != 'W' || b[1] != 'F' || b[2] != 'S' || b[3] != '1') {
      drop(DropReason::BadMagic);
      return;
    }
    if (b[4] != 1) { drop(DropReason::BadVersion); return; }
    auto type = static_cast<PacketType>(b[5]);
    if (type < PacketType::Hello || type > PacketType::Disconnect) {
      drop(DropReason::BadType);
      return;
    }
    std::uint32_t session = detail::get_u32(b.data() + 8);
    std::uint32_t seq = detail::get_u32(b.data() + 12);
    std::uint32_t ack_seq = detail::get_u32(b.data() + 16);
    std::uint16_t payload_len = detail::get_u16(b.data() + 20);
    if (payload_len != b.size() - kSessionHeaderBytes) {
      drop(DropReason::Truncated);
      return;
    }
    const std::uint8_t* payload = b.data() + kSessionHeaderBytes;
    ++stats_.datagrams_received;
    stats_.bytes_received += b.size();

    if (is_server_) {
      if (type == PacketType::Hello) {
        if (payload_len < 8) { drop(DropReason::Truncated); return; }
        if ((connected() || pending_peer_) && d.from != peer_ &&
            (!pending_peer_ || d.from != *pending_peer_)) {
          drop(DropReason::PeerMismatch);  // single-session server
          return;
        }
        if (!connected() && !pending_peer_) {
          if (!socket_.connect_peer(d.from).ok()) {
            ++stats_.send_errors;
            return;
          }
          pending_peer_ = d.from;
          pending_since_ms_ = now_ms;
        }
        std::uint64_t client_nonce = detail::get_u64(payload);
        std::uint64_t server_nonce = server_nonce_for(d.from, client_nonce);
        std::vector<std::uint8_t> reply;
        detail::put_u64(&reply, client_nonce);
        detail::put_u64(&reply, server_nonce);
        detail::put_u64(&reply,
                        cookie_for(d.from, client_nonce, server_nonce));
        // Challenge (48B) <= hello (64B): no amplification.
        send_packet(PacketType::Challenge, reply, now_ms,
                    /*bypass_rate=*/true, /*session_override=*/0, d.from);
        return;
      }
      if (type == PacketType::CookieEcho) {
        if (payload_len < 24) { drop(DropReason::Truncated); return; }
        std::uint64_t client_nonce = detail::get_u64(payload);
        std::uint64_t server_nonce = detail::get_u64(payload + 8);
        std::uint64_t cookie = detail::get_u64(payload + 16);
        if (server_nonce != server_nonce_for(d.from, client_nonce) ||
            cookie != cookie_for(d.from, client_nonce, server_nonce)) {
          drop(DropReason::BadCookie);
          return;
        }
        if (connected() && d.from != peer_) {
          drop(DropReason::PeerMismatch);
          return;
        }
        bool fresh = !connected();
        if (fresh && !pending_peer_) {
          // Cookie echo without a pending hello (e.g. the
          // pending window was reset): connect now, the
          // cookie already proved reachability.
          if (!socket_.connect_peer(d.from).ok()) {
            ++stats_.send_errors;
            return;
          }
        }
        pending_peer_.reset();
        peer_ = d.from;
        client_nonce_ = client_nonce;
        server_nonce_ = server_nonce;
        session_id_ = static_cast<std::uint32_t>(
            splitmix64(cookie ^ server_nonce) | 1u);
        state_ = SessionState::Connected;
        last_recv_ms_ = now_ms;
        note_peer_seq(seq);
        std::vector<std::uint8_t> reply;
        detail::put_u64(&reply, client_nonce);
        detail::put_u64(&reply, server_nonce);
        send_packet(PacketType::Accept, reply, now_ms,
                    /*bypass_rate=*/true, session_id_, d.from);
        if (fresh) events->push_back({SessionEvent::Kind::Connected, {}});
        return;
      }
    } else {
      if (d.from != peer_) { drop(DropReason::PeerMismatch); return; }
      if (type == PacketType::Challenge &&
          state_ == SessionState::Handshaking) {
        if (payload_len < 24) { drop(DropReason::Truncated); return; }
        if (detail::get_u64(payload) != client_nonce_) {
          drop(DropReason::BadNonce);
          return;
        }
        server_nonce_ = detail::get_u64(payload + 8);
        cookie_ = detail::get_u64(payload + 16);
        have_challenge_ = true;
        last_recv_ms_ = now_ms;
        send_cookie_echo(now_ms);
        return;
      }
      if (type == PacketType::Accept &&
          state_ == SessionState::Handshaking) {
        if (payload_len < 16) { drop(DropReason::Truncated); return; }
        if (detail::get_u64(payload) != client_nonce_ ||
            detail::get_u64(payload + 8) != server_nonce_) {
          drop(DropReason::BadNonce);
          return;
        }
        session_id_ = session;
        state_ = SessionState::Connected;
        last_recv_ms_ = now_ms;
        note_peer_seq(seq);
        events->push_back({SessionEvent::Kind::Connected, {}});
        return;
      }
    }

    if (!connected()) { drop(DropReason::NotConnected); return; }
    if (d.from != peer_) { drop(DropReason::PeerMismatch); return; }
    if (session != session_id_) { drop(DropReason::WrongSession); return; }
    last_recv_ms_ = now_ms;
    note_peer_seq(seq);
    note_ack(ack_seq, now_ms);
    switch (type) {
      case PacketType::Heartbeat:
        return;
      case PacketType::Disconnect:
        state_ = SessionState::Closed;
        events->push_back({SessionEvent::Kind::PeerDisconnected, {}});
        return;
      case PacketType::Data: {
        if (payload_len < 1) { drop(DropReason::Truncated); return; }
        auto channel = static_cast<Channel>(payload[0]);
        if (channel > Channel::Ack) { drop(DropReason::BadType); return; }
        auto whole = reassembler_.feed(payload + 1, payload_len - 1, now_ms);
        if (!whole) return;
        if (channel == Channel::Reliable) {
          if (whole->size() < 4) { drop(DropReason::Truncated); return; }
          ReliablePacket pkt{detail::get_u32(whole->data()),
                             std::vector<std::uint8_t>(whole->begin() + 4,
                                                       whole->end())};
          for (auto& delivered : reliable_receiver_.on_packet(pkt))
            events->push_back({SessionEvent::Kind::ReliableMessage,
                               std::move(delivered)});
          ack_dirty_ = true;
        } else if (channel == Channel::Ack) {
          if (whole->size() < 8) { drop(DropReason::Truncated); return; }
          reliable_sender_.on_ack(ReliableAck{
              detail::get_u32(whole->data()),
              detail::get_u32(whole->data() + 4)});
        } else if (channel == Channel::Snapshot) {
          events->push_back({SessionEvent::Kind::SnapshotMessage,
                             std::move(*whole)});
        } else {
          events->push_back({SessionEvent::Kind::UnreliableMessage,
                             std::move(*whole)});
        }
        return;
      }
      default:
        drop(DropReason::BadType);
        return;
    }
  }

  struct Pending {
    std::vector<std::uint8_t> datagram;
    bool droppable;
  };
  UdpSocket socket_;
  SessionConfig cfg_;
  bool is_server_;
  SessionState state_ = SessionState::Idle;
  UdpAddress peer_{};
  std::uint32_t session_id_ = 0;
  std::uint64_t secret_;
  std::uint64_t client_nonce_ = 0, server_nonce_ = 0, cookie_ = 0;
  bool have_challenge_ = false;
  std::optional<UdpAddress> pending_peer_;
  std::uint64_t pending_since_ms_ = 0;
  std::uint64_t handshake_started_ms_ = 0, last_handshake_send_ms_ = 0;
  std::uint64_t last_send_ms_ = 0;
  std::optional<std::uint64_t> last_recv_ms_;
  std::uint32_t next_seq_ = 1, next_msg_id_ = 1;
  std::uint32_t last_peer_seq_ = 0, expected_peer_seq_ = 0;
  bool peer_seq_seen_ = false;
  std::uint32_t last_acked_seq_ = 0;
  std::map<std::uint32_t, std::uint64_t> sent_times_;
  TokenBucket bucket_;
  Fragmenter fragmenter_;
  Reassembler reassembler_;
  ReliableSender reliable_sender_;
  ReliableReceiver reliable_receiver_;
  bool ack_dirty_ = false;
  std::deque<Pending> pending_;
  SessionStats stats_;
};

// --- snapshot delta sync over the session --------------
// Sender encodes deltas against the last sent snapshot
// (presumed base). Receiver acks applied seqs and asks
// for resync on base mismatch; sender then re-bases to
// empty so the next encode is a full keyframe. Control
// payloads ride the reliable channel.
class SnapshotSyncSender {
 public:
  explicit SnapshotSyncSender(const ReplicationRegistry& reg) : reg_(&reg) {}
  Result<std::vector<std::uint8_t>> encode_next(WorldState world) {
    Snapshot cur{next_seq_++, std::move(world)};
    Snapshot base = last_sent_.value_or(Snapshot{0, {}});
    auto bytes = encode_delta(*reg_, base, cur);
    if (!bytes.ok()) return bytes.error();
    last_sent_ = cur;
    return bytes;
  }
  // Returns true if the control payload was ours.
  bool on_control(const std::vector<std::uint8_t>& payload) {
    if (payload.size() == 8 && std::memcmp(payload.data(), "WFAK", 4) == 0) {
      std::uint32_t seq = detail::get_u32(payload.data() + 4);
      if (seq > confirmed_seq_) confirmed_seq_ = seq;
      return true;
    }
    if (payload.size() == 4 && std::memcmp(payload.data(), "WFRS", 4) == 0) {
      last_sent_.reset();  // next encode is a full keyframe
      ++resyncs_;
      return true;
    }
    return false;
  }
  std::uint32_t confirmed_seq() const { return confirmed_seq_; }
  std::uint64_t resyncs() const { return resyncs_; }

 private:
  const ReplicationRegistry* reg_;
  std::optional<Snapshot> last_sent_;
  std::uint32_t next_seq_ = 1, confirmed_seq_ = 0;
  std::uint64_t resyncs_ = 0;
};

class SnapshotSyncReceiver {
 public:
  explicit SnapshotSyncReceiver(const ReplicationRegistry& reg) : reg_(&reg) {}
  struct Outcome {
    std::optional<Snapshot> applied;
    std::optional<std::vector<std::uint8_t>> control_reply;
    bool stale = false;
    bool resync_requested = false;
  };
  Outcome on_snapshot(const std::vector<std::uint8_t>& bytes) {
    Outcome out;
    if (bytes.size() >= 12 && bytes[0] == 'W' && bytes[1] == 'F' &&
        bytes[2] == 'R' && bytes[3] == '1') {
      std::uint32_t seq = detail::get_u32(bytes.data() + 4);
      if (current_.seq != 0 && seq <= current_.seq) {
        out.stale = true;
        ++stale_dropped_;
        return out;
      }
    }
    auto decoded = decode_delta(*reg_, current_, bytes);
    if (!decoded.ok()) {
      // Base mismatch (a delta was lost): reset and ask
      // for a full keyframe. Sender re-bases to empty, so
      // the next snapshot decodes against seq 0.
      current_ = Snapshot{0, {}};
      out.resync_requested = true;
      ++resync_requests_;
      out.control_reply = std::vector<std::uint8_t>{'W', 'F', 'R', 'S'};
      return out;
    }
    current_ = decoded.value();
    out.applied = current_;
    std::vector<std::uint8_t> ack{'W', 'F', 'A', 'K'};
    detail::put_u32(&ack, current_.seq);
    out.control_reply = ack;
    return out;
  }
  const Snapshot& current() const { return current_; }
  std::uint64_t stale_dropped() const { return stale_dropped_; }
  std::uint64_t resync_requests() const { return resync_requests_; }

 private:
  const ReplicationRegistry* reg_;
  Snapshot current_{0, {}};
  std::uint64_t stale_dropped_ = 0, resync_requests_ = 0;
};

}  // namespace wf::net::udp
