#include "weftforge/core/result.h"

namespace wf {

const char* to_string(ErrorCode code) {
  switch (code) {
    case ErrorCode::Ok: return "Ok";
    case ErrorCode::InvalidArgument: return "InvalidArgument";
    case ErrorCode::NotFound: return "NotFound";
    case ErrorCode::IoError: return "IoError";
    case ErrorCode::ParseError: return "ParseError";
    case ErrorCode::Timeout: return "Timeout";
    case ErrorCode::OutOfRange: return "OutOfRange";
    case ErrorCode::AlreadyExists: return "AlreadyExists";
    case ErrorCode::NotInitialized: return "NotInitialized";
    case ErrorCode::DependencyMissing: return "DependencyMissing";
    case ErrorCode::ChecksumMismatch: return "ChecksumMismatch";
    case ErrorCode::Internal: return "Internal";
    case ErrorCode::ShutDown: return "ShutDown";
    case ErrorCode::AllocationFailed: return "AllocationFailed";
    case ErrorCode::Unavailable: return "Unavailable";
    case ErrorCode::CapacityExceeded: return "CapacityExceeded";
  }
  return "Unknown";
}

}  // namespace wf
