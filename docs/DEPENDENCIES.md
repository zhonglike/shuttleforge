# WEFTFORGE Dependencies & License Ledger (SBOM)

Policy (ADR-0004): official release packages only; every dependency records
source, version, SHA-256, license and platform support before use; every
dependency sits behind an adapter layer. Model weights, training data,
samples and assets are licensed separately from code and recorded
separately.

## Runtime dependencies

| Dependency | Version | Source | SHA-256 | License | Platforms | Status |
|---|---|---|---|---|---|---|
| (none external) | — | — | — | — | — | Engine runtime remains external-dependency-free (C++20 stdlib + OS APIs); first-party AICL below |
| AICL runtime (owner's language, vendored) | 0.2.8, commit e85b127 | Owner repo `aicl` src/ (main.cpp excluded), vendored `third_party/aicl/` 2026-12-25 | Per-file table in `third_party/aicl/README.md` (upstream + WF-A1 patched aicl.hpp/vm.cpp) | **MIT** (© 2026 zhonglike; AICL not yet migrated to MITNC — deferred on its release line, vendored copy follows MIT until re-vendored) | All (C++20) | Adopted A1 2026-12-25 behind `WF_ENABLE_AICL` (default ON) + `IAiclInterpreter` bridge; sandbox: worker-thread timeout w/ VM cancel flag, file/IMPORT whitelist, dangerous builtins named-denied. Spec `docs/design/AICL_SUPPORT_SPEC.md` |

## Test-only dependencies

| Dependency | Version | Source | SHA-256 | License | Platforms | Status |
|---|---|---|---|---|---|---|
| Catch2 (amalgamated) | 3.7.1 | github.com/catchorg/Catch2 releases | hpp `91d47e2d…a159b`, cpp `450fc5f2…db9ba` | BSL-1.0 | All | Adopted M1 (ADR-0005); test targets only, never shipped in games |

## Build-time toolchain (verified 2026-12-08, Ubuntu 24.04.5 LTS x86_64)

| Tool | Version | Source | License | Notes |
|---|---|---|---|---|
| GCC (g++) | 13.3.0 | Ubuntu noble | GPL-3.0 (compiler) | Primary compiler |
| CMake | 3.28.3 | Ubuntu noble | BSD-3-Clause | Build generator |
| Ninja | 1.11.1 | Ubuntu noble `ninja-build` | Apache-2.0 | Installed during M0 |
| GNU Make | 4.3 | Ubuntu noble | GPL-3.0 | Fallback generator |
| Git | 2.43.0 | Ubuntu noble | GPL-2.0 | Version control |
| Python | 3.12.3 | Ubuntu noble | PSF-2.0 | Tools (audit/state scripts) |
| Vulkan loader runtime | libvulkan.so.1 present | Ubuntu noble | Apache-2.0 | Headers/tools not yet installed |

## Planned dependency evaluations (not yet adopted)

| Candidate | Purpose | License (to re-verify at adoption) | Milestone |
|---|---|---|---|
| Vulkan-Headers / libvulkan-dev 1.3.275 | Graphics API | Apache-2.0 | M2 |
| mesa-vulkan-drivers (lavapipe) | Headless Vulkan device for CI | MIT/X11 | M2 |
| ~~Catch2 or GoogleTest~~ | ~~Test framework upgrade~~ | — | Decided M1: Catch2 adopted (ADR-0005) |
| SQLite | World persistence candidate | Public domain | M4 (ADR-0006) |
| glTF loader (e.g. cgltf/tinygltf) | Model import | MIT | M2 |
| OpenUSD | Asset exchange | Apache-2.0 (modified) | M3+ |
| Qt 6 | Editor UI candidate | LGPL-3.0/commercial | M3 |
| Physics engine (Jolt/Bullet/custom) | Rigid body physics | MIT / zlib | M5 |
| Apex Neural Rendering (ANR FG) core | Frame-generation candidate backend (WF-M6-CANDIDATE-ANR-001, watchlist) | **Unpublished — closed-source binary, no source, no license text (license tier C until proven otherwise)** | M6 (re-evaluate at design phase) |
| miniaudio 0.11.26 | M7 audio backend candidate (WF-M7-005/Q14) | MIT-0 / public domain | M7 D1-D6 evaluation only (WF-M7-BATCH3-REVIEW-001): pinned commit 877ea4a7, SHA-256 6b376c7f...c3e0e measured; D2 isolated prototype tools/audio_prototype/; NOT adopted, not vendored, Null backend retained (docs/design/M7_AUDIO_BACKEND_D1_D2.md) |
| stb_vorbis v1.25 | Ogg Vorbis decode candidate | Public domain / MIT | Registered separately, pinned commit 21866938, SHA-256 97a8febc...b764 measured; prototype evaluation pending; NOT adopted |
| OptiScaler | ANR's current injector host (tracked separately from the ANR core) | GPL-3.0 | M6 (only if ANR evaluation proceeds) |

No candidate above is adopted until its ADR evaluation completes with a
pinned official release, recorded SHA-256 and an adapter design.

ANR tracking note (2026-12-08, GPT technical candidate review PASS
WITH ACTIONS, `docs/reviews/M6_ANR_CANDIDATE_REVIEW.md`): ANR FG is
**not adopted and not integrated** — watchlist/observation only, no
binaries in the repository, no SDK binding. The ANR core and
OptiScaler are separate license subjects and are reviewed separately;
"Beta is free / downloadable from GitHub" does not substitute for
authorization. Production integration requires the full WF-ANR-EVAL
gate (E01–E08) including license tier A, or tier B with explicit
commercial authorization + SDK distribution rights + stable ABI/API +
supply-chain proof + security review (isolated optional backend only);
tier C forbids production integration. Vendor performance figures are
leads, not VERIFIED evidence. ANR SR/RR are unreleased and are not
tracked as candidates.

## Engine license

This public snapshot of Shuttleforge (formerly WEFTFORGE) is distributed
under MITNC-1.1 (MIT + NO CLAUDE, see `LICENSE` in the repository root):
source-available, not an OSI open-source license, and no rights are
granted to Anthropic/Claude or other Excluded Parties as defined in the
license text. Third-party dependency and asset licenses in this ledger
(including vendored AICL under MIT) are unchanged and remain under
their own terms.

## M2 additions (2026-12-08)

| Dependency | Version | Source | SHA-256 | License | Use |
|---|---|---|---|---|---|
| Vulkan headers/loader (system) | 1.3.275 (Ubuntu pkg libvulkan-dev) | Ubuntu apt | system package | Apache-2.0 (headers) | RHI backend |
| Mesa lavapipe (system) | Mesa 25.2.8 (mesa-vulkan-drivers) | Ubuntu apt | system package | MIT | Software Vulkan device for functional verification |
| glslangValidator (system) | 15.1.0 (glslang-tools) | Ubuntu apt | system package | BSD-3-Clause | GLSL -> SPIR-V at build time |
| Vulkan validation layers (system) | 1.3.275 (vulkan-validationlayers) | Ubuntu apt | system package | Apache-2.0 | Test-time validation |
| libX11 (system, optional) | 1.8.7 (libx11-dev) | Ubuntu apt | system package | MIT/X11 | X11 window backend |
| nlohmann/json | 3.11.3 single header | github.com/nlohmann/json releases | 9bea4c8066ef4a1c206b2be5a36302f8926f7fdc6087af5d20b417d0cf103ea6 | MIT | glTF JSON parsing (adapter in assets/) |
| stb_image | master snapshot 2026-12-08 | github.com/nothings/stb | dfc2aadda6295f67f677587773f25e5bf8c8ad427ed0db7c518525c91e72e020 | Public domain / MIT | Image decode (adapter in assets/) |
| stb_image_write | master snapshot 2026-12-08 | github.com/nothings/stb | 5d89edc8bffd848f3e138b2a1dbec67aadbed591894bde16ade7c83dc233af9b | Public domain / MIT | PNG screenshots |

## M3 additions (2026-12-08)

| Dependency | Version | Source | SHA-256 | License | Use |
|---|---|---|---|---|---|
| Dear ImGui (core sources only, **docking branch**) | 1.91.9b-docking | github.com/ocornut/imgui tag v1.91.9b-docking (codeload tarball `466fdef9b18de15f0bb6e288e3d00ffa3d82200ec458ce5e4f724a161d9528a5`, fetched 2026-12-26, fifty-second cut; replaces main-branch v1.91.9b tarball `8e1bbc76…ffdb`, same 11 core files overwritten in place, zero files deleted/added) | imgui.cpp `2faf54df…084`, imgui.h `ea876e47…7c7`, imgui_draw.cpp `8823f49f…997`, imgui_tables.cpp `4ea380fa…fbc28`, imgui_widgets.cpp `215eae58…70841f992f7701b9fbda4dbc`, imgui_internal.h `b6a9b400…569`, imconfig.h `0884061c…7594`, imstb_rectpack.h `2efa3d5f…0972`, imstb_textedit.h `77010e49…804`, imstb_truetype.h `87f08919…7ffce`, LICENSE.txt `c80c5789…bf` | MIT (Copyright (c) 2014-2025 Omar Cornut; LICENSE.txt vendored) | Native editor UI with real DockSpace docking (ADR-0008); editor targets only, never linked into game builds; rendered through engine RHI by an editor-side adapter |

## Test assets (not engine runtime dependencies)

| Asset | Source | SHA-256 | License |
|---|---|---|---|
| DamagedHelmet.glb (3,773,916 B) | KhronosGroup/glTF-Sample-Assets | a1e3b04de97b11de564ce6e53b95f02954a297f0008183ac63a4f5974f6b32d8 | CC BY 4.0 (model by theblueturtle_, glTF conversion by Khronos) — used for tests/demos with attribution, not shipped in games |

## X3 MoltenVK registration (2026-12-26, ninety-seventh cut B group) — registered, NOT adopted

Registration only: **not downloaded, not vendored, not linked, not run**
on any Mac. This entry exists so the dependency is recorded (source /
pinned version / license / acquisition route) *before* any introduction,
per ADR-0004 and `docs/design/METAL_COMPATIBILITY.md` §3. Mac truth is
**NOT_VERIFIED** until the owner approves a fetch and it is built and run
on a real Mac (X3 acceptance in `docs/design/MAC_XCODE_METAL_PLAN.md`:
surface + swapchain + one presented frame with capture).

| Field | Registered value |
|---|---|
| Dependency | MoltenVK — Vulkan-over-Metal translation layer (short-term macOS/iOS route; existing Vulkan path unchanged) |
| Source | KhronosGroup/MoltenVK on GitHub (official repository and releases) |
| Pinned version | **v1.2.11** — registration is the authority, but the preparation VM has **not downloaded or verified it**: at fetch time on the Mac, first confirm this release and its macOS asset name actually exist on the releases page; if superseded or absent, amend this registration *before* fetching anything |
| SHA-256 | **待获取时记录** (to be recorded at fetch time) — nothing has been downloaded, so no SHA exists yet and none may be invented; the fetch script prints the tarball SHA-256 and this table must be backfilled (tarball + `libMoltenVK.dylib`) before first use counts as adoption |
| License | Apache-2.0 (re-verify against the LICENSE text inside the fetched package at adoption) |
| Platforms | macOS (this registration); iOS/tvOS same upstream, separate registration when scoped |
| Status | Registered only. CMake `WF_ENABLE_MOLTENVK` defaults OFF, APPLE-only local lookup, named `WF_MOLTENVK_NOT_FOUND` warning when absent, **no auto-download and no FetchContent** (zero budget; any download needs the owner's nod). Carrier 0/4, template 0/7, READY NONE, real GPU NOT_VERIFIED unchanged |

Acquisition routes (pick at fetch time, record the actual one + version):

1. **Primary: official release tarball** for the pinned v1.2.11 from
   KhronosGroup/MoltenVK releases — version-pinnable and SHA-recordable.
   Gated entry point `tools/mac-xcode/moltenvk/check_moltenvk.sh --fetch
   --owner-approved` (refuses by name without the approval flag; lands in
   gitignored `third_party/moltenvk-local/`, never committed). Asset name
   must be confirmed on the release page first.
2. **Alternative: Homebrew** `brew install molten-vk` — quickest on a Mac,
   but the formula version may drift from the v1.2.11 pin; if used, record
   the actual installed version here and treat the drift as a registration
   amendment, not a silent substitution.
3. **Last resort: source build** from the KhronosGroup/MoltenVK repository
   (dependency fetch + macOS build) — heavy, only if release/Homebrew
   routes fail; commit hash then becomes the pin.

Companion pieces (separate subjects, not bundled into this registration):
Vulkan headers/loader still come from `find_package(Vulkan)` — on macOS
that means the LunarG Vulkan SDK or Homebrew `vulkan-headers` /
`vulkan-loader`; MoltenVK does not replace the header source. Package
layout (dylib / headers / ICD JSON paths) is to be confirmed against the
fetched archive, not assumed.

Relation to the long-term route: MoltenVK is the **short-term transition**
and early-distribution/evidence channel. The long-term route is the
**原生 Metal RHI 后端** (X4 in the Mac/Xcode/Metal plan; design in
`docs/design/METAL_COMPATIBILITY.md` §4) for argument buffers, tile
shading and lower translation overhead. Once the native backend lands,
MoltenVK stays as comparison/fallback; this registration does not make
MoltenVK a permanent dependency, and no "Apple rendering supported" claim
may be made from registration alone.
