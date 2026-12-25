# Public snapshot audit (2026-12-25)

Source snapshot: main engine at commit f3f6483 (private development repo),
plus `editions/shuttleforge-cut-1224bC/` v1.0.3 cut-down source.
This is an unfinished work-in-progress snapshot; see README.

## Included
- Main engine: include/ src/ tests/ tools/ apps/ shaders/ benchmarks/
  assets/ (procedural + DamagedHelmet.glb CC BY 4.0, see NOTICE)
  third_party/ (Catch2 BSL-1.0, ImGui MIT, nlohmann/json MIT, stb PD/MIT)
  native/macos-beach-loop/ cmake/ config/ CMakeLists.txt CMakePresets.json
  docs/design/ docs/adr/ and core docs (ARCHITECTURE, DEPENDENCIES,
  MODULE_BOUNDARIES, COLOR_MANAGEMENT, ROADMAP_ADDENDUM)
- editions/shuttleforge-cut-1224bC/: engine source + build scripts +
  asset-conversion tools + ASSETS_LICENSES.md (game assets not included)

## Excluded (kept local, unfinished or internal)
- experimental/ unfinished audio adapter (+ its test and CMake option)
- docs/reports/ docs/evidence/ docs/reviews/ internal reports & media
- docs/STATE.md docs/TASK_QUEUE.md docs/GOVERNANCE.md docs/reference/
  state/ internal state; build*/ outputs; .git history
- Cut edition: ~155MB game assets, saves, internal status/audit docs,
  game-content builder scripts
- Separate music-lab project: no files included
- Model weights: none exist in the engine; scan found 0 weight files
  (.pt/.pth/.safetensors/.gguf/.onnx/.ckpt)

## Scrubbing performed
- Server IPs in cut-edition code replaced with 127.0.0.1 placeholders
- Internal host names, chat links, local filesystem paths, private IPs,
  personal identifiers and city-specific project names replaced/removed
- Secret-pattern scan (GitHub/OpenAI/AWS/Slack/Google key shapes): 0 hits
  (redaction test fixtures with fake values remain in tests/test_diagnostics.cpp)
- CMake configure check passed (tests/editor off, Ninja, GCC 13.3)
