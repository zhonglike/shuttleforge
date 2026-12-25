#pragma once

// WEFTFORGE core: explicit error handling.
//
// Every fallible engine operation returns Result<T> or Status instead of
// throwing across module boundaries or failing silently. Callers must check
// the result; errors carry a stable code plus a human-readable message.

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

namespace wf {

enum class ErrorCode : std::uint32_t {
  Ok = 0,
  InvalidArgument = 1,
  NotFound = 2,
  IoError = 3,
  ParseError = 4,
  Timeout = 5,
  OutOfRange = 6,
  AlreadyExists = 7,
  NotInitialized = 8,
  DependencyMissing = 9,
  ChecksumMismatch = 10,
  Internal = 11,
  ShutDown = 12,
  AllocationFailed = 13,
  Unavailable = 14,
  CapacityExceeded = 15,
};

const char* to_string(ErrorCode code);

struct Error {
  ErrorCode code = ErrorCode::Ok;
  std::string message;

  bool ok() const { return code == ErrorCode::Ok; }
};

inline Error make_error(ErrorCode code, std::string message) {
  return Error{code, std::move(message)};
}

template <typename T>
class Result {
 public:
  Result(T value) : value_(std::move(value)) {}       // NOLINT: implicit by design
  Result(Error error) : error_(std::move(error)) {}   // NOLINT: implicit by design

  bool ok() const { return value_.has_value(); }
  explicit operator bool() const { return ok(); }

  T& value() { return *value_; }
  const T& value() const { return *value_; }
  const Error& error() const { return error_; }

 private:
  std::optional<T> value_;
  Error error_;
};

template <>
class Result<void> {
 public:
  Result() = default;
  Result(Error error) : error_(std::move(error)) {}   // NOLINT: implicit by design

  bool ok() const { return error_.ok(); }
  explicit operator bool() const { return ok(); }
  const Error& error() const { return error_; }

 private:
  Error error_;
};

using Status = Result<void>;

inline Status ok_status() { return Status{}; }

}  // namespace wf
