#pragma once

// WEFTFORGE editor core: command stack with undo/redo and transactions
// (ADR-0007). Every document mutation in the editor goes through a
// Command so undo/redo, save consistency and future collaboration share
// one path. Commands capture their inverse data at apply time.

#include <memory>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/editor/document.h"

namespace wf::editor {

class Command {
 public:
  virtual ~Command() = default;
  virtual Status apply(EditorDocument& document) = 0;
  virtual Status revert(EditorDocument& document) = 0;
  virtual std::string label() const = 0;
};

// Creates an object; revert removes its subtree.
class CreateObjectCommand final : public Command {
 public:
  CreateObjectCommand(std::string name, ObjectId parent);
  Status apply(EditorDocument& document) override;
  Status revert(EditorDocument& document) override;
  std::string label() const override { return "Create " + name_; }
  ObjectId created_id() const { return created_id_; }

 private:
  std::string name_;
  ObjectId parent_;
  ObjectId created_id_ = kInvalidObjectId;
};

// Deletes an object subtree; revert re-inserts the snapshot.
class DeleteObjectCommand final : public Command {
 public:
  explicit DeleteObjectCommand(ObjectId id) : id_(id) {}
  Status apply(EditorDocument& document) override;
  Status revert(EditorDocument& document) override;
  std::string label() const override { return "Delete object"; }

 private:
  ObjectId id_;
  std::vector<SceneObject> snapshot_;
};

class RenameObjectCommand final : public Command {
 public:
  RenameObjectCommand(ObjectId id, std::string new_name);
  Status apply(EditorDocument& document) override;
  Status revert(EditorDocument& document) override;
  std::string label() const override { return "Rename object"; }

 private:
  ObjectId id_;
  std::string new_name_;
  std::string old_name_;
};

class ReparentObjectCommand final : public Command {
 public:
  ReparentObjectCommand(ObjectId id, ObjectId new_parent);
  Status apply(EditorDocument& document) override;
  Status revert(EditorDocument& document) override;
  std::string label() const override { return "Reparent object"; }

 private:
  ObjectId id_;
  ObjectId new_parent_;
  ObjectId old_parent_ = kInvalidObjectId;
};

class SetTransformCommand final : public Command {
 public:
  SetTransformCommand(ObjectId id, Transform transform);
  Status apply(EditorDocument& document) override;
  Status revert(EditorDocument& document) override;
  std::string label() const override { return "Set transform"; }

 private:
  ObjectId id_;
  Transform new_transform_;
  Transform old_transform_{};
};

class SetComponentsCommand final : public Command {
 public:
  SetComponentsCommand(ObjectId id, Components components);
  Status apply(EditorDocument& document) override;
  Status revert(EditorDocument& document) override;
  std::string label() const override { return "Set components"; }

 private:
  ObjectId id_;
  Components new_components_;
  Components old_components_;
};

class SetVisibilityCommand final : public Command {
 public:
  SetVisibilityCommand(ObjectId id, bool hidden, bool locked);
  Status apply(EditorDocument& document) override;
  Status revert(EditorDocument& document) override;
  std::string label() const override { return "Set visibility"; }

 private:
  ObjectId id_;
  bool new_hidden_;
  bool new_locked_;
  bool old_hidden_ = false;
  bool old_locked_ = false;
};

// Sets scene lights (directional + point pair) as one undoable edit.
class SetLightsCommand final : public Command {
 public:
  SetLightsCommand(DirectionalLightData directional, PointLightData point)
      : new_directional_(directional), new_point_(point) {}
  Status apply(EditorDocument& document) override;
  Status revert(EditorDocument& document) override;
  std::string label() const override { return "Set lights"; }

 private:
  DirectionalLightData new_directional_;
  PointLightData new_point_;
  DirectionalLightData old_directional_{};
  PointLightData old_point_{};
};

// Groups commands into one undoable unit. Apply runs in order and rolls
// back on failure; revert runs in reverse order.
class TransactionCommand final : public Command {
 public:
  explicit TransactionCommand(std::string label) : label_(std::move(label)) {}
  void add(std::unique_ptr<Command> command) { commands_.push_back(std::move(command)); }
  Status apply(EditorDocument& document) override;
  Status revert(EditorDocument& document) override;
  std::string label() const override { return label_; }

 private:
  std::string label_;
  std::vector<std::unique_ptr<Command>> commands_;
};

class CommandStack {
 public:
  // Applies the command; on success pushes it and clears the redo stack.
  Status execute(std::unique_ptr<Command> command, EditorDocument& document);
  Status undo(EditorDocument& document);
  Status redo(EditorDocument& document);
  bool can_undo() const { return !undo_stack_.empty(); }
  bool can_redo() const { return !redo_stack_.empty(); }
  std::string undo_label() const;
  std::string redo_label() const;
  void clear();

  // Introspection for the history panel and save-point tracking (M3-011).
  std::size_t undo_depth() const { return undo_stack_.size(); }
  std::size_t redo_depth() const { return redo_stack_.size(); }
  // Labels oldest-first (index 0 = first executed command).
  std::vector<std::string> undo_labels() const;
  // Labels in the order redo would apply them.
  std::vector<std::string> redo_labels() const;

  // Transaction grouping: commands executed between begin/end collapse
  // into one undo step. Nested transactions are rejected.
  Status begin_transaction(const std::string& label);
  Status end_transaction(EditorDocument& document);
  bool in_transaction() const { return transaction_ != nullptr; }

 private:
  std::vector<std::unique_ptr<Command>> undo_stack_;
  std::vector<std::unique_ptr<Command>> redo_stack_;
  std::unique_ptr<TransactionCommand> transaction_;
};

}  // namespace wf::editor
