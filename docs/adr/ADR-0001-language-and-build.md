# ADR-0001: Language and Build System

Status: ACCEPTED (M0, pending GPT ratification)
Date: 2026-12-08

## Decision

- Core language: **C++20** (stable, widely supported by GCC 13/Clang/MSVC).
- Build system: **CMake ≥ 3.24** with **Ninja** as the primary generator;
  Make/VS generators remain supported fallbacks.
- Structure: static core library (`weftforge_core`) + executables; explicit
  source lists (no globbing) so the build is auditable.
- Warnings: `-Wall -Wextra -Wpedantic` with `-Werror` by default on
  GCC/Clang (`/W4 /WX` on MSVC).

## Alternatives considered

- Rust: strong safety, but the graphics/editor ecosystem and team tooling
  for a Vulkan-first engine are more mature in C++; FFI boundaries would
  dominate. Rejected for the core; may be used for standalone tools later.
- C++23: GCC 13 support is partial; C++20 is the safe common denominator.
- Meson/Bazel: capable, but CMake has the broadest IDE/platform coverage
  for Windows/macOS targets.

## Consequences

- All code must compile warning-free under the project flags.
- Generated headers (build info) go to the build tree, never the source tree.
