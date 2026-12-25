# WEFTFORGE Roadmap Addendum (2026-12-08)

Source of authority: `docs/reference/OWNER_REQUIREMENTS_ADDENDUM_2026-12-08.md`
(owner requirements, verbatim). This document maps those requirements onto
the milestone roadmap. The re-scoping of M6–M9 was confirmed by GPT verdict #5
(2026-12-08, `docs/reviews/M4_VERDICT.md`): the mapping below is now
binding product roadmap. Verdict #5 rulings: AI asset creation tools
land in M10+, but foundational asset import/identity/metadata/
dependency/versioning/validation interfaces must exist before M6/M7
need them; M6 defines the full L0–L4 quality system and M7 templates
validate on L0–L2 (L3/L4 labeled by actual support, never falsely
advertised; UI design quality must not degrade with quality tier).

## Milestone mapping (supersedes the M0-era M6–M9 titles)

| Milestone | Scope | Status |
|---|---|---|
| M0–M3 | Foundation, kernel, rendering, editor | PASS (closed) |
| M4 | World Runtime (approved spec, unchanged by addendum) | In progress |
| M5 | WEFT WORLD PHYSICS (+ WEFT BODY) | Planned |
| M6 | WEFT REALITY rendering upgrade | Planned (re-scoped) |
| M7 | WEFT UI STUDIO + WEFT GAME FRAMEWORK | Planned (re-scoped) |
| M8 | WEFT SKY + WEFT OCEAN + Atmosphere (+ SUNSET, horizon curvature) + WEFT FOG + WEFT SNOW core (WES, 2026-12-08) | Planned (re-scoped) |
| M9 | WEFT CAMERA & PHOTO (WCP) + Cinematic Capture | Planned (re-scoped; WCP expansion 2026-12-08) |
| M10+ | Characters, vehicles, forests, roads, weather, destruction, ecology, AI modeling, music, advanced simulation | Planned |

Superseded M0-era titles: M6 Environment, M7 Advanced World, M8 AI Tools,
M9 Advanced Systems. The AI asset/tool ecosystem (former M8) folds into
M10+ ("AI 建模") and the M7 Game Framework workflows; final placement is a
question for GPT adjudication #5. No requirement is dropped: environment
simulation lands in M8/M10+, advanced world systems in M10+.

## Per-milestone task seeds (formal task queues are set at authorization)

### M6 — WEFT REALITY
- Quality tiers L0–L4 with device-capability auto-selection + user override;
  reproducible benchmark scenes per tier (real hardware only for perf claims).
- Dynamic global illumination; ray tracing; path tracing (offline/high tier).
- Layered PBR materials; virtual texturing + texture streaming.
- GPU geometry culling; LOD/HLOD upgrade path from M4 FAR HORIZON.
- High-quality shadows; SSR, planar reflections, ray-traced reflections.
- Volumetric clouds/fog, atmospheric scattering (full sky/ocean in M8).
- HDR pipeline + color management extension (builds on TD-M2-03 spec).
- TAA, MSAA, temporal upscaling; DLSS/FSR/XeSS adapter layer; optional
  frame generation; offline high-quality rendering mode. Frame
  generation, temporal reconstruction, super-resolution, and ray
  reconstruction are four separate backend interfaces
  (`FrameGenerationBackend` / `TemporalReconstructionBackend` /
  `SuperResolutionBackend` / `RayReconstructionBackend`), never
  coupled by vendor brand; third-party candidates (e.g.
  WF-M6-CANDIDATE-ANR-001, ANR FG watchlist) enter only their own
  interface after the WF-ANR-EVAL admission gate — see
  `docs/reviews/M6_ANR_CANDIDATE_REVIEW.md`.
- WEFT MATERIAL SCANNER, WEFT VISUAL VALIDATION, WEFT CINEMATIC CAPTURE
  (capture tooling matures fully in M9).
- WEFT LIGHT FX foundation (WES, WF-WES-001; owner addition, GPT PASS
  WITH ACTIONS 2026-12-08, `docs/reviews/WES_ENVIRONMENT_VERDICT.md`):
  the single unified light-effects interface M8 fog beams and snow
  reflection consume (M8 must not rebuild the lighting system) — HDR
  exposure coupling, Bloom, basic volumetrics, dynamic light animation
  interface, L0–L4 tiering base. Four layers: Light Source /
  Volumetric Interaction / Screen-space Effects (Bloom, Lens Flare,
  Glare) / Animation. Honesty rules: Bloom never replaces real
  lighting, halos never illuminate from nothing, headlight beams
  follow source direction, snow reflection follows the material
  lighting model, neon never fakes spill via overexposure. Coupled
  with WCP auto/manual exposure, exposure lock and HDR/SDR mapping.

### M7 — WEFT UI STUDIO + WEFT GAME FRAMEWORK
- Native UI runtime: free-form/irregular panels, vector/SVG, nine-slice,
  custom drawing, visual materials (glass/metal/paper/transparent),
  decorative borders/textures/patterns, advanced typography.
- UI animation/transitions/masks/particles; reusable components; responsive
  layout; multi-resolution + DPI; keyboard/mouse/gamepad/touch;
  accessibility + i18n; UI performance profiling.
- Visual UI editor: layout, timeline, state machine, themes, fonts, icons,
  assets, runtime preview. Official design templates (anime, military,
  sci-fi, modern, horror, retro pixel, cinematic minimal) as starting
  points only.
- WEFT GAME FRAMEWORK: composable project templates, runtime modules,
  editor workflows, and a game-type compatibility matrix covering GAL/VN,
  FPS/TPS, ARPG, RTS/TD, Racing, Survival/Horror, Stealth/Puzzle,
  MMORPG/Open World RPG, Simulation/City Builder, Sandbox/Voxel,
  Card/Turn-based/Tactical, Sports/Flight/Drone, 2D Platformer,
  2D Top-down, 2.5D, Full 3D, 2D/3D Hybrid. Shared substrate: rendering,
  input, assets, animation, audio, physics, saves, networking, UI.
- Genre workflows must be real, not shell UI: GAL story graph/dialogue/
  sprites/expressions/branching/performance timeline; FPS weapons/hit/
  ballistics/animation state machines/AI/level workflow; RTS units/
  pathfinding/formations/resources/building/orders; Racing vehicles/cameras/
  tracks/telemetry/tuning; City sim time/weather/traffic/pedestrians/
  buildings/city asset workflow.
- WorldStreamingInterestLease (WCP verdict 2026-12-08): M7 abstracts a
  general streaming-interest lease at the WorldPartition layer, shared
  by teleport, drones and future high-speed entities (predicted
  direction + braking distance, ahead-of-time lease requests, return
  replanning, speed limiting or safe hover when loading lags,
  independent budget/priority/timeout/degradation). The teleport
  protection center (WF-WORLD-001) goes first; M7 generalizes it —
  drones must not reuse the teleport protection-center object
  directly. M9 drone high-speed preload is gated on this lease.
- New York / Dalian simulator UI spec (realistic 3D city + refined anime
  game UI: map, quests, phone, character profile, settings, transit info,
  photo, album) is a consumer of this framework, built later on top of it.
- The New York / Dalian core-area simulators are a **future game
  project** built on this engine after the engine is finished
  (owner correction 2026-12-08 20:05 CST; the owner opens a
  separate side chat then). City content production is **not**
  part of this engine project: engine M7/M8 deliver the general
  capabilities that support that scale (GAME FRAMEWORK templates,
  SKY/OCEAN, streaming and far-horizon systems), and the core
  scope below is the scene-scale basis for engine capability
  acceptance. Scope is **core areas only** (owner scope change,
  GPT PASS WITH ACTIONS 2026-12-08,
  `docs/reviews/CITY_CORE_SCOPE_VERDICT.md`; supersedes the addendum
  §D whole-city reading — full-city load was estimated at 200 GB+
  VRAM at max quality, streaming remains the only loading scheme):
  Dalian core 190–240 km² (~800–950 chunks: Zhongshan incl. Donggang,
  Xigang, Shahekou incl. Xinghai Square, southern Ganjinzi modern belt
  — Suoyuwan stadium, undersea-tunnel north portal, Zhoushuizi airport,
  Hi-Tech Zone Lushun South Road corridor to Heishijiao; the Dalian
  Bay undersea tunnel is a complete drivable scene); New York core
  ~17 km² (~70 chunks: Central Park 3.41 km², Upper East/West Side,
  Museum Mile, Columbus Circle, Billionaires' Row, south to 42nd St,
  Hudson River to East River). Outside the cores: FAR HORIZON proxies
  (correct terrain/skyline/landmark legibility, no visual cut-off).
  Completion acceptance is quantified (landmark lists 100%, S/A/B/C
  building tiers, road coverage 100%/≥98%/≥95%, traffic main network
  100%, pedestrian network ≥98%), evidenced by GIS data and runtime
  tests, never manual estimates. Three-tier residency: active area
  full quality / inactive core streamed on demand / outside core FAR
  HORIZON proxy — core ≠ fully resident. City-production tasks
  A01–A08 (GIS boundaries, building-tier lists, landmark acceptance
  list, coverage-statistics tools, FAR HORIZON boundary acceptance)
  belong to the future game project (DEFERRED), registered as
  reference only in `docs/TASK_QUEUE.md`.

### M8 — WEFT SKY + WEFT OCEAN + Atmosphere
- WEFT SKY: sun from real date/local time/latitude/longitude/timezone;
  azimuth, elevation, direction vector, sunrise/sunset; strict separation
  of light direction vs world position vs celestial direction vs screen
  projection; sun disc, lighting, scattering, ocean reflection consistent.
- WEFT OCEAN: continuous to the visual horizon (no finite plane or sky
  texture as substitute); multi-scale waves, wind-driven; Fresnel; sky/sun
  reflection; absorption/transmission; shallow/deep difference; shore foam;
  wave impact; tides/sea level; underwater optics; far-sea grading;
  large-world coordinates + floating origin + FAR HORIZON integration.
- WEFT SUNSET: single sun direction drives disc, lighting, and golden sea
  reflection; cloud occlusion, sea fog, clear/storm-aftermath sunsets,
  seasons, full day/night cycle; no contradictory directions.
- Earth curvature & horizon: observer-height-based horizon distance for
  ground, sea, drone, high-rise, and high-altitude cameras, linked with
  WEFT FAR HORIZON.
- WEFT FOG (WES, WF-WES-002; `docs/reviews/WES_ENVIRONMENT_VERDICT.md`):
  height/volume/local fog, sun-sky consistency, light scattering,
  FAR HORIZON fusion as mandatory acceptance. Tiers: L0 height +
  distance fog; L1 layered height + low-frequency density; L2 low-res
  local volume + basic scattering; L3 froxel + light integration +
  shadows + temporal reconstruction; L4 advanced sampling + fine
  scattering + local volume interaction. Iris Xe: L0/L1 default, L2
  optional, L3/L4 non-default; tier chosen from real GPU capability,
  VRAM, resolution and frame budget. Shares atmosphere color, sun
  direction, visibility and height attenuation with FAR HORIZON; fog
  and light share one volumetric dataset and light budget (no per-light
  full-screen volume passes); consumes the M6 WF-WES-001 interface.
- WEFT SNOW core (WES, WF-WES-003): snow-depth field + sparse
  deformation events + local high-res deformation maps + physical
  surface state (three layers sharing coordinates and versions);
  footprints, knee prints, body imprints, slide tracks, ruts, snow
  displacement, compaction; resolution far 1–2 m / normal deformation
  0.25 m / near enhancement 0.10 m (never a default full 0.10 m
  heightmap per 500 m chunk); `SnowDeformationEvent` versioned,
  merged to local snapshots, dirty-saved before unload, restored as
  snapshot + unmerged events with duplicate-application guard;
  cross-chunk continuity via edge sampling bands + adjacency checks;
  simulation/persistence/render ranges independent. Lie-down slide is
  physics: contact → BodyImprint → depth/compaction/friction
  resistance → SlideTrack → retained imprint (distance from initial
  speed/slope/friction/compaction; no fixed animation, no penetration,
  no unconditional slide ability). Friction/support through the M5
  generic `SurfaceMaterialProvider`/`SurfaceStateProvider`, solved in
  WF-M5-005/006 (snow types: loose fresh / compacted / ice crust /
  wet snow); chunk persistence owned by M7 on the WorldPartition
  lifecycle. Snow material: compacted/loose/accumulated, procedural
  crystal sparkle, subsurface scattering. Render degradation never
  changes snow physics or persistence.
- City-core boundary acceptance (A08) lands here: FAR HORIZON proxies
  outside the Dalian/New York cores must show correct terrain, continuous
  skyline, and day/night-consistent lighting with no terrain faults or
  visual cut-off (core scope per `docs/reviews/CITY_CORE_SCOPE_VERDICT.md`;
  A01–A08 tracked in `docs/TASK_QUEUE.md`).

### M9 — WEFT CAMERA & PHOTO (WCP) + Cinematic Capture

Owner addition 2026-12-08, GPT PASS WITH ACTIONS
(`docs/reviews/WCP_CAMERA_VERDICT.md`): M9 expands from photo mode to
one imaging system, three device modules, two media pipelines.

- Devices: WCP-CAMERA handheld camera (viewfinder, zoom, AF/MF,
  aperture/shutter/ISO, DOF, exposure compensation, portrait/
  landscape, photo + video, auto to full manual); WCP-POCKET
  single-model 3-axis gimbal (integrated body, rotating screen,
  mechanical + electronic stabilization separated, person tracking,
  target lock, selfie/third-person vlog; stabilization removes
  high-frequency shake but keeps smooth camera moves — never locks
  position; no full rigid body); WCP-DRONE in-world drone (free
  flight, takeoff/landing, altitude/speed/heading, gimbal, orbit,
  hover, waypoints, aerial photo + video, signal/battery simulation,
  failsafe return; a real world entity, never a detached free camera).
- Shared pipeline: CORE (device registry, exposure/focus/time/weather
  locks), COLOR (LUT filters + color management), PHOTO (capture,
  offline rendering, zero UI), VIDEO (frame capture, encode, record,
  export), MEDIA (album/video library, metadata), EDITOR (preset
  editing, media playback).
- Layered rendering: world and UI/HUD rendered as separate layers with
  independent final-composition control; photos exclude UI by default.
  Free camera; focal length/aperture/shutter/ISO; depth of field,
  exposure, focus; composition guides; aspect ratios; time/weather
  lock; character pose/expression; high-resolution + super-resolution
  output; offline high-quality capture; album/photo management. Three
  modes: casual, professional, Cinematic. No watermark/date/logo by
  default. Automated image tests must prove no UI pixels reach final
  photos — extended to per-frame video tests (PHOTO MODE pure by
  default; CREATOR MODE may include game UI but excludes editor/debug
  UI by default).
- Filters: LUT + parametric grading (exposure/tonemapping, contrast/
  black-white points, saturation, temperature/tint, RGB curves,
  split toning, grain, vignette, soft bloom, optional chromatic
  aberration, skin-tone protection), SDR + HDR paths, one color order
  across preview/photo/video. First presets own-named: WEFT BLOOM
  DREAM (reference: Xiaomi 繁花如梦 look — saturated florals, pastel
  soft light, natural skin), WEFT NOIR GOLD (reference: Xiaomi 黑金
  look — deep shadows, warm-gold highlights, strong contrast), WEFT
  FRESH, WEFT ANALOG, WEFT ARCTIC, WEFT GOLDEN HOUR, plus B/W,
  low-saturation, clean, retro-brown, neon-night. IP rule: no vendor
  trademarks as product filter names, no copied icons/UI/marketing,
  no "official port" claims, no copied protected LUTs; internal docs
  may record reference styles. Custom presets + legal LUT
  import/export (WEFT COLOR LAB).
- Video: `IVideoEncoderBackend` + `IMediaMuxer` separated. Backends
  evaluated individually — GPU hardware encoding preferred, OpenH264
  priority candidate (patent/distribution review still required),
  SVT-AV1/libaom candidates, x264 conditional only (GPL/commercial
  dual license, never default-integrated), Vulkan Video candidate;
  per-backend source/version/SHA-256/license/patent-risk/build-option
  registration (open-source license ≠ no patent obligations). Formats:
  MP4+H.264 daily, MP4+HEVC high quality, MP4+AV1 high compression,
  MKV professional intermediate, image sequence lossless offline.
  Tiers 720p/1080p/1440p/4K at 30/60 (4K60 where hardware allows).
  Performance targets: 1080p30 stable base, 1080p60 standard,
  1440p60/4K30 high, 4K60 flagship special validation; recording FPS
  loss ≤5%, P99 frame-time increase ≤10%, dropped frames ≤0.1%, A/V
  sync ≤50 ms, 30-minute continuous recording without crash/corruption;
  automatic degradation with explicit notice when hardware is short.
  Capture clock decoupled from Simulation (Simulation / Capture /
  Presentation timestamps; monotonic real-time capture, optional pause
  policy, fixed-step offline, per-frame timestamps, no silent frame
  drops, audio on the same time base).
- Phases and gates: M9-A devices + unified pipeline; M9-B filters/
  photo/album (depends on M6 color management); M9-C video capture/
  encode (depends on M6 offline rendering + encoder adapters); M9-D
  Pocket gimbal tracking; M9-E drone basics/input/virtual camera.
  Drone physics (collision, rigid body, contact, optional wind,
  stabilization, landing detection, post-collision state) gated on
  the corresponding M5 sub-items VERIFIED; drone high-speed preload
  gated on the M7 WorldStreamingInterestLease. Tasks WCP-001..010,
  order 001 → 006 → 002 → 005 → 007 → 003 → 008 → 004 → (gated drone
  physics/streaming) → 009.
- Acceptance: three-device feature matrix (photo/video/portrait-
  landscape/filters/exposure/zoom/focus all ✓; stabilization/
  tracking/camera moves per device); filter fixed reference scenes
  (daytime portrait, neon night, flowers/greenery, sunset, warm
  interior, high-contrast architecture) with per-preset baseline/
  output/distinguishability/parameter-reproduction/SDR-HDR consistency/
  video-frame stability/skin-and-highlight protection; Pocket
  stabilization angular-velocity residual under virtual shake input
  (RMS −70% target) + move fidelity + tracking latency + recovery;
  video playability/metadata/monotonic timestamps/A-V sync/safe
  close on interruption/explicit encode errors/safe stop on storage
  exhaustion/no debug UI; photo + video zero-UI-pixel tests; Shipping
  isolation.
- Later extensions (planning approved, not implemented now): WEFT
  DIRECTOR cinematic moves (follow/orbit/dolly/low-angle/first-third
  person/preset paths/segment joins/curve editing); WEFT CREATOR
  media creation (playback, trim, cover, categories, capture metadata,
  export settings — not a full video editor).
- WCP environment photography acceptance (WES, WF-WES-004; formal
  gate, `docs/reviews/WES_ENVIRONMENT_VERDICT.md`): four fixed
  reproducible scenes — FOG NIGHT STREET (foggy night streetlights),
  SNOWFIELD SUNSET, FOG FOREST, SNOW NIGHT CITY — with fixed
  environment/lighting/weather/time/camera paths. Each scene: all
  three devices photo + video (drone under real physics/streaming
  gates), HQ wide/mid/detail 1920×1080 captures (fog near/far
  comparison; snow before/after deformation comparison), WCP photo +
  WCP video (1080p30 base, 1080p60 standard), environment + camera
  parameters, quality tier/GPU/driver/performance. Live view, editor
  screenshots and WCP finals never substitute for each other. Snow
  metrics: footprint depth error ≤10%, contour similarity ≥0.90,
  body imprint continuous without penetration, slide distance vs
  independent reference ≤10%, snow-type friction differences
  repeatable and explainable, save round-trip consistent, cross-chunk
  seamless, no duplicate application (error baselines from
  independent reference data, never self-certified). Fog metrics:
  L0–L4 differences explainable; fog color, far attenuation and
  visibility consistent across tiers; L0/L1 keep atmospheric effect;
  beam direction matches source; beams continuous across density
  changes; FAR HORIZON seamless; no obvious flicker/ghosting in
  camera motion; preview = final; SDR/HDR separately accepted; Iris
  Xe independently accepted (no high-end screenshots as low-end
  proof). Photography controls never mutate physics or environment
  state. (Douyin @Jans 简 is an internal atmosphere reference only —
  fog layering, snow texture, light composition, cinematic color —
  no copied assets or LUTs.)

### M10+ — Advanced simulation systems
Characters, vehicles, forests, roads, weather, destruction, ecology, AI
modeling, music, and further advanced simulation. Each system enters via
its own task queue, ADR, tests, performance baseline, evidence, and formal
acceptance.

- WEFT WEATHER (WES, WF-WES-005; `docs/reviews/WES_ENVIRONMENT_VERDICT.md`):
  continuous snowfall, snow accumulation, roof/tree/vehicle snow,
  blowing snow, melt, temperature-driven snow depth, large-area update
  optimization. Builds on the M8 WF-WES-003 snow core (static snowfield
  + deformation); weather-driven depth change lands here, not in M8.

## Cross-cutting rules from the addendum

- M4 proceeds exactly per the approved spec; the addendum adds interface
  obligations only (see below), never scope creep into M4 acceptance.
- Interface hooks M4 must preserve: world/UI layered rendering separation
  (photo mode depends on it); FAR HORIZON extensible toward
  observer-height horizon curvature and ocean-to-horizon grading; ESC menu
  built on the real game-UI path, not editor panels (full UI Studio is M7).
- Quality/perf claims require real hardware and reproducible benchmarks;
  lavapipe is functional verification only.
- Templates are real workflows, never shell UI. No fake features, no demo
  buttons passed off as capability.
- Parallel research is allowed where dependencies are explicit; every
  module still needs independent acceptance.
- New York / Dalian simulator work must not skip core engine modules.

## Governance

- Every new module: numbered tasks, ADR where architectural, tests,
  performance baseline, evidence files, 11-section report, GPT adjudication
  (PASS advances; PARTIAL/BLOCKED = fix + resubmit).
- Owner-reserved decisions unchanged: spending, public release,
  credentials, >20-file deletions, license/visibility changes.
- Verdict #5 (2026-12-08) closed the open items: M6–M9 re-scoping
  confirmed; AI asset tool ecosystem to M10+ with pre-M6/M7 foundation
  interfaces; M6 L0–L4 gates M7 at L0–L2. Next submission: WF-M5-001
  physics architecture ADR review.

## Cinematic roadmap + World Streaming Policy (2026-12-14)

Owner decision 2026-12-14 + GPT verdict
`WF-CINEMATIC-ROADMAP-001` APPROVED (window (13));
full registration in `docs/design/CINEMATIC_ROADMAP.md`.
Status PLANNED; does not block the M7–M9 mainline.

- Engine scope extends beyond games to cinematic scene
  production (film-like scenes).
- M9 PHOTO MODE expands to **Cinematic Capture**.
- M10+ adds **Cinematic Studio / Sequencer**
  (timeline / shot sequencing).
- After M10+ completes: produce the ~15-minute original
  short 《最后一束回声》 (7 scenes, 16:9, 4K, 24fps;
  owner MIMO TTS, male voice; owner listening verdict).
- After the short: Dalian / New York city content
  (future separate project boundary unchanged).
- **World Streaming Policy (project-level optional)**:
  `OFF` for small games / `ON` for large games, chosen
  at project creation. Existing projects are never
  silently switched off; policy change requires explicit
  recorded migration. `OFF` does not initialize the
  streaming scheduler (zero scheduling overhead, zero
  background load threads; whole-scene load). `ON` keeps
  the existing norms (500 m chunks,
  `chunk_distance = ceil(euclidean_distance / 500m)`,
  hysteresis, multiple load centers, near range min 3 /
  default 3–32 / above 32 by budget, WEFT FAR HORIZON
  LOD/HLOD). Policy is project configuration; it does
  not change world/gameplay/save semantics.
