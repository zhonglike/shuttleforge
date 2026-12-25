# ADR-0003: Platform Priority and Abstraction

Status: ACCEPTED (M0, pending GPT ratification)
Date: 2026-12-08

## Decision

Platform order: **Ubuntu > Windows > macOS**.

- Ubuntu 24.04 x86_64 is the development and verification platform.
- Windows is the second target (MSVC + CMake, native window/input/RHI
  backend D3D12 reserved; Vulkan works on Windows first).
- macOS is a later compatibility target (Metal backend reserved).

All platform differences enter through `core/platform` and dedicated
platform modules. Feature availability is reported per platform
(SUPPORTED / EXPERIMENTAL / UNSUPPORTED); "cross-platform" never masks a
missing implementation. Compilation on a platform does not equal support:
support requires that platform's test evidence.
