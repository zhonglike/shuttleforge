# ADR-0002: Graphics — Vulkan-First RHI

Status: ACCEPTED (M0, pending GPT ratification)
Date: 2026-12-08

## Decision

- Rendering goes through a WEFTFORGE-owned **RHI** (Render Hardware
  Interface). **Vulkan** is the first backend (Ubuntu-first priority,
  explicit control, cross-platform). Direct3D 12 and Metal backends are
  reserved behind the same RHI.
- No rendering claim is made from compilation alone. M2 acceptance requires
  device enumeration evidence and rendered-frame evidence.
- Headless verification uses Mesa lavapipe (software Vulkan) where no GPU
  exists. Lavapipe proves functional correctness only; GPU performance is
  reported as NOT VERIFIED until measured on real hardware.

## Environment facts (2026-12-08)

- VM has no GPU (`/dev/dri` absent); `libvulkan.so.1` runtime present.
- `libvulkan-dev` 1.3.275, `vulkan-tools` and `mesa-vulkan-drivers`
  (lavapipe ICD) are available from Ubuntu noble and will be installed as
  the first M2 task (WF-M2-001), with versions/SHA-256 recorded then.

## Alternatives considered

- OpenGL: simpler start, but a dead end for modern GPU-driven rendering,
  compute and multi-threaded command recording. Rejected.
- Direct Vulkan calls without RHI: faster initially, locks out D3D12/Metal
  and complicates testing. Rejected.
- wgpu/WebGPU: attractive portability, but adds a large dependency and
  still targets a subset of Vulkan/D3D12 capability. Deferred; RHI keeps
  the option open.
