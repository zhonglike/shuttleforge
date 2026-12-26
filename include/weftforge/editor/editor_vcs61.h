#pragma once

// Shuttleforge editor step 11 (sixty-first cut,
// 2026-12-26): version-control panel, data layer.
// Working-tree entries (path, status, staged flag,
// added/deleted line counts, rename/copy origin,
// conflict kind) and the current branch with ahead /
// behind counts are validated field by field; every
// illegal combination is refused by name with the
// path and the offending field, never repaired
// silently. Panel mutations are transactional: a
// refused add/update/remove/resolve leaves the
// document untouched. Diff and status summaries are
// computed deterministically from the stored entries.
// Header-only; real-window panel rendering and real
// git execution NOT_VERIFIED. Nothing here runs git,
// touches a repository, or reads the filesystem: the
// caller feeds status data in.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace wf::editor::vcs61 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealGitVerified = false;
inline constexpr std::size_t kMaxEntries = 65536;
inline constexpr std::size_t kMaxPathLength = 512;
inline constexpr std::size_t kMaxBranchLength = 128;
inline constexpr std::uint32_t kMaxLineCount = 100000000;
inline constexpr std::uint32_t kMaxAheadBehind = 1000000;

enum class FileStatus {
  Unmodified,
  Modified,
  Added,
  Deleted,
  Renamed,
  Copied,
  Untracked,
  Ignored,
  Conflicted,
  TypeChanged,
};

inline constexpr std::size_t kFileStatusCount = 10;

inline const char* file_status_name(FileStatus status) {
  switch (status) {
    case FileStatus::Unmodified: return "unmodified";
    case FileStatus::Modified: return "modified";
    case FileStatus::Added: return "added";
    case FileStatus::Deleted: return "deleted";
    case FileStatus::Renamed: return "renamed";
    case FileStatus::Copied: return "copied";
    case FileStatus::Untracked: return "untracked";
    case FileStatus::Ignored: return "ignored";
    case FileStatus::Conflicted: return "conflicted";
    case FileStatus::TypeChanged: return "type-changed";
  }
  return "?";
}

enum class ConflictKind {
  None,
  BothModified,
  BothAdded,
  BothDeleted,
  DeletedByUs,
  DeletedByThem,
  AddedByUs,
  AddedByThem,
};

inline const char* conflict_kind_name(ConflictKind kind) {
  switch (kind) {
    case ConflictKind::None: return "none";
    case ConflictKind::BothModified: return "both-modified";
    case ConflictKind::BothAdded: return "both-added";
    case ConflictKind::BothDeleted: return "both-deleted";
    case ConflictKind::DeletedByUs: return "deleted-by-us";
    case ConflictKind::DeletedByThem: return "deleted-by-them";
    case ConflictKind::AddedByUs: return "added-by-us";
    case ConflictKind::AddedByThem: return "added-by-them";
  }
  return "?";
}

struct VcsEntry {
  // Repository-relative path, forward slashes.
  std::string path;
  FileStatus status = FileStatus::Unmodified;
  // Staged for the next commit. Untracked / ignored /
  // unmodified entries can never be staged.
  bool staged = false;
  std::uint32_t additions = 0;
  std::uint32_t deletions = 0;
  // Origin path; required for Renamed/Copied, must be
  // empty for every other status.
  std::string old_path;
  // Required (not None) exactly when Conflicted.
  ConflictKind conflict = ConflictKind::None;
  bool operator==(const VcsEntry& o) const {
    return path == o.path && status == o.status &&
           staged == o.staged && additions == o.additions &&
           deletions == o.deletions && old_path == o.old_path &&
           conflict == o.conflict;
  }
};

struct VcsPanel {
  // Empty branch means detached HEAD.
  std::string branch;
  std::uint32_t ahead = 0;
  std::uint32_t behind = 0;
  std::vector<VcsEntry> entries;
  const VcsEntry* find_entry(const std::string& path) const {
    for (const VcsEntry& entry : entries)
      if (entry.path == path) return &entry;
    return nullptr;
  }
  bool detached() const { return branch.empty(); }
  bool operator==(const VcsPanel& o) const {
    return branch == o.branch && ahead == o.ahead &&
           behind == o.behind && entries == o.entries;
  }
};

namespace detail {
// Repository-relative path: forward slashes, no
// leading slash or drive, no "." or ".." segments, no
// empty segments, no backslashes, no trailing slash.
inline bool valid_relative_path(const std::string& path) {
  if (path.empty() || path.size() > kMaxPathLength)
    return false;
  if (path.front() == '/' || path.back() == '/') return false;
  if (path.size() >= 2 && path[1] == ':') return false;
  std::size_t begin = 0;
  while (begin <= path.size()) {
    const std::size_t slash = path.find('/', begin);
    const std::size_t end = slash == std::string::npos
                                ? path.size()
                                : slash;
    const std::string segment =
        path.substr(begin, end - begin);
    if (segment.empty() || segment == "." || segment == "..")
      return false;
    for (char c : segment) {
      const bool ok = (c >= 'a' && c <= 'z') ||
                      (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_' ||
                      c == '-' || c == '.';
      if (!ok) return false;
    }
    if (slash == std::string::npos) break;
    begin = slash + 1;
  }
  return true;
}
// Git-branch-shaped name (subset of git check-ref-
// format): no spaces or ~ ^ : ? * [ \, no "..", no
// leading/trailing slash or dot, no ".lock" suffix,
// no "@{", not exactly "@", no leading dash.
inline bool valid_branch_name(const std::string& branch) {
  if (branch.empty() || branch.size() > kMaxBranchLength)
    return false;
  if (branch == "@" || branch.front() == '-' ||
      branch.front() == '/' || branch.back() == '/' ||
      branch.front() == '.' || branch.back() == '.')
    return false;
  if (branch.find("..") != std::string::npos ||
      branch.find("@{") != std::string::npos ||
      branch.find("//") != std::string::npos)
    return false;
  if (branch.size() >= 5 &&
      branch.compare(branch.size() - 5, 5, ".lock") == 0)
    return false;
  for (char c : branch) {
    if (c <= ' ' || c == '~' || c == '^' || c == ':' ||
        c == '?' || c == '*' || c == '[' || c == '\\')
      return false;
  }
  return true;
}
}  // namespace detail

inline std::string validate_entry(const VcsEntry& entry) {
  if (!detail::valid_relative_path(entry.path))
    return "VcsPathInvalid:path=" + entry.path;
  const std::string where = "path=" + entry.path;
  if (entry.additions > kMaxLineCount)
    return "VcsAdditionsOutOfRange:" + where +
           ":additions=" + std::to_string(entry.additions) +
           ":max=" + std::to_string(kMaxLineCount);
  if (entry.deletions > kMaxLineCount)
    return "VcsDeletionsOutOfRange:" + where +
           ":deletions=" + std::to_string(entry.deletions) +
           ":max=" + std::to_string(kMaxLineCount);
  const bool needs_old_path =
      entry.status == FileStatus::Renamed ||
      entry.status == FileStatus::Copied;
  if (needs_old_path) {
    if (!detail::valid_relative_path(entry.old_path))
      return "VcsOldPathInvalid:" + where +
             ":status=" + file_status_name(entry.status) +
             ":old_path=" + entry.old_path;
    if (entry.old_path == entry.path)
      return "VcsOldPathSame:" + where;
  } else if (!entry.old_path.empty()) {
    return "VcsOldPathUnexpected:" + where +
           ":status=" + file_status_name(entry.status) +
           ":old_path=" + entry.old_path;
  }
  if (entry.status == FileStatus::Conflicted) {
    if (entry.conflict == ConflictKind::None)
      return "VcsConflictKindMissing:" + where;
  } else if (entry.conflict != ConflictKind::None) {
    return "VcsConflictKindUnexpected:" + where +
           ":status=" + file_status_name(entry.status) +
           ":conflict=" + conflict_kind_name(entry.conflict);
  }
  switch (entry.status) {
    case FileStatus::Unmodified:
      if (entry.staged)
        return "VcsUnmodifiedStaged:" + where;
      if (entry.additions != 0 || entry.deletions != 0)
        return "VcsUnmodifiedDiffNonZero:" + where +
               ":additions=" +
               std::to_string(entry.additions) +
               ":deletions=" +
               std::to_string(entry.deletions);
      break;
    case FileStatus::Untracked:
      if (entry.staged)
        return "VcsUntrackedStaged:" + where;
      break;
    case FileStatus::Ignored:
      if (entry.staged)
        return "VcsIgnoredStaged:" + where;
      if (entry.additions != 0 || entry.deletions != 0)
        return "VcsIgnoredDiffNonZero:" + where;
      break;
    case FileStatus::Added:
      if (entry.deletions != 0)
        return "VcsAddedDeletionsNonZero:" + where +
               ":deletions=" +
               std::to_string(entry.deletions);
      break;
    case FileStatus::Deleted:
      if (entry.additions != 0)
        return "VcsDeletedAdditionsNonZero:" + where +
               ":additions=" +
               std::to_string(entry.additions);
      break;
    default:
      break;
  }
  return "";
}

// Whole-panel validation: entry cap, branch shape,
// ahead/behind caps, every entry, duplicate paths,
// and a rename/copy origin that is also a live entry
// path (the origin is gone or, for copies, would be
// double-reported).
inline std::string validate_panel(const VcsPanel& panel) {
  if (panel.entries.size() > kMaxEntries)
    return "VcsEntryCountInvalid:count=" +
           std::to_string(panel.entries.size()) + ":max=" +
           std::to_string(kMaxEntries);
  if (!panel.branch.empty() &&
      !detail::valid_branch_name(panel.branch))
    return "VcsBranchInvalid:branch=" + panel.branch;
  if (panel.ahead > kMaxAheadBehind)
    return "VcsAheadOutOfRange:ahead=" +
           std::to_string(panel.ahead) + ":max=" +
           std::to_string(kMaxAheadBehind);
  if (panel.behind > kMaxAheadBehind)
    return "VcsBehindOutOfRange:behind=" +
           std::to_string(panel.behind) + ":max=" +
           std::to_string(kMaxAheadBehind);
  for (std::size_t i = 0; i < panel.entries.size(); ++i) {
    const VcsEntry& entry = panel.entries[i];
    const std::string err = validate_entry(entry);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.entries.size();
         ++j) {
      if (panel.entries[j].path == entry.path)
        return "VcsPathDuplicate:path=" + entry.path;
      if (!entry.old_path.empty() &&
          panel.entries[j].path == entry.old_path)
        return "VcsOldPathStillPresent:path=" + entry.path +
               ":old_path=" + entry.old_path;
      if (!panel.entries[j].old_path.empty() &&
          panel.entries[j].old_path == entry.path)
        return "VcsOldPathStillPresent:path=" +
               panel.entries[j].path +
               ":old_path=" + panel.entries[j].old_path;
    }
  }
  return "";
}

// Transactional mutations: validate the would-be panel
// first; on refusal the document is left untouched.
inline std::string add_entry(VcsPanel* panel,
                             const VcsEntry& entry) {
  VcsPanel next = *panel;
  next.entries.push_back(entry);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_entry(VcsPanel* panel,
                                const VcsEntry& entry) {
  VcsPanel next = *panel;
  bool found = false;
  for (VcsEntry& existing : next.entries)
    if (existing.path == entry.path) {
      existing = entry;
      found = true;
    }
  if (!found) return "VcsPathUnknown:path=" + entry.path;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_entry(VcsPanel* panel,
                                const std::string& path) {
  if (panel->find_entry(path) == nullptr)
    return "VcsPathUnknown:path=" + path;
  VcsPanel next = *panel;
  std::vector<VcsEntry> kept;
  for (const VcsEntry& entry : next.entries)
    if (entry.path != path) kept.push_back(entry);
  next.entries = kept;
  *panel = next;
  return "";
}
// Stage / unstage one entry. Staging an entry whose
// status forbids it (untracked, ignored, unmodified)
// is refused by the same named validation.
inline std::string set_staged(VcsPanel* panel,
                              const std::string& path,
                              bool staged) {
  const VcsEntry* existing = panel->find_entry(path);
  if (existing == nullptr)
    return "VcsPathUnknown:path=" + path;
  VcsEntry edited = *existing;
  edited.staged = staged;
  return update_entry(panel, edited);
}
// Mark a conflict resolved: the entry becomes a staged
// modification with no conflict kind. Resolving a
// non-conflicted entry is refused by name.
inline std::string mark_resolved(VcsPanel* panel,
                                 const std::string& path) {
  const VcsEntry* existing = panel->find_entry(path);
  if (existing == nullptr)
    return "VcsPathUnknown:path=" + path;
  if (existing->status != FileStatus::Conflicted)
    return "VcsNotConflicted:path=" + path +
           ":status=" + file_status_name(existing->status);
  VcsEntry edited = *existing;
  edited.status = FileStatus::Modified;
  edited.conflict = ConflictKind::None;
  edited.staged = true;
  return update_entry(panel, edited);
}
inline std::string set_branch(VcsPanel* panel,
                              const std::string& branch,
                              std::uint32_t ahead,
                              std::uint32_t behind) {
  VcsPanel next = *panel;
  next.branch = branch;
  next.ahead = ahead;
  next.behind = behind;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

// ---- summaries --------------------------------------------------

struct DiffSummary {
  std::size_t total_entries = 0;
  // Count per status, indexed by FileStatus value.
  std::size_t by_status[kFileStatusCount] = {};
  std::size_t staged = 0;
  // Entries that make the tree dirty: anything except
  // Unmodified and Ignored.
  std::size_t dirty = 0;
  std::uint64_t additions = 0;
  std::uint64_t deletions = 0;
  std::uint64_t staged_additions = 0;
  std::uint64_t staged_deletions = 0;
  // Conflicted paths, sorted for deterministic display.
  std::vector<std::string> conflicted_paths;
  bool clean() const { return dirty == 0; }
  std::size_t count(FileStatus status) const {
    return by_status[static_cast<std::size_t>(status)];
  }
};

inline DiffSummary diff_summary(const VcsPanel& panel) {
  DiffSummary summary;
  summary.total_entries = panel.entries.size();
  for (const VcsEntry& entry : panel.entries) {
    summary.by_status[static_cast<std::size_t>(entry.status)]++;
    if (entry.status != FileStatus::Unmodified &&
        entry.status != FileStatus::Ignored)
      ++summary.dirty;
    summary.additions += entry.additions;
    summary.deletions += entry.deletions;
    if (entry.staged) {
      ++summary.staged;
      summary.staged_additions += entry.additions;
      summary.staged_deletions += entry.deletions;
    }
    if (entry.status == FileStatus::Conflicted)
      summary.conflicted_paths.push_back(entry.path);
  }
  std::sort(summary.conflicted_paths.begin(),
            summary.conflicted_paths.end());
  return summary;
}

// Commit readiness gate. Refused by name, in order:
// invalid panel, unresolved conflicts (paths listed),
// detached HEAD, nothing staged.
inline std::string commit_readiness(const VcsPanel& panel) {
  const std::string err = validate_panel(panel);
  if (!err.empty()) return err;
  const DiffSummary summary = diff_summary(panel);
  if (!summary.conflicted_paths.empty()) {
    std::string paths;
    for (std::size_t i = 0;
         i < summary.conflicted_paths.size(); ++i) {
      if (i > 0) paths += ",";
      paths += summary.conflicted_paths[i];
    }
    return "VcsConflictsUnresolved:paths=" + paths;
  }
  if (panel.detached()) return "VcsDetachedHead";
  if (summary.staged == 0)
    return "VcsNothingStaged:branch=" + panel.branch;
  return "";
}

inline std::string describe_panel(const VcsPanel& panel) {
  const DiffSummary summary = diff_summary(panel);
  return "VcsPanel branch=" +
         (panel.detached() ? std::string("detached")
                           : panel.branch) +
         " ahead=" + std::to_string(panel.ahead) +
         " behind=" + std::to_string(panel.behind) +
         " entries=" + std::to_string(summary.total_entries) +
         " dirty=" + std::to_string(summary.dirty) +
         " staged=" + std::to_string(summary.staged) +
         " conflicted=" +
         std::to_string(summary.conflicted_paths.size()) +
         " additions=" + std::to_string(summary.additions) +
         " deletions=" + std::to_string(summary.deletions) +
         " real_window=NOT_VERIFIED"
         " real_git=NOT_VERIFIED";
}

}  // namespace wf::editor::vcs61
