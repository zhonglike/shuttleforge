#pragma once

// WEFTFORGE core: filesystem access with explicit errors.
//
// All file operations return Result/Status. Writes are atomic (write to a
// temporary sibling file, then rename) so a crash cannot leave a torn file
// behind. Paths use forward slashes; platform conversion is internal.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::fs {

Result<std::string> read_text_file(const std::string& path);
Result<std::vector<std::uint8_t>> read_binary_file(const std::string& path);

// Unique temporary sibling path for `path`:
// "<path>.<pid>.<counter>.tmp". A1 (2026-12-18): the fixed
// "<path>.tmp" name let concurrent writers to the same
// target (threads or processes) truncate each other's temp
// file mid-write. The pid separates processes, a process-
// wide atomic counter separates calls within a process,
// and the ".tmp" suffix is preserved so interrupted-save
// detection / garbage collection that scans for ".tmp"
// siblings keeps working unchanged. Uniqueness is naming
// only; callers still publish via rename.
std::string unique_temp_sibling_path(const std::string& path);

Status write_text_file_atomic(const std::string& path, const std::string& content);
Status write_binary_file_atomic(const std::string& path,
                                const std::vector<std::uint8_t>& content);

// Streaming binary writer for save transactions that must fsync a
// file before publishing it under a content-derived name
// (WF-M5-008 P2): create() truncates/creates the file (parent
// directories are created), write() appends bytes, sync() flushes
// and fsyncs, close() releases the handle. The caller renames the
// finished file into place with rename_file() and persists the
// directory entry with sync_directory().
class BinaryFileWriter {
 public:
  BinaryFileWriter() = default;
  BinaryFileWriter(const BinaryFileWriter&) = delete;
  BinaryFileWriter& operator=(const BinaryFileWriter&) = delete;
  BinaryFileWriter(BinaryFileWriter&& other) noexcept;
  BinaryFileWriter& operator=(BinaryFileWriter&& other) noexcept;
  ~BinaryFileWriter();

  static Result<BinaryFileWriter> create(const std::string& path);
  Status write(const std::uint8_t* data, std::size_t size);
  Status sync();
  Status close();
  std::uint64_t bytes_written() const { return bytes_written_; }
  bool is_open() const { return stream_ != nullptr; }

 private:
  struct Impl;
  // Stored as an opaque pointer so the header stays free of
  // <fstream>; ownership is unique (move-only).
  Impl* stream_ = nullptr;
  std::uint64_t bytes_written_ = 0;
  std::string path_;
};

// Atomically renames `from` onto `to` (same filesystem). Does not
// fsync; callers order sync() / sync_directory() explicitly.
Status rename_file(const std::string& from, const std::string& to);
// fsyncs a directory so entries created/renamed inside it are
// durable. Linux: open+fsync. Windows: CreateFileW with
// FILE_FLAG_BACKUP_SEMANTICS + FlushFileBuffers. Both fail by
// name (IoError) when the directory cannot be opened or the
// flush fails; callers treat failure as commit failure. Other
// platforms: no-op success (no directory-sync primitive).
Status sync_directory(const std::string& path);

bool file_exists(const std::string& path);
bool directory_exists(const std::string& path);
Status ensure_directory(const std::string& path);
Result<std::vector<std::string>> list_directory(const std::string& path);
Result<std::uint64_t> file_size(const std::string& path);
Status remove_file(const std::string& path);

std::string join_path(const std::string& base, const std::string& child);
std::string file_name(const std::string& path);
std::string parent_path(const std::string& path);

// Creates a unique temporary directory for tests/tools and returns its path.
// Lifecycle (B10-02): created directories are registered and removed
// recursively at normal process exit, so callers that never clean up do
// not leak into the shared temp root (562 dirs / 117.6 MB measured
// batch9). Set WF_KEEP_TEMP_DIRS=1 to keep them for debugging. A killed
// process cannot run the handler; tools/temp_governance.py remains the
// backstop for crash residue.
Result<std::string> make_temp_directory(const std::string& prefix);
// Register a derived temp path (sibling file/dir of a temp directory)
// for the same exit cleanup (B10-02: marker files, _case copies).
void register_temp_path(const std::string& path);
// Number of temp directories registered for exit cleanup (evidence/tests).
std::size_t temp_directories_registered();

}  // namespace wf::fs
