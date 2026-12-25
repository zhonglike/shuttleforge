#pragma once

// WEFTFORGE editor core: scene document persistence (ADR-0009).
//
// Versioned JSON scene documents + asset manifest. Load is all-or-nothing
// with explicit errors (corrupt data, duplicate IDs, dangling parents,
// missing/checksum-mismatched assets are named, never silently replaced).

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/editor/document.h"
#include "weftforge/editor/id.h"

namespace wf::editor {

constexpr std::uint32_t kSceneSchemaVersion = 1;
constexpr std::uint32_t kManifestSchemaVersion = 1;

enum class AssetKind { Mesh, Texture, Material, Other };

struct AssetRecord {
  AssetId id = kInvalidAssetId;
  std::string relative_path;  // relative to project root, forward slashes
  AssetKind kind = AssetKind::Other;
  std::string sha256_hex;     // full content hash
  std::uint64_t size_bytes = 0;
};

class AssetManifest {
 public:
  // Registers a file's content; identical content dedupes to the same ID.
  // The file is read and hashed; `relative_path` is stored as given.
  Result<AssetId> register_file(const std::string& project_root,
                                const std::string& relative_path, AssetKind kind);
  // Registers in-memory content (tests, generated assets).
  Result<AssetId> register_bytes(const std::string& relative_path, AssetKind kind,
                                 const void* data, std::size_t size);

  const AssetRecord* find(AssetId id) const;
  std::size_t size() const { return records_.size(); }
  const std::map<AssetId, AssetRecord>& records() const { return records_; }

  // Verifies one asset against the project root: exists + size + SHA-256.
  // Missing -> NotFound naming the asset; mismatch -> ChecksumMismatch.
  Status verify_asset(const std::string& project_root, AssetId id) const;
  // Resolves an asset to an absolute path after verification.
  Result<std::string> resolve_verified(const std::string& project_root, AssetId id) const;

  // Updates a record's relative path after verifying the file at the new
  // path has identical content (same SHA-256). Used by asset relocation
  // after a file move; identity never changes silently.
  Status update_path(const std::string& project_root, AssetId id,
                     const std::string& new_relative_path);

  std::string to_json() const;
  static Result<AssetManifest> from_json(const std::string& text);

 private:
  std::map<AssetId, AssetRecord> records_;
};

// Serializes a document to the ADR-0009 JSON form.
std::string document_to_json(const EditorDocument& document);

// SHA-256 hex of the canonical document JSON. Stable across save/reopen
// and undo/redo cycles; used for save-point and consistency checks.
std::string document_content_hash(const EditorDocument& document);

// Parses a document. Validates structure (ADR-0009 error policy) but does
// not touch the filesystem; asset verification is separate (below).
Result<EditorDocument> document_from_json(const std::string& text);

// Verifies every asset referenced by the document against the manifest
// and the project files. First failure wins and names the asset.
Status verify_document_assets(const EditorDocument& document, const AssetManifest& manifest,
                              const std::string& project_root);

// Atomic save (tmp + fsync + rename + dir fsync via core filesystem).
// Manifest is written before the scene document when both are saved.
Status save_manifest(const AssetManifest& manifest, const std::string& project_root);
Status save_document(const EditorDocument& document, const std::string& project_root,
                     const std::string& scene_file_name);
Result<AssetManifest> load_manifest(const std::string& project_root);
Result<EditorDocument> load_document(const std::string& project_root,
                                     const std::string& scene_file_name);

}  // namespace wf::editor
