#include "weftforge/core/filesystem.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <system_error>
#include <vector>

#if defined(__linux__)
#include <fcntl.h>
#include <unistd.h>
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace wf::fs {
namespace {

namespace stdfs = std::filesystem;

Error io_error(const std::string& what, const std::string& path) {
  return make_error(ErrorCode::IoError, what + ": " + path);
}

std::uint64_t current_process_id() {
#if defined(_WIN32)
  return static_cast<std::uint64_t>(::GetCurrentProcessId());
#elif defined(__linux__)
  return static_cast<std::uint64_t>(::getpid());
#else
  return 0;
#endif
}

Status write_atomic_impl(const std::string& path, const void* data, std::size_t size) {
  const stdfs::path target(path);
  const stdfs::path parent = target.parent_path();
  if (!parent.empty()) {
    std::error_code ec;
    stdfs::create_directories(parent, ec);
    if (ec) {
      return io_error("cannot create parent directory", parent.string());
    }
  }
  const stdfs::path temp = unique_temp_sibling_path(path);
  {
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
      return io_error("cannot open temporary file", temp.string());
    }
    out.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
    out.flush();
    if (!out.good()) {
      std::error_code ec;
      stdfs::remove(temp, ec);
      return io_error("write failed", temp.string());
    }
  }
#if defined(__linux__)
  // Durability (diagnostics review D-6): fsync the temp file before the
  // rename and the parent directory after, so a power loss cannot tear
  // or lose the published file.
  {
    const int fd = ::open(temp.c_str(), O_RDONLY);
    if (fd < 0 || ::fsync(fd) != 0) {
      if (fd >= 0) {
        ::close(fd);
      }
      std::error_code ec;
      stdfs::remove(temp, ec);
      return io_error("fsync failed", temp.string());
    }
    ::close(fd);
  }
#endif
#if defined(_WIN32)
  // WF-M6-005: flush the temp file before the replace and
  // replace via MoveFileExW WRITE_THROUGH (same auditable
  // semantics as rename_file), then flush the parent
  // directory so the rename is durable in the commit chain.
  {
    const std::wstring wide_temp = temp.wstring();
    const HANDLE handle = ::CreateFileW(
        wide_temp.c_str(), GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE || !::FlushFileBuffers(handle)) {
      const DWORD flush_error = ::GetLastError();
      if (handle != INVALID_HANDLE_VALUE) {
        ::CloseHandle(handle);
      }
      std::error_code ec;
      stdfs::remove(temp, ec);
      return io_error("file flush failed (win32 error " +
                          std::to_string(flush_error) + ")",
                      temp.string());
    }
    ::CloseHandle(handle);
  }
  if (!::MoveFileExW(temp.wstring().c_str(), target.wstring().c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
    const DWORD move_error = ::GetLastError();
    std::error_code ec;
    stdfs::remove(temp, ec);
    return io_error("rename failed (win32 error " +
                        std::to_string(move_error) + ")",
                    path);
  }
  {
    const std::string dir = parent.empty() ? "." : parent.string();
    (void)sync_directory(dir);
  }
  return ok_status();
#else
  std::error_code ec;
  stdfs::rename(temp, target, ec);
  if (ec) {
    std::error_code ec2;
    stdfs::remove(temp, ec2);
    return io_error("rename failed", path);
  }
#endif
#if !defined(_WIN32)
#if defined(__linux__)
  {
    const std::string dir = parent.empty() ? "." : parent.string();
    const int dir_fd = ::open(dir.c_str(), O_RDONLY | O_DIRECTORY);
    if (dir_fd >= 0) {
      (void)::fsync(dir_fd);
      ::close(dir_fd);
    }
  }
#endif
  return ok_status();
#endif
}

}  // namespace

Result<std::string> read_text_file(const std::string& path) {
  auto bytes = read_binary_file(path);
  if (!bytes) {
    return bytes.error();
  }
  return std::string(bytes.value().begin(), bytes.value().end());
}

Result<std::vector<std::uint8_t>> read_binary_file(const std::string& path) {
#if defined(_WIN32)
  // Open with FILE_SHARE_DELETE so a concurrent atomic replace
  // (MoveFileExW REPLACE_EXISTING) is never blocked by our own
  // readers; the reader keeps reading the replaced generation
  // through its handle, matching POSIX rename semantics.
  const std::wstring wide_path = stdfs::path(path).wstring();
  const HANDLE handle = ::CreateFileW(
      wide_path.c_str(), GENERIC_READ,
      FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
      FILE_ATTRIBUTE_NORMAL, nullptr);
  if (handle == INVALID_HANDLE_VALUE) {
    return make_error(ErrorCode::NotFound, "cannot open file: " + path);
  }
  LARGE_INTEGER size{};
  if (!::GetFileSizeEx(handle, &size) || size.QuadPart < 0) {
    ::CloseHandle(handle);
    return io_error("cannot determine file size", path);
  }
  std::vector<std::uint8_t> data(static_cast<std::size_t>(size.QuadPart));
  std::size_t offset = 0;
  while (offset < data.size()) {
    DWORD chunk = 0;
    const DWORD want = static_cast<DWORD>(
        std::min<std::size_t>(data.size() - offset, 1u << 20));
    if (!::ReadFile(handle, data.data() + offset, want, &chunk, nullptr) || chunk == 0) {
      ::CloseHandle(handle);
      return io_error("read failed", path);
    }
    offset += chunk;
  }
  ::CloseHandle(handle);
  return data;
#else
  std::ifstream in(path, std::ios::binary);
  if (!in.is_open()) {
    return make_error(ErrorCode::NotFound, "cannot open file: " + path);
  }
  in.seekg(0, std::ios::end);
  const std::streampos end = in.tellg();
  if (end < 0) {
    return io_error("cannot determine file size", path);
  }
  std::vector<std::uint8_t> data(static_cast<std::size_t>(end));
  in.seekg(0, std::ios::beg);
  if (!data.empty()) {
    in.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
    if (!in.good() && !in.eof()) {
      return io_error("read failed", path);
    }
  }
  return data;
#endif
}

struct BinaryFileWriter::Impl {
  std::ofstream out;
};

BinaryFileWriter::BinaryFileWriter(BinaryFileWriter&& other) noexcept
    : stream_(other.stream_),
      bytes_written_(other.bytes_written_),
      path_(std::move(other.path_)) {
  other.stream_ = nullptr;
  other.bytes_written_ = 0;
}

BinaryFileWriter& BinaryFileWriter::operator=(BinaryFileWriter&& other) noexcept {
  if (this != &other) {
    delete stream_;
    stream_ = other.stream_;
    bytes_written_ = other.bytes_written_;
    path_ = std::move(other.path_);
    other.stream_ = nullptr;
    other.bytes_written_ = 0;
  }
  return *this;
}

BinaryFileWriter::~BinaryFileWriter() { delete stream_; }

Result<BinaryFileWriter> BinaryFileWriter::create(const std::string& path) {
  const stdfs::path target(path);
  const stdfs::path parent = target.parent_path();
  if (!parent.empty()) {
    std::error_code ec;
    stdfs::create_directories(parent, ec);
    if (ec) {
      return io_error("cannot create parent directory", parent.string());
    }
  }
  BinaryFileWriter writer;
  writer.stream_ = new Impl();
  writer.path_ = path;
  writer.stream_->out.open(target, std::ios::binary | std::ios::trunc);
  if (!writer.stream_->out.is_open()) {
    return io_error("cannot open file for writing", path);
  }
  return writer;
}

Status BinaryFileWriter::write(const std::uint8_t* data, std::size_t size) {
  if (stream_ == nullptr) {
    return io_error("write on a closed file writer", path_);
  }
  if (size == 0) {
    return ok_status();
  }
  stream_->out.write(reinterpret_cast<const char*>(data),
                     static_cast<std::streamsize>(size));
  if (!stream_->out.good()) {
    return io_error("write failed", path_);
  }
  bytes_written_ += size;
  return ok_status();
}

Status BinaryFileWriter::sync() {
  if (stream_ == nullptr) {
    return io_error("sync on a closed file writer", path_);
  }
  stream_->out.flush();
  if (!stream_->out.good()) {
    return io_error("flush failed", path_);
  }
#if defined(__linux__)
  const int fd = ::open(path_.c_str(), O_RDONLY);
  if (fd < 0 || ::fsync(fd) != 0) {
    if (fd >= 0) {
      ::close(fd);
    }
    return io_error("fsync failed", path_);
  }
  ::close(fd);
#elif defined(_WIN32)
  // WF-M6-005: real flush on Windows (previously flush-only,
  // so the ContentFileFlushed crash node had no FlushFileBuffers
  // semantics). FlushFileBuffers on any handle to the file
  // flushes its buffered data; open a second handle like the
  // Linux open+fsync path.
  const std::wstring wide_path = stdfs::path(path_).wstring();
  const HANDLE handle = ::CreateFileW(
      wide_path.c_str(), GENERIC_WRITE,
      FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
      OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (handle == INVALID_HANDLE_VALUE) {
    return io_error("cannot open file for flush (win32 error " +
                        std::to_string(::GetLastError()) + ")",
                    path_);
  }
  const BOOL flushed = ::FlushFileBuffers(handle);
  const DWORD flush_error = flushed ? ERROR_SUCCESS : ::GetLastError();
  ::CloseHandle(handle);
  if (!flushed) {
    return io_error("file flush failed (win32 error " +
                        std::to_string(flush_error) + ")",
                    path_);
  }
#endif
  return ok_status();
}

Status BinaryFileWriter::close() {
  if (stream_ == nullptr) {
    return ok_status();
  }
  stream_->out.close();
  const bool good = !stream_->out.fail();
  delete stream_;
  stream_ = nullptr;
  if (!good) {
    return io_error("close failed", path_);
  }
  return ok_status();
}

Status rename_file(const std::string& from, const std::string& to) {
#if defined(_WIN32)
  // Atomic replace on Windows: MoveFileExW with
  // REPLACE_EXISTING + WRITE_THROUGH. A concurrent reader
  // holding the destination open without FILE_SHARE_DELETE
  // makes the replace fail transiently with a sharing
  // violation; retry briefly (bounded) instead of failing
  // the commit (WIN-R6-DEFECT-003 follow-up: the concurrent
  // reader commit test exposed this on the real sync path).
  const std::wstring wide_from = stdfs::path(from).wstring();
  const std::wstring wide_to = stdfs::path(to).wstring();
  DWORD last_error = ERROR_SUCCESS;
  for (int attempt = 0; attempt < 50; ++attempt) {
    if (::MoveFileExW(wide_from.c_str(), wide_to.c_str(),
                      MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
      return ok_status();
    }
    last_error = ::GetLastError();
    if (last_error != ERROR_SHARING_VIOLATION && last_error != ERROR_ACCESS_DENIED) {
      break;
    }
    ::Sleep(10);
  }
  return io_error("rename failed (win32 error " + std::to_string(last_error) + "): " + from +
                      " -> " + to,
                  to);
#else
  std::error_code ec;
  stdfs::rename(stdfs::path(from), stdfs::path(to), ec);
  if (ec) {
    return io_error("rename failed: " + from + " -> " + to, to);
  }
  return ok_status();
#endif
}

Status sync_directory(const std::string& path) {
#if defined(__linux__)
  const int fd = ::open(path.c_str(), O_RDONLY | O_DIRECTORY);
  if (fd < 0) {
    return io_error("cannot open directory for fsync", path);
  }
  const int rc = ::fsync(fd);
  ::close(fd);
  if (rc != 0) {
    return io_error("directory fsync failed", path);
  }
#elif defined(_WIN32)
  // Windows equivalent of directory fsync: open the directory
  // handle (FILE_FLAG_BACKUP_SEMANTICS) and FlushFileBuffers so
  // entries created/renamed inside it are durable. A missing or
  // unopenable directory fails by name, matching the Linux
  // contract the commit chain depends on (WIN-R6-DEFECT-003:
  // the previous unconditional no-op success masked this).
  const std::wstring wide_path = stdfs::path(path).wstring();
  // CreateFileW with FILE_FLAG_BACKUP_SEMANTICS also opens
  // regular files; the contract is directory sync, so verify
  // the target is a directory first (Linux O_DIRECTORY parity).
  const DWORD attributes = ::GetFileAttributesW(wide_path.c_str());
  if (attributes == INVALID_FILE_ATTRIBUTES) {
    return io_error("cannot open directory for flush (win32 error " +
                        std::to_string(::GetLastError()) + ")",
                    path);
  }
  if ((attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
    return io_error("path is not a directory", path);
  }
  const HANDLE handle = ::CreateFileW(
      wide_path.c_str(), GENERIC_WRITE,
      FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
      OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
  if (handle == INVALID_HANDLE_VALUE) {
    return io_error("cannot open directory for flush (win32 error " +
                        std::to_string(::GetLastError()) + ")",
                    path);
  }
  const BOOL flushed = ::FlushFileBuffers(handle);
  const DWORD flush_error = flushed ? ERROR_SUCCESS : ::GetLastError();
  ::CloseHandle(handle);
  // Q-W3 (design default, pending GPT adjudication): file
  // systems without directory-flush semantics (e.g. FAT)
  // report ERROR_INVALID_FUNCTION; that maps to ok because
  // there is no directory metadata to flush. Every other
  // failure is a named IoError.
  if (!flushed && flush_error != ERROR_INVALID_FUNCTION) {
    return io_error("directory flush failed (win32 error " +
                        std::to_string(flush_error) + ")",
                    path);
  }
#else
  (void)path;  // no directory-sync primitive on this platform
#endif
  return ok_status();
}

std::string unique_temp_sibling_path(const std::string& path) {
  static std::atomic<std::uint64_t> counter{0};
  const std::uint64_t seq =
      counter.fetch_add(1, std::memory_order_relaxed) + 1;
  return path + "." + std::to_string(current_process_id()) + "." +
         std::to_string(seq) + ".tmp";
}

Status write_text_file_atomic(const std::string& path, const std::string& content) {
  return write_atomic_impl(path, content.data(), content.size());
}

Status write_binary_file_atomic(const std::string& path,
                                const std::vector<std::uint8_t>& content) {
  return write_atomic_impl(path, content.data(), content.size());
}

bool file_exists(const std::string& path) {
  std::error_code ec;
  return stdfs::is_regular_file(stdfs::path(path), ec);
}

bool directory_exists(const std::string& path) {
  std::error_code ec;
  return stdfs::is_directory(stdfs::path(path), ec);
}

Status ensure_directory(const std::string& path) {
  std::error_code ec;
  stdfs::create_directories(stdfs::path(path), ec);
  if (ec) {
    return io_error("cannot create directory", path);
  }
  return ok_status();
}

Result<std::vector<std::string>> list_directory(const std::string& path) {
  std::error_code ec;
  if (!stdfs::is_directory(stdfs::path(path), ec)) {
    return make_error(ErrorCode::NotFound, "not a directory: " + path);
  }
  std::vector<std::string> names;
  for (const auto& entry : stdfs::directory_iterator(stdfs::path(path), ec)) {
    names.push_back(entry.path().filename().string());
  }
  if (ec) {
    return io_error("directory iteration failed", path);
  }
  std::sort(names.begin(), names.end());
  return names;
}

Result<std::uint64_t> file_size(const std::string& path) {
  std::error_code ec;
  const auto size = stdfs::file_size(stdfs::path(path), ec);
  if (ec) {
    return io_error("cannot stat file", path);
  }
  return static_cast<std::uint64_t>(size);
}

Status remove_file(const std::string& path) {
  std::error_code ec;
  if (!stdfs::remove(stdfs::path(path), ec)) {
    return make_error(ErrorCode::NotFound, "cannot remove file: " + path);
  }
  return ok_status();
}

std::string join_path(const std::string& base, const std::string& child) {
  if (base.empty()) {
    return child;
  }
  return (stdfs::path(base) / stdfs::path(child)).string();
}

std::string file_name(const std::string& path) {
  return stdfs::path(path).filename().string();
}

std::string parent_path(const std::string& path) {
  return stdfs::path(path).parent_path().string();
}

namespace {
// B10-02 leak source fix: every make_temp_directory caller
// (34 sites, tests + physics benchmark scratch) relied on
// manual cleanup that mostly never happened. Register each
// created directory and remove it recursively at normal
// process exit. WF_KEEP_TEMP_DIRS=1 opts out (debugging).
std::mutex g_temp_mutex;
std::vector<std::string> g_temp_dirs;
bool g_temp_handler_installed = false;

void cleanup_temp_directories() {
  std::vector<std::string> dirs;
  {
    std::lock_guard<std::mutex> lock(g_temp_mutex);
    dirs.swap(g_temp_dirs);
  }
  for (const auto& dir : dirs) {
    std::error_code ec;
    stdfs::remove_all(stdfs::path(dir), ec);
  }
}

void register_temp_directory(const std::string& path) {
  // MSVC deprecates std::getenv (C4996, an error under /WX);
  // _dupenv_s has identical semantics here: keep iff the
  // variable is set and its first character is '1'.
#if defined(_MSC_VER)
  char* keep_buf = nullptr;
  std::size_t keep_len = 0;
  const bool keep = _dupenv_s(&keep_buf, &keep_len,
                              "WF_KEEP_TEMP_DIRS") == 0 &&
                    keep_buf != nullptr && keep_buf[0] == '1';
  std::free(keep_buf);
  if (keep) return;
#else
  const char* keep = std::getenv("WF_KEEP_TEMP_DIRS");
  if (keep != nullptr && keep[0] == '1') return;
#endif
  std::lock_guard<std::mutex> lock(g_temp_mutex);
  if (!g_temp_handler_installed) {
    std::atexit(cleanup_temp_directories);
    g_temp_handler_installed = true;
  }
  g_temp_dirs.push_back(path);
}
}  // namespace

void register_temp_path(const std::string& path) {
  register_temp_directory(path);
}

std::size_t temp_directories_registered() {
  std::lock_guard<std::mutex> lock(g_temp_mutex);
  return g_temp_dirs.size();
}

Result<std::string> make_temp_directory(const std::string& prefix) {
  std::error_code ec;
  const stdfs::path base = stdfs::temp_directory_path(ec);
  if (ec) {
    return io_error("cannot locate temp directory", "");
  }
  for (int attempt = 0; attempt < 100; ++attempt) {
    const stdfs::path candidate =
        base / (prefix + "_" + std::to_string(attempt) + "_" +
                std::to_string(static_cast<long long>(
                    std::chrono::steady_clock::now().time_since_epoch().count() % 1000000000)));
    if (stdfs::create_directory(candidate, ec)) {
      register_temp_directory(candidate.string());
      return candidate.string();
    }
  }
  return io_error("cannot create temp directory", base.string());
}

}  // namespace wf::fs
