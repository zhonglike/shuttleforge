#include "weftforge/editor/commands.h"

#include <cmath>
#include <utility>

namespace wf::editor {

CreateObjectCommand::CreateObjectCommand(std::string name, ObjectId parent)
    : name_(std::move(name)), parent_(parent) {}

Status CreateObjectCommand::apply(EditorDocument& document) {
  if (created_id_.valid()) {
    // Redo path: re-insert with the original ID so references stay stable.
    SceneObject object;
    object.id = created_id_;
    object.name = name_;
    object.parent = parent_;
    return document.insert_object(object);
  }
  auto created = document.add_object(name_, parent_);
  if (!created.ok()) {
    return created.error();
  }
  created_id_ = created.value();
  return ok_status();
}

Status CreateObjectCommand::revert(EditorDocument& document) {
  auto removed = document.remove_subtree(created_id_);
  if (!removed.ok()) {
    return removed.error();
  }
  return ok_status();
}

Status DeleteObjectCommand::apply(EditorDocument& document) {
  auto removed = document.remove_subtree(id_);
  if (!removed.ok()) {
    return removed.error();
  }
  snapshot_ = std::move(removed.value());
  return ok_status();
}

Status DeleteObjectCommand::revert(EditorDocument& document) {
  // Snapshot is in parent-before-child order, so parents insert first.
  for (const SceneObject& object : snapshot_) {
    if (Status inserted = document.insert_object(object); !inserted.ok()) {
      return inserted;
    }
  }
  return ok_status();
}

RenameObjectCommand::RenameObjectCommand(ObjectId id, std::string new_name)
    : id_(id), new_name_(std::move(new_name)) {}

Status RenameObjectCommand::apply(EditorDocument& document) {
  const SceneObject* object = document.find(id_);
  if (object == nullptr) {
    return make_error(ErrorCode::NotFound, "object not found: " + id_.to_string());
  }
  old_name_ = object->name;
  return document.rename(id_, new_name_);
}

Status RenameObjectCommand::revert(EditorDocument& document) {
  return document.rename(id_, old_name_);
}

ReparentObjectCommand::ReparentObjectCommand(ObjectId id, ObjectId new_parent)
    : id_(id), new_parent_(new_parent) {}

Status ReparentObjectCommand::apply(EditorDocument& document) {
  const SceneObject* object = document.find(id_);
  if (object == nullptr) {
    return make_error(ErrorCode::NotFound, "object not found: " + id_.to_string());
  }
  old_parent_ = object->parent;
  return document.reparent(id_, new_parent_);
}

Status ReparentObjectCommand::revert(EditorDocument& document) {
  return document.reparent(id_, old_parent_);
}

SetTransformCommand::SetTransformCommand(ObjectId id, Transform transform)
    : id_(id), new_transform_(transform) {}

Status SetTransformCommand::apply(EditorDocument& document) {
  const SceneObject* object = document.find(id_);
  if (object == nullptr) {
    return make_error(ErrorCode::NotFound, "object not found: " + id_.to_string());
  }
  old_transform_ = object->transform;
  return document.set_transform(id_, new_transform_);
}

Status SetTransformCommand::revert(EditorDocument& document) {
  return document.set_transform(id_, old_transform_);
}

SetComponentsCommand::SetComponentsCommand(ObjectId id, Components components)
    : id_(id), new_components_(components) {}

Status SetComponentsCommand::apply(EditorDocument& document) {
  const SceneObject* object = document.find(id_);
  if (object == nullptr) {
    return make_error(ErrorCode::NotFound, "object not found: " + id_.to_string());
  }
  old_components_ = object->components;
  return document.set_components(id_, new_components_);
}

Status SetComponentsCommand::revert(EditorDocument& document) {
  return document.set_components(id_, old_components_);
}

SetVisibilityCommand::SetVisibilityCommand(ObjectId id, bool hidden, bool locked)
    : id_(id), new_hidden_(hidden), new_locked_(locked) {}

Status SetVisibilityCommand::apply(EditorDocument& document) {
  const SceneObject* object = document.find(id_);
  if (object == nullptr) {
    return make_error(ErrorCode::NotFound, "object not found: " + id_.to_string());
  }
  old_hidden_ = object->hidden;
  old_locked_ = object->locked;
  if (Status status = document.set_hidden(id_, new_hidden_); !status.ok()) {
    return status;
  }
  return document.set_locked(id_, new_locked_);
}

Status SetVisibilityCommand::revert(EditorDocument& document) {
  if (Status status = document.set_hidden(id_, old_hidden_); !status.ok()) {
    return status;
  }
  return document.set_locked(id_, old_locked_);
}

Status TransactionCommand::apply(EditorDocument& document) {
  std::size_t applied = 0;
  for (auto& command : commands_) {
    if (Status status = command->apply(document); !status.ok()) {
      for (std::size_t i = applied; i-- > 0;) {
        (void)commands_[i]->revert(document);
      }
      return status;
    }
    ++applied;
  }
  return ok_status();
}

Status TransactionCommand::revert(EditorDocument& document) {
  for (auto it = commands_.rbegin(); it != commands_.rend(); ++it) {
    if (Status status = (*it)->revert(document); !status.ok()) {
      return status;
    }
  }
  return ok_status();
}

Status CommandStack::execute(std::unique_ptr<Command> command, EditorDocument& document) {
  if (transaction_ != nullptr) {
    if (Status status = command->apply(document); !status.ok()) {
      return status;
    }
    transaction_->add(std::move(command));
    return ok_status();
  }
  if (Status status = command->apply(document); !status.ok()) {
    return status;
  }
  undo_stack_.push_back(std::move(command));
  redo_stack_.clear();
  return ok_status();
}

Status CommandStack::undo(EditorDocument& document) {
  if (transaction_ != nullptr) {
    return make_error(ErrorCode::InvalidArgument, "cannot undo inside a transaction");
  }
  if (undo_stack_.empty()) {
    return make_error(ErrorCode::NotFound, "nothing to undo");
  }
  std::unique_ptr<Command> command = std::move(undo_stack_.back());
  undo_stack_.pop_back();
  if (Status status = command->revert(document); !status.ok()) {
    undo_stack_.push_back(std::move(command));
    return status;
  }
  redo_stack_.push_back(std::move(command));
  return ok_status();
}

Status CommandStack::redo(EditorDocument& document) {
  if (transaction_ != nullptr) {
    return make_error(ErrorCode::InvalidArgument, "cannot redo inside a transaction");
  }
  if (redo_stack_.empty()) {
    return make_error(ErrorCode::NotFound, "nothing to redo");
  }
  std::unique_ptr<Command> command = std::move(redo_stack_.back());
  redo_stack_.pop_back();
  if (Status status = command->apply(document); !status.ok()) {
    redo_stack_.push_back(std::move(command));
    return status;
  }
  undo_stack_.push_back(std::move(command));
  return ok_status();
}

std::string CommandStack::undo_label() const {
  return undo_stack_.empty() ? std::string() : undo_stack_.back()->label();
}

std::string CommandStack::redo_label() const {
  return redo_stack_.empty() ? std::string() : redo_stack_.back()->label();
}

Status SetLightsCommand::apply(EditorDocument& document) {
  const auto finite3 = [](const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
  };
  if (!finite3(new_directional_.direction_to_light) || !finite3(new_directional_.color) ||
      !finite3(new_point_.position) || !finite3(new_point_.color) ||
      !std::isfinite(new_point_.intensity) || !std::isfinite(new_point_.range) ||
      new_point_.range <= 0.0f) {
    return make_error(ErrorCode::InvalidArgument, "light parameters must be finite, range > 0");
  }
  old_directional_ = document.directional_light();
  old_point_ = document.point_light();
  document.set_directional_light(new_directional_);
  document.set_point_light(new_point_);
  return ok_status();
}

Status SetLightsCommand::revert(EditorDocument& document) {
  document.set_directional_light(old_directional_);
  document.set_point_light(old_point_);
  return ok_status();
}

void CommandStack::clear() {
  undo_stack_.clear();
  redo_stack_.clear();
  transaction_.reset();
}

std::vector<std::string> CommandStack::undo_labels() const {
  std::vector<std::string> labels;
  labels.reserve(undo_stack_.size());
  for (const auto& command : undo_stack_) {
    labels.push_back(command->label());
  }
  return labels;
}

std::vector<std::string> CommandStack::redo_labels() const {
  std::vector<std::string> labels;
  labels.reserve(redo_stack_.size());
  for (auto it = redo_stack_.rbegin(); it != redo_stack_.rend(); ++it) {
    labels.push_back((*it)->label());
  }
  return labels;
}

Status CommandStack::begin_transaction(const std::string& label) {
  if (transaction_ != nullptr) {
    return make_error(ErrorCode::AlreadyExists, "a transaction is already open");
  }
  transaction_ = std::make_unique<TransactionCommand>(label);
  return ok_status();
}

Status CommandStack::end_transaction(EditorDocument& document) {
  (void)document;  // commands were applied incrementally by execute()
  if (transaction_ == nullptr) {
    return make_error(ErrorCode::NotFound, "no transaction is open");
  }
  undo_stack_.push_back(std::move(transaction_));
  redo_stack_.clear();
  return ok_status();
}

}  // namespace wf::editor
