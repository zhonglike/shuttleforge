# Vendored AICL runtime (A1, 2026-12-25)

Source: owner's AICL repository (`~/workspace/aicl` at vendoring
time), version **0.2.8**, commit `e85b127`
("0.2.8: enumerate/pairwise/replicate stdlib, tests 80/80").
License: **MIT** (Copyright (c) 2026 zhonglike) — see `LICENSE`
in this directory, copied verbatim. AICL has **not** migrated to
MITNC yet (migration deferred on the AICL release line); the
vendored copy therefore ships under MIT, recorded truthfully in
`docs/DEPENDENCIES.md`. If AICL relicenses, this copy follows the
version it was taken from until re-vendored.

Vendored files (runtime only, `main.cpp` CLI excluded):
`aicl.hpp`, `util.cpp`, `lexer.cpp`, `parser.cpp`, `compiler.cpp`,
`vm.cpp`, `stdlib.cpp`, `ai.cpp`.

Why vendor instead of FetchContent/local path: reproducible builds
from a clean checkout (including the public repo) with no sibling
checkout or network; the exact bytes are pinned by SHA-256 below.
AICL has no CMake library target upstream, so FetchContent would
still need local source lists — vendoring is strictly simpler.

## Upstream SHA-256 (as copied, before WF patches)

| File | SHA-256 |
|---|---|
| aicl.hpp | d580a9ebb1bea82badaa8a8a38300bb6b745b3d515f35a3bb36beeb99ba59d78 |
| util.cpp | b718c87d804ad36398033bfe91dce367967305ace16064628d2d71a72cb0cc83 |
| lexer.cpp | f91c3722f4076e0237b48d1e8addc69df21d73f09567a1cae4b2ba4402733f1e |
| parser.cpp | 8b361ba9449cb3ffa308d5429e90c4d875831737758d441efc766d6a07ae7e5b |
| compiler.cpp | 549ad54bd4fb3c38320b860245910cabcb84a10b8ebb2dc874652601f1eaaf5a |
| vm.cpp | fdb47c98a9e78a781debcede47a76f55a159f6fffad2ce0f39a1358d9c545a2a |
| stdlib.cpp | 9c2ac8c1b6f0b7bdaa9403fec7fe5803c092d61cab6838842df8835a1227cac4 |
| ai.cpp | f2ba5cb0b6b9ba05b6249195478e48d88f547c8bef132796bedfb9dbeb17beac |
| LICENSE | 90cc827264357c9be5991bbbe8192469b30a31dc43b8c0efee185d81d70fd922 |

## Shuttleforge patches (marked `WF-A1 patch` in source)

Only `aicl.hpp` and `vm.cpp` diverge from upstream; all other
files are byte-identical to the table above.

1. `aicl.hpp`: `Runtime` gains `cancelFlag` (host termination of
   runaway scripts; upstream VM has no fuel/step limit) and
   `fileRoot` (IMPORT whitelist root). Patched SHA-256:
   `bfe8f0b6b69ce4c3406a1039767a68c63b1bc180334ace178c49bfe31156a757`.
2. `vm.cpp`: VM checks `cancelFlag` every 1024 instructions and
   raises `E_TIMEOUT`; `E_TIMEOUT`/`E_SANDBOX_PATH` are
   uncatchable by script TRY/CATCH; `doImport` confines module
   paths to `fileRoot` when set. Patched SHA-256:
   `42609c1202755e9799d428542013ea549e95a082b910697aa48968e1208edd3c`.

Re-vendoring procedure: copy the 8 files + LICENSE from the AICL
repo at a tagged version, update this table, re-apply the two
patches, rerun `tests/test_aicl_runtime.cpp`.
