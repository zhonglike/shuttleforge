# WEFTFORGE Module Boundaries

Status: M0. These rules are enforced by review and, where possible, by the
build (separate targets, explicit link dependencies).

## Rules

1. **Downward dependencies only.** Core foundation modules depend on
   nothing above them. Graphics depends on core; scene on graphics+core;
   world on scene+core; gameplay frameworks on world+scene+core.
2. **No giant files.** Each module is a header/source pair (or a small
   cohesive group) with one responsibility. A module that grows multiple
   responsibilities splits.
3. **Explicit interfaces.** Modules communicate through public headers and
   `Result`/`Status` errors. No reaching into another module's internals,
   no shared mutable globals outside the designated singletons (Logger,
   MemoryTracker).
4. **Platform code is quarantined.** OS-specific code lives behind
   `core/platform` and future platform modules. `#ifdef` platform checks in
   gameplay/scene/world code are forbidden.
5. **Editor/runtime separation.** Editor code lives in editor targets only.
   Runtime targets must build and link with zero editor symbols. Shipping
   game builds contain no editor, debug panels or development content.
6. **Third-party adapters.** Every external library is wrapped by a
   WEFTFORGE-owned adapter interface so it can be replaced. Direct includes
   of third-party headers outside the adapter are forbidden.
7. **Plugin isolation.** Plugins interact through the plugin manifest/API
   and IPC contracts (M1+). Plugins never access engine-internal storage
   directly; plugin crashes must not crash the engine.
8. **Genre neutrality.** Core/world/scene layers provide general
   infrastructure. Genre logic (RPG stats, FPS weapons, vehicle dynamics)
   lives in frameworks/templates, never hard-coded into the core.

## M0 module map

```text
weftforge_core (static library)
  core/result            <- no dependencies
  core/platform          <- build_info (generated)
  core/log               <- result
  core/time              <- (none)
  core/filesystem        <- result
  core/config            <- result, filesystem
  core/event_bus         <- (none)
  core/task_scheduler    <- result
  core/resource_handle   <- (header-only, none)
  core/serialization     <- result
  core/memory            <- (none)
  core/module_registry   <- result
  core/lifecycle         <- config, event_bus, log, module_registry,
                            platform, result, task_scheduler, time

weftforge_smoke (executable)  -> weftforge_core
weftforge_tests (executable)  -> weftforge_core
```

## Future module placement

| System | Layer | Milestone |
|---|---|---|
| RHI + Vulkan backend | graphics | M2 |
| Scene graph, transforms | scene | M2 |
| Asset pipeline (glTF/USD import) | assets | M2–M3 |
| Editor | editor (separate binary) | M3 |
| World streaming, Far Horizon | world | M4 |
| Physics, WEFT BODY | physics | M5 |
| Water/Forest/Road/Weather | environment | M6 |
| Cosmos/Camera/Vehicles | world/advanced | M7 |
| AI tools, Model Forge, audio-lab (separate, not included) | tools (separate repos allowed) | M8 |
| Networking | network | M9 |
