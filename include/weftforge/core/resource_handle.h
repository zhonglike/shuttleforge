#pragma once

// WEFTFORGE core: generational resource handles.
//
// Resources are referenced by (index, generation) handles instead of raw
// pointers. Releasing a resource bumps its slot generation, so a stale
// handle can never accidentally alias a new resource in the same slot.

#include <cstdint>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace wf {

template <typename T>
struct Handle {
  std::uint32_t index = std::numeric_limits<std::uint32_t>::max();
  std::uint32_t generation = 0;

  bool valid() const { return index != std::numeric_limits<std::uint32_t>::max(); }
  bool operator==(const Handle& other) const {
    return index == other.index && generation == other.generation;
  }
  bool operator!=(const Handle& other) const { return !(*this == other); }
};

template <typename T>
class HandleAllocator {
 public:
  Handle<T> create(T value) {
    std::uint32_t index;
    if (!free_.empty()) {
      index = free_.back();
      free_.pop_back();
    } else {
      index = static_cast<std::uint32_t>(slots_.size());
      slots_.emplace_back();
    }
    Slot& slot = slots_[index];
    slot.value = std::move(value);
    ++alive_;
    return Handle<T>{index, slot.generation};
  }

  T* get(Handle<T> handle) {
    Slot* slot = find_slot(handle);
    return slot == nullptr ? nullptr : &slot->value.value();
  }

  const T* get(Handle<T> handle) const {
    const Slot* slot = find_slot(handle);
    return slot == nullptr ? nullptr : &slot->value.value();
  }

  bool release(Handle<T> handle) {
    Slot* slot = find_slot(handle);
    if (slot == nullptr) {
      return false;
    }
    slot->value.reset();
    ++slot->generation;
    free_.push_back(handle.index);
    --alive_;
    return true;
  }

  std::size_t alive_count() const { return alive_; }
  std::size_t capacity() const { return slots_.size(); }

 private:
  struct Slot {
    std::optional<T> value;
    std::uint32_t generation = 1;
  };

  Slot* find_slot(Handle<T> handle) {
    if (!handle.valid() || handle.index >= slots_.size()) {
      return nullptr;
    }
    Slot& slot = slots_[handle.index];
    if (!slot.value.has_value() || slot.generation != handle.generation) {
      return nullptr;
    }
    return &slot;
  }

  const Slot* find_slot(Handle<T> handle) const {
    if (!handle.valid() || handle.index >= slots_.size()) {
      return nullptr;
    }
    const Slot& slot = slots_[handle.index];
    if (!slot.value.has_value() || slot.generation != handle.generation) {
      return nullptr;
    }
    return &slot;
  }

  std::vector<Slot> slots_;
  std::vector<std::uint32_t> free_;
  std::size_t alive_ = 0;
};

}  // namespace wf
