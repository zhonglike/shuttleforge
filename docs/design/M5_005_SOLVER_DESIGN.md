# WEFTFORGE — WF-M5-005 Rigid-Body Solver Design

- Status: IMPLEMENTING (admitted at WF-M5-004 closing review
  2026-12-09, `docs/reviews/M5_004_CLOSING_REVIEW.md`)
- Scope: sequential-impulse rigid-body dynamics over the WF-M5-004
  contact contract; teleport step-boundary commit with velocity
  policies; the generic surface material/state interface (WES
  verdict §8.1); islands, sleep/wake, CCD substepping, and
  per-stage performance governance.
- Out of scope: character controller (WF-M5-006), region/partition
  integration beyond the existing seams (WF-M5-007), persistence
  file format (WF-M5-008), snow deformation storage/lifecycle
  (WF-WES-003 / WF-M7 persistence), joints (no M5 task owns joints;
  contact constraints only).

## 1. Step pipeline (stage order)

`PhysicsWorld::step_once()` executes, in order:

1. **Boundary**: staged solver settings apply; shape-cook boundary;
   queued teleport commits apply (section 6); body migration.
2. **Substep loop** (`K` substeps, section 7; `K = 1` normally).
   Each substep with `h = dt / K`:
   a. **Force integration**: gravity + damping into velocities of
      awake dynamic bodies in active regions. Speed clamps apply
      here and are counted, never silent.
   b. **Velocity solve**: constraints built from the contact set
      published at the end of the previous (sub)step, warm-started
      from the impulse cache; sequential impulses per island
      (sections 3–5).
   c. **Position integration**: COM positions and orientations
      advance by the solved velocities.
   d. **Position solve**: split-impulse pseudo-velocities remove
      penetration beyond the allowed depth (section 3.5); pseudo
      displacement applies to positions only, never to real
      velocities.
   e. **Collide**: broadphase generation + narrowphase publish the
      contact set at the new positions (existing WF-M5-003/004
      stages, unchanged semantics). Frozen-pair manifold reuse
      (section 8.3) may substitute provably identical manifolds.
   f. **Sleep update**: island sleep timers advance; islands whose
      members all stayed below the sleep thresholds for
      `sleep_delay_seconds` fall asleep (section 5).
3. **Publication**: step index increments; transform snapshot
   publishes; staged step-size changes apply (existing contract).

Consequences, stated honestly:

- The published contact set always describes end-of-step geometry
  (the same geometry the snapshot publishes), so queries, the
  teleport adapter, and rendering observe one consistent state.
- A body registered in a penetrating pose is first solved on the
  second step (its first step generates the contacts). This is the
  standard collide-at-end-of-step contract; the eight-scene tests
  account for it in their settle windows.
- Velocity solving consumes contacts generated at the previous
  step's final positions; positions do not change between
  publication and the next velocity solve except through boundary
  actions (teleport commits, registrations), which invalidate the
  affected contacts first (section 6).

## 2. Body dynamics state

`BodyDesc::position` remains the shape origin (the WF-M5-001..004
contract: broadphase, narrowphase, snapshots, teleport, and
persistence all use it). The solver integrates the **center of
mass**:

- `com_local` = `CookedShape::mass.center_of_mass` (shape-local).
- `com_world = position + R * com_local` (world doubles).
- After integration, `position = com_world - R * com_local`, so the
  origin contract is preserved bit-for-bit in meaning.
- Mass `m = mass.volume * material.density` (unit-density mass
  properties from WF-M5-002). A Dynamic body whose shape has
  `mass.valid == false` (surface shapes, compounds containing
  them) or non-positive volume/density is rejected at registration
  with `InvalidArgument` — dynamics never invents a mass.
  (Registration already rejects surface shapes on Dynamic bodies;
  005 adds the mass-validity check for compounds and density.)
- Inertia: `I_local` from `MassProperties::inertia` (about COM,
  unit density) scaled by density. World inverse inertia
  `I^-1_world = R * I^-1_local * R^T`, recomputed per constraint
  build from the current orientation. Singular/degenerate inertia
  (any principal moment <= 0 or non-finite) is a registration-time
  `InvalidArgument`, never a runtime NaN.
- Static bodies: inverse mass 0, never integrate. Kinematic bodies:
  infinite mass in constraints; positions integrate from their
  scripted velocity (`linear_velocity` / `angular_velocity` are
  their motion input). Dynamic bodies integrate fully.
- Solver arithmetic is double precision (`Vec3d` internal): world
  positions are doubles (ADR-0012), contact data converts from the
  float narrowphase contract at constraint build. Same-build
  determinism is the standing contract; cross-platform bit
  determinism is not claimed.
- `BodyDesc::linear_velocity` / `angular_velocity` / `sleeping` /
  `sleep_timer_seconds` are the live state (updated every step), so
  chunk capture/restore (WF-M5-001) round-trips dynamics state
  without format change. New public APIs:
  `set_body_velocity(id, linear, angular)` (finite-checked, wakes),
  `apply_impulse(id, impulse_ns, world_point)` and
  `apply_angular_impulse(id, angular_impulse)` (external impulse
  channel; wakes; Static/Kinematic reject with `InvalidArgument`),
  `wake_body(id)`, `body_island(id)`, `solver_metrics()`.

## 3. Constraint solver (sequential impulse)

### 3.1 Constraint build (Manifold stage)

For every published manifold (canonical pair order) and every point
(canonical point order), one contact constraint is built:

- `rA = point - comA`, `rB = point - comB` (world doubles).
- Normal `n` = point normal (A -> B, WF-M5-004 convention).
- Tangents `t1, t2`: deterministic orthonormal basis from `n`
  (largest-component axis selection; identical inputs produce
  identical bases).
- Normal effective mass
  `kn = invMassA + invMassB + n·((IA^-1 (rA×n))×rA) + n·((IB^-1 (rB×n))×rB)`;
  tangent effective masses `kt1, kt2` likewise (full 2x2 tangent
  mass matrix is diagonalized per-tangent; the cross term is
  bounded by construction of the basis and absorbed by iteration —
  recorded as a known approximation, exact for spheres and for
  axis-aligned boxes, convergent under iteration otherwise).
- Restitution velocity bias: `vn0` = relative normal velocity at
  build time (after force integration, before iterations, surface
  velocities included). Target `vn >= -e * vn0` when
  `vn0 < -restitution_threshold_mps`, else `vn >= 0`.
- Material combination (section 4): friction geometric mean,
  restitution maximum, per-side surface samples.
- Warm start: accumulated normal/tangent impulses from the impulse
  cache keyed by `(pair, sub_shape_a, sub_shape_b, feature_id)`.
  Cache entries whose key does not recur are dropped; a teleport,
  shape change, or body destruction invalidates the body's cache
  entries together with its contacts.
- Manifold persistence: contact points are retained across
  substeps in a solver-side store. A point whose narrowphase
  manifold disappears (e.g. a face corner rotated above the 2 mm
  contact threshold) remains as a speculative constraint while its
  tracked separation stays within a 1 cm persistence margin; its
  velocity target permits closing at `sep / h` so it just touches.
  This keeps multi-point face contacts stable (a single surviving
  corner point cannot resist torque and stacks rock). Separation
  is tracked as `sep0 + ((pb-pb0)-(pa-pa0))·n` from the
  narrowphase value — anchors are not guaranteed surface points
  (plane anchors carry the contact point in plane-local
  coordinates), so raw anchor distance must never be used as
  separation. Teleport/shape/body invalidation drops persisted
  points together with warm-cache entries.
- Iteration scheme (tuned against the G3/G4 gates): the velocity
  solve iterates to a deterministic correction tolerance
  (max per-point velocity correction < 1e-4 m/s) with
  `velocity_iterations = 32` as the cap. Fixed counts either
  over-converge small stacks into a position-correction rocking
  cycle (tower never sleeps at fixed 16-20) or under-converge
  deep piles into creep (120-body pile stalls at fixed 12);
  tolerance iteration settles both. Position solve defaults:
  `position_iterations = 6`, `position_correction_beta = 0.3`
  (fewer position sweeps leave residual corner tilt that stacks
  into tower-height error; more sweeps re-excite rocking).

### 3.2 Velocity iterations

Per island, `velocity_iterations` passes over its constraints in
canonical order. Per point:

- Normal: `lambda = -(vn - vn_target) / kn`; accumulated clamp
  `lambda_acc = max(0, lambda_acc + lambda)`; apply the delta.
- Friction: desired tangent impulse to zero the relative tangent
  velocity (surface-velocity aware). If the resulting accumulated
  tangent magnitude `<= mu_static * lambda_n_acc`, the point sticks
  (static friction, full impulse). Otherwise the accumulated
  tangent impulse is clamped to `mu_dynamic * lambda_n_acc`
  (dynamic friction). The static/dynamic decision is per point per
  iteration from current accumulated values; `mu_static >=
  mu_dynamic` is validated (illegal combinations are rejected at
  material registration / surface-sample validation).
- Impulses apply as `v -= invMass * P`, `w -= I^-1 (r × P)` (signs
  per A/B side). Sleeping bodies participate only as infinite-mass
  anchors until woken (section 5); static bodies likewise.

### 3.3 Energy discipline

- Restitution target derives from the pre-solve `vn0` only; no
  iteration can raise the target, so contact points cannot inject
  energy into each other through the restitution path.
- Friction only removes relative tangent velocity (clamped,
  dissipative by construction).
- Position correction (3.5) writes pseudo-velocities only; real
  velocities are never modified by penetration removal, so a
  resting stack cannot gain kinetic energy from correction.
- Speed clamps (`max_linear_speed_mps`, `max_angular_speed_radps`)
  bound numeric explosion and are counted in metrics
  (`velocity_clamps`), never silent.

### 3.4 Resting and low-speed behavior

- Restitution threshold suppresses bounce at resting speeds.
- Static friction sticks points whose required impulse is within
  the static cone, so resting stacks and parked slopes do not
  creep; a body on a slope with `tan(theta) <= mu_static` reaches
  exactly zero tangent velocity in the solve (test G4 slope scene
  asserts drift < 1e-4 m over 5 s after settle).
- Sleep (section 5) removes residual jitter energy from settled
  islands entirely.

### 3.5 Position correction (split impulse)

After position integration, `position_iterations` passes compute,
per point, the current separation from the shape-local anchors
transformed by the new poses:
`sep = (pb - pa)·n`. Allowed depth
`allowed = contact_slop_m + sinkage` (section 4.3). Correction bias
velocity `C = clamp(beta * max(0, -sep - allowed) / h, 0,
max_position_correction_m / h)`. Pseudo-impulses accumulate with
the non-negative clamp exactly like normal impulses and integrate
into pseudo positions/orientations. Real velocities are untouched:
"position correction does not impersonate impulse and does not
silently change user-set velocity" (verdict requirement 1) is
enforced structurally and asserted by test (velocity before/after a
pure-penetration step is unchanged except by gravity/solve).

## 4. Surface material interface

New header `surface_material.h`:

```cpp
enum class SurfaceType { Generic, Ground, Stone, Wood, Ice, Snow, Custom };

struct SurfaceMaterial {
  SurfaceType type = SurfaceType::Generic;
  float friction_static = 0.5f;
  float friction_dynamic = 0.5f;
  float restitution = 0.0f;
  float surface_depth_m = 0.0f;      // deformable layer depth
  float compaction = 1.0f;           // [0,1], 1 = fully compacted
  float support_strength = 1.0f;     // [0,1] normalized bearing strength
  float deformation_response = 0.0f; // [0,1] sinkage responsiveness
  Vec3 surface_velocity{};           // world m/s of the surface itself
  bool has_surface_velocity = false;
  std::uint64_t revision = 0;        // provider data revision
  std::uint64_t valid_until_step = UINT64_MAX;  // staleness bound
};

class SurfaceMaterialProvider {  // static material identity per body/point
  virtual std::optional<SurfaceMaterial> material_at(
      BodyId body, const world::WorldPosition& point,
      const Vec3& normal) = 0;
};
class SurfaceStateProvider {     // dynamic state (depth/compaction/velocity)
  virtual std::optional<SurfaceMaterial> state_at(
      BodyId body, const world::WorldPosition& point,
      const Vec3& normal) = 0;
  virtual void report_contact_load(BodyId body,
      const world::WorldPosition& point, double normal_impulse_ns,
      double dt_seconds) {}  // optional compaction feedback
};
```

Resolution per contact point, per side:

1. `state_at` if a state provider is installed and returns a
   sample; else `material_at`; else the body's `PhysicsMaterial`
   mapped to a `Generic` sample (friction/restitution from the
   material, depth 0, compaction 1, support 1, no surface
   velocity). Provider absence is a counted fallback
   (`surface_fallbacks`), never an error.
2. Validation: all fields finite; frictions >= 0;
   `friction_static >= friction_dynamic`; restitution in [0, 1];
   depth >= 0; compaction/support/deformation in [0, 1];
   `valid_until_step >= current step`. An illegal or stale sample
   is rejected, counted (`surface_invalid_samples` /
   `surface_stale_samples`), and resolution falls to the next
   source. Illegal data never reaches the solver.
3. Combination: `mu_static = sqrt(muA_s * muB_s)`,
   `mu_dynamic = sqrt(muA_d * muB_d)`, `e = max(eA, eB)`.
   Sinkage/surface velocity are per-side physical effects (4.3).

### 4.1 Friction and restitution

Surface friction/restitution replace the body-material values in
the constraint when a provider sample resolves; the body material
is the fallback, so existing scenes without providers behave
exactly as material-only physics. Render/PBR materials are never
read (ADR-0012 section 12 separation stands).

### 4.2 Surface velocity

Relative point velocity includes surface motion:
`v_rel = (vB + wB×rB + surfVelB) - (vA + wA×rA + surfVelA)`.
A body resting on a moving surface (conveyor, sliding snow layer)
is carried by friction toward the surface velocity — solved, not
animated. Test G6 asserts a box on a 1 m/s surface reaches
>= 0.95 m/s within the friction time constant and then tracks it.

### 4.3 Sinkage, support, compaction

Soft surfaces allow bounded sinking instead of rigid slop:

```
load_factor = clamp(lambda_n_acc / (m_eff * g * h), 0, 1)   // per point, from warm/accumulated normal impulse; m_eff = 1/(invMassA+invMassB) (0 if both infinite)
sinkage_side = surface_depth_m * deformation_response
             * (1 - compaction) * (1 - support_strength * load_factor)
allowed = contact_slop_m + sinkage_A + sinkage_B
```

- Hard surfaces (depth 0 or compaction 1 with support 1) reduce to
  plain slop: no behavior change.
- Loose snow (depth 0.3 m, compaction 0.2, support 0.3,
  deformation 1) lets a resting body sink up to ~0.17 m under full
  load; as the state provider compacts under reported load
  (`report_contact_load` called once per point per step with the
  solved normal impulse), compaction rises, sinkage shrinks, and
  the body settles at the compacted depth. The loop is physical:
  the solver reports load, the provider owns deformation state,
  the solver consumes the updated state. 005 stores no snow state.
- Sinkage changes the position-correction target and, while the
  allowance is not yet consumed, the normal velocity target: the
  contact permits approach at a bounded sink rate
  (`min(0.25 m/s, 0.2 * remaining / h)`) so support builds with
  depth instead of stopping the body rigidly at first touch.
  Restitution targets (bounce) take precedence over sinking.
  A body cannot sink below `surface_depth_m`: sinkage is bounded
  by depth by construction. (Implementation finding: a purely
  positional allowance never sinks, because the velocity solve
  cancels approach velocity at first contact; the bounded sink
  rate is the physical support-buildup term.)

## 5. Islands and sleep

- **Island construction**: union-find over dynamic bodies joined by
  contact constraints (dynamic–dynamic edges). Static and kinematic
  bodies anchor constraints but do not merge islands (two piles on
  one ground plane sleep independently — better isolation than
  ground-merged islands, recorded as a deliberate deviation from
  Box2D practice with equal sleep correctness: a pile's sleep
  condition depends only on its own members' motion).
- **Scheduling**: islands solve independently in deterministic
  order (sorted by smallest BodyId). Constraint order inside an
  island is canonical pair order. The solver is sequential;
  broadphase/narrowphase parallelism is unchanged and worker-count
  invariant (G8).
- **Sleep condition**: an island sleeps when every dynamic member's
  linear speed < `sleep_linear_speed_mps` and angular speed <
  `sleep_angular_speed_radps` continuously for
  `sleep_delay_seconds`. Sleeping members: velocities zeroed,
  excluded from force integration and constraint solving (their
  constraints against awake bodies treat them as infinite mass
  until woken), positions frozen. Zero-on-sleep intentionally
  dissipates sub-threshold velocity (standard practice); momentum
  conservation gates (G4/G8 mass-ratio scenes) therefore run with
  sleeping disabled and measure impulse conservation only.
- **Wake conditions** (each counted, `BodyWoke` event):
  - a contact constraint against an awake body whose relative
    normal approach speed exceeds `sleep_linear_speed_mps`, whose
    tangential slip speed (surface-velocity aware) exceeds the
    same threshold — a moving surface must not drag a sleeper
    silently — or whose solved normal impulse would exceed the
    wake impulse threshold (`wake_impulse_threshold_ns`, default
    derived: the impulse that would accelerate the body to the
    sleep speed);
  - `apply_impulse` / `apply_angular_impulse` / `set_body_velocity`;
  - teleport commit (section 6);
  - surface/material change: provider revision change observed at
    constraint build for a sleeping body's contact wakes its island
    (`surface_revision_wakes`);
  - shape change / cook-version bump / region reactivation
    (existing invalidation paths wake explicitly).
  Waking is island-granular: waking one member wakes its island
  (connected bodies must not be left frozen mid-stack).
- **No meaningless wake**: resting contact with a sleeping island
  from another sleeping/static body never wakes it; gravity alone
  never wakes (sleeping bodies skip force integration). A sleeping
  island's bodies keep their published contacts (frozen reuse,
  8.3), so queries and rendering stay consistent.
- Kinematic bodies never sleep. Static bodies have no sleep state.
- `enable_sleeping=false` in settings disables sleep entirely
  (benchmarks and determinism comparisons use it).

## 6. Teleport step-boundary commit

New PhysicsWorld API:

```cpp
enum class TeleportVelocityPolicy { Preserve, Reset, Set, Transform };
struct TeleportCommitRequest {
  BodyId body;
  world::WorldPosition position;
  Quat orientation;
  TeleportVelocityPolicy velocity_policy = TeleportVelocityPolicy::Reset;
  Vec3 set_velocity{};        // Set only
  Vec3 set_angular_velocity{}; // Set only
};
Status queue_teleport_commit(const TeleportCommitRequest& request);
std::size_t pending_teleport_commits() const;
```

Semantics:

- `queue_teleport_commit` validates (body exists, finite values,
  Set velocities finite) and stages; nothing moves until the next
  step boundary. Queueing is the commit credential: a queued commit
  cannot fail at apply time except when the body was destroyed or
  its world instance changed in between — then it is dropped,
  counted (`teleport_commits_dropped`), and no partial state is
  written (position/orientation/velocity apply atomically or not
  at all).
- At the boundary, in queue order: position + orientation apply;
  velocity resolves by policy — Preserve keeps world velocity,
  Reset zeroes linear+angular, Set applies the given velocities,
  Transform rotates both velocities by `R_new * R_old^-1`
  (orientation-delta transport, so a body teleported with a yaw
  change keeps its body-frame motion). The body wakes; contacts
  invalidate with `TeleportCommitted`; warm-start cache entries
  for the body drop; migration processes in the same boundary;
  `BodyTeleported` event records body + policy (audit).
- `set_body_position` / `set_body_orientation` keep their existing
  immediate semantics (editor edits, tests) and now also wake the
  body and drop its warm-start entries; they are documented as
  committed edits, distinct from queued teleport commits.
- The WORLD D `PhysicsTeleportAdapter::commit` now queues a
  physics teleport commit instead of calling `set_body_position`
  directly: the service's resolved `applied_velocity` maps to
  policy Set (or Preserve when the service passes the body's
  current velocity under PreserveWorldVelocity — the adapter
  records the policy from the request: PreserveWorldVelocity ->
  Preserve, ClearVelocity -> Reset, SetVelocity -> Set).
  `applies_velocity()` becomes true. Commit remains infallible
  from the service's perspective (queueing validated state cannot
  fail; body destruction between prepare and commit is already a
  service-level cancellation path). The physics motion takes
  effect at the next step boundary — the service's world-position
  commit already happened; the one-step physics lag is the
  step-boundary contract and is recorded in the adapter stats
  (`commits_queued`). WORLD E-005 will re-verify end-to-end
  velocity continuity against this contract.
- prepare/abort keep zero physics side effects (unchanged from
  Phase D; abort of a queued-but-unapplied commit is impossible by
  construction — queueing happens inside commit).

## 7. CCD substepping

- Per step, required substeps `K` derive from awake dynamic bodies:
  `disp = |v| * dt`; feature size `f` = smallest of (sphere
  radius, min box half extent, capsule radius, hull min AABB half
  extent, compound min child feature) — precomputed per body at
  registration (`ccd_feature_size_m`, 0 = no CCD for point bodies).
  `K_body = ceil(disp / (0.5 * f))` when `f > 0`.
- `K = clamp(max over bodies, 1, max_ccd_substeps)`. When the cap
  binds, `ccd_substep_clamps` counts it and the residual tunneling
  risk is a documented limitation (plane/half-space and heightfield
  statics cannot tunnel through by construction of their
  penetration tests; thin dynamic-vs-dynamic tunneling beyond the
  cap remains possible and is stated, not hidden).
- Substeps re-run the full collide+solve chain at `h = dt/K`;
  only the final substep's contacts/generation publish as the
  step's (generation ids still advance monotonically; queries bind
  the last). Metrics record `substeps_used`.

## 8. Performance governance

### 8.1 Stage timing

`SolverMetrics` (per last step, plus cumulative counters):

- `broadphase_ms`, `narrowphase_ms`, `manifold_build_ms`
  (constraint build), `solver_velocity_ms`, `solver_position_ms`,
  `integration_ms` (force+position integration), `step_total_ms`.
- Counts: `islands`, `bodies_awake`, `bodies_sleeping`,
  `constraints`, `points_solved`, `dormant_points_skipped`,
  `warm_start_hits`,
  `warm_start_misses`, `velocity_clamps`, `substeps_used`,
  `ccd_substep_clamps`, `pairs_reused_frozen`, `wakes`, `sleeps`,
  surface counters (4), teleport counters (6).
- Timing uses `std::chrono::steady_clock` around stages; metrics
  are observability only and never feed back into simulation
  decisions (determinism preserved).

### 8.2 Before/after comparison

The 004 baseline is the dense scene (257 bodies / 2,356 pairs,
step P50 ~85–89 ms, broadphase+narrowphase only). The 005 bench
re-runs the identical scene with dynamics enabled and reports the
stage breakdown, plus the settled/sleeping steady state (the
governance claim: once the pile sleeps, solver+manifold cost
collapses and frozen reuse removes redundant narrowphase work;
broadphase remains). Same hardware/scene/config for both numbers;
shared-VM variance recorded in the evidence header as before.

### 8.3 Frozen-pair manifold reuse (correctness-preserving)

A candidate pair is **frozen** when both bodies are non-integrating
(static, sleeping dynamic, or kinematic with zero velocity) and
both transforms (position + orientation, bitwise) and shape
revisions equal the previous (sub)step's. Geometry identical =>
the previous manifold (or its absence) is exactly what narrowphase
would regenerate; the world reuses it and counts
`pairs_reused_frozen`. Any wake, teleport, shape change, or
transform change unfreezes the pair. The narrowphase engine API is
unchanged: the world calls `generate` on the non-frozen pair subset
and merges reused manifolds in canonical order. Failure atomicity
is preserved: if the subset generation hard-fails, the whole
previous set (including would-be-reused manifolds) stays published.
A dedicated test asserts reused manifolds are bitwise identical to
regenerated ones over a settled pile.

**Dormant-pair build skip (same correctness rule, solver side).**
A pair where neither body can move this substep (sleeping dynamics,
statics, kinematics at rest) would produce only inert constraints:
zero velocities and penetration already at slop equilibrium. The
build therefore samples the two surfaces per point and checks wake
relevance exactly as the wake pass does (surface revision change,
approach speed, tangential slip from surface velocity, optional
impulse threshold). Wake-relevant pairs fall through to the full
constraint build; all other dormant points retain their persistent
points, island edges, and warm-cache impulses, and skip effective-
mass/tangent/warm-start construction. Island membership (and thus
island-granular sleep/wake) is preserved through the retained
edges. `dormant_points_skipped` counts the skipped points, so the
governance claim is measurable: once a pile sleeps, manifold-build
and solver cost collapse to surface sampling plus broadphase.

## 9. Settings additions

`SolverSettings` gains (validated, profiled, step-boundary applied
like existing fields):

- `linear_damping` [0, 10] 1/s, default 0
- `angular_damping` [0, 10] 1/s, default 0
- `max_position_correction_m` (0, 1] m, default 0.2
- `wake_impulse_threshold_ns` [0, 1e6], default 0 (0 = derive from
  sleep speed and body mass)
- `enable_warm_starting` bool, default true
- `enable_sleeping` bool, default true

Existing fields keep their meanings; `velocity_iterations` /
`position_iterations` now drive the real solver.

## 10. Acceptance gates G1–G8 (frozen thresholds)

All scenes: fixed step 1/60 s unless stated, gravity -9.81,
default solver settings unless stated. "Reference" = analytic
first-principles computation inside the test (never solver code).
Repeat runs: each scene runs twice; final body states must be
bitwise identical between runs.

- **G1 Basic motion integration**: free fall from rest, 60 steps:
  velocity matches semi-implicit Euler closed form `v = -g*dt*n`
  within 1e-6 relative; position matches the discrete sum within
  1e-6 m. Horizontal projectile: x displacement = v0*t within
  1e-6 m. Angular: torque-free spin keeps angular velocity within
  1e-6 rad/s and orientation advances by the analytic angle within
  1e-4 rad over 60 steps. Damping: v(t) = v0/(1+d*t) discrete form
  within 1e-5 relative.
- **G2 Impulse/friction/restitution**: head-on elastic spheres
  (e=1): momentum conserved within 1e-4 relative, kinetic energy
  within 1e-3 relative after separation. Restitution drop test:
  rebound apex height ratio within 5% of e^2 for e in {0.3, 0.6,
  0.9} (discrete-integration tolerance stated in test). Friction
  stop: box sliding at 3 m/s on mu_d=0.4 plane stops within 7% of
  `v^2/(2*mu_d*g)` and then does not creep (drift < 1e-4 m over
  2 s). Static hold: box on 20-degree slope, mu_s=0.5: no slide
  (drift < 1e-4 m / 5 s). Pure penetration step changes real
  velocity only via gravity+solve (position correction isolation
  assertion).
- **G3 Multi-point stack stability**: 10-box tower (1 m boxes,
  mu=0.6) settles: after 5 s every box speed < 1e-3 m/s, max
  penetration <= slop + 1 mm, tower top within
  `[nominal - 9*slop - 1 cm, nominal + 1 cm]` (each of the 9
  interfaces rests at slop depth by design, so slop compression is
  accounted, not hidden), no box displaced horizontally > 2 mm
  from its settle pose over the following 5 s; island sleeps.
  5x5 pyramid (15 boxes): same bounds, all boxes remain in the
  pyramid footprint.
- **G4 Eight scenes**: the scenes of section 11, each with its
  stated thresholds; sphere rolling reaches rolling-without-
  slipping (|v - w×r| < 2% of v) and rolling distance within 5% of
  the friction-model reference; slope slide acceleration within
  5% of `g(sinθ - mu_d cosθ)`; capsule settles to a stable pose
  (speed < 1e-3 m/s, penetration bounded) from standing and lying
  starts; high-density pile: all bodies finite, max penetration
  <= 2*slop + 2 mm after settle, island(s) sleep, step cost
  reported.
- **G5 Teleport velocity policies**: Preserve keeps velocity
  bitwise (pre-boundary read vs post-commit state, gravity of the
  commit step accounted analytically); Reset zeroes both
  velocities; Set applies exact values; Transform rotates velocity
  by the orientation delta within 1e-6; commit applies only at the
  boundary (mid-step queue leaves state untouched until step);
  destroyed-body commit drops with zero partial writes; old
  contacts invalidated (manifold set contains no pre-teleport
  manifold for the body after the commit step); `BodyTeleported`
  event carries the policy; adapter end-to-end: service teleport
  with SetVelocity lands with the set velocity at the boundary
  step (E-005 pre-verification at physics level).
- **G6 Surface interface**: ice (mu_d=0.05) vs stone (mu_d=0.6)
  stopping distances ratio within 10% of inverse friction ratio;
  snow sinkage: body sinks measurably (> 5 cm) into loose snow,
  compaction feedback reduces sinkage over 3 s, final sinkage
  within 20% of the compacted-state model value, body never sinks
  below surface depth; moving surface carries a resting box to
  >= 95% of surface velocity; missing provider falls back to body
  material (identical trajectory to material-only run, bitwise);
  illegal sample (negative friction / NaN / mu_s < mu_d) rejected
  and counted, trajectory equals fallback; stale sample rejected
  and counted; provider revision change wakes a sleeping island
  resting on that surface.
- **G7 Islands/sleep/wake**: two separated piles form two islands
  and sleep independently (one woken by impulse, the other stays
  asleep, bitwise unchanged); wake by impact (falling box wakes
  the pile it hits, island-granular); wake by teleport; sleeping
  island under gravity for 10 s: zero drift, zero wakes; static
  bodies never appear as island members; island count/membership
  deterministic across worker counts.
- **G8 Performance/determinism regression**: fixed-input repeat
  runs bitwise identical (positions, orientations, velocities,
  sleep states); worker counts 1/2/4/8 produce bitwise identical
  dynamics results on the eight scenes; large-coordinate scene
  (single box drop+slide at offset +100 km in x/z) matches the
  origin-scene trajectory within 1e-3 m (solver math is double;
  the residual is the float region-local narrowphase contact
  geometry, bounded and stated);
  extreme mass ratio 1:10000 collision: finite, momentum conserved
  1e-3 relative, no velocity clamp triggered at moderate speeds;
  no NaN/Inf in any scene state at any step (asserted per step);
  body destruction mid-contact and region unload/load interleaved
  with teleport complete without stale manifolds or crashes;
  dense-scene stage timings reported against the 004 baseline
  (section 8.2) with correctness gate missed=0 retained.

## 11. Eight acceptance scenes (definitions)

1. **Static ground stacking**: 1 m box dropped 0.5 m onto plane;
   settles at penetration <= slop+1mm, sleeps.
2. **Multi-layer box stacking**: 10-box tower + 5x5 pyramid (G3).
3. **Sphere rolling**: sphere r=0.5 on 10-degree slope, mu=0.5:
   rolls without slipping; flat-ground roll from initial spin.
4. **Capsule motion**: capsule dropped standing (tips or stands,
   settles stable), dropped lying (rolls to rest), capsule sliding
   on slope with friction.
5. **Slope motion**: box on slopes 15/25/35 degrees with mu_s=0.5,
   mu_d=0.4: hold at 15 (tan=0.268<0.5), slide at 25/35 with
   analytic acceleration.
6. **Elastic collision**: equal-mass spheres swap velocities;
   1:3 mass ratio matches analytic post-collision velocities
   within 2%.
7. **High mass ratio**: 1 kg sphere vs 1000 kg sphere at moderate
   speed; analytic velocities within 2%, heavy body displacement
   bounded, no explosion; 1:10000 in G8.
8. **High-density dynamic scene**: 120 mixed boxes/spheres dropped
   into a walled bin (static boxes + plane); settles, sleeps,
   bounded penetration, stage timings recorded. Plus the 004
   257-body dense scene re-run with dynamics for the before/after
   comparison (bodies dynamic, dropped pile).

## 12. Known limitations (stated, not hidden)

- Tangent mass matrix uses per-tangent diagonal effective masses
  (3.1); convergence relies on iteration. Stack/rolling tests
  bound the observable error.
- CCD is substep-based with a settings cap; beyond the cap,
  thin-body tunneling at extreme speeds remains possible (counted
  when the cap binds). Swept TOI solving is future work.
- No joints, no soft bodies, no fluid coupling in 005.
- Solver is sequential; island-parallel solving is future work
  (determinism first). Broadphase/narrowphase parallelism is
  unchanged.
- Kinematic-vs-dynamic pushing semantics (character policy) are
  enforced by WF-M5-006's controller; 005 provides the impulse
  channel and infinite-mass kinematic constraints only.
- GPU/Windows/macOS/real-display performance remains NOT VERIFIED;
  all timings are shared-VM CPU numbers with recorded load.

## 13. Implementation record (findings during WF-M5-005)

- Separation is tracked from the narrowphase value plus anchor
  displacement (`sep0 + ((pb-pb0)-(pa-pa0))·n`); raw anchor
  distance is never used, because plane anchors carry the contact
  point in plane-local coordinates, not surface points.
- Manifold persistence keeps face-contact corners as speculative
  constraints while tracked separation stays within a 1 cm margin
  (speculative velocity target `-sep/h`); without it, 1-point
  manifolds made stacks rock.
- Snow sinkage needs a velocity target, not only a positional
  allowance: soft surfaces permit approach at a bounded sink rate
  `min(0.25 m/s, 0.2*remaining/h)` until the sinkage allowance is
  consumed, otherwise the velocity solve cancels approach at first
  touch and the body never sinks.
- Wake on surface-revision change compares persistent-point
  revisions across substeps (sleeping constraints are dropped from
  the warm cache, so a warm-cache check cannot see the change).
  Tangential slip above the sleep threshold also wakes, so a
  moving surface cannot drag a sleeper silently.
- Constraint build counts sleeping dynamics at real mass
  (`effective_mass_potential`) so their constraints survive to the
  wake pass and island construction; effective masses are refreshed
  after waking.
- A full 2x2 tangent block solve and a Baumgarte velocity bias
  were both implemented, measured against the G3/G4 gates, and
  rejected: the block solve oscillates across face-manifold
  points, and the bias made tower rocking worse. The shipped
  solver uses per-tangent diagonal solves with tolerance iteration
  (break when the max per-point velocity correction falls below
  2e-5 m/s; cap `velocity_iterations=64`), plus
  `position_iterations=7`, `position_correction_beta=0.3`.
- Zero-on-sleep intentionally dissipates sub-threshold velocity;
  the G4/G8 momentum-conservation scenes therefore run with
  sleeping disabled (recorded in the tests) so the gates measure
  impulse conservation, not sleep policy.
- Dynamics exposed two pre-existing test-scene fragilities, fixed
  in the tests without weakening frozen gates: (1) bodies placed
  exactly on a 500 m chunk boundary can drift across it under
  friction micro-impulses and flip home-region residency, so
  narrowphase test worlds now activate the four chunks around the
  origin and use zero gravity + zero slop where exact registered
  geometry is asserted; (2) exact-touch GJK/EPA contact generation
  is degenerate, so the worker-determinism scene spawns at slop
  penetration and captures its reference after settling/sleep.
- First dense-scene measurements showed the sleeping steady state
  still paying full constraint-build cost (33k points rebuilt per
  step) and the velocity solve recomputing `R * I^-1 * R^T` per
  point per iteration. Both were fixed without changing solver
  semantics: world inverse inertia is cached per body per phase
  (refreshed when position correction rotates a body), warm-cache
  keys are computed once per point, the material fallback surface
  is converted once per body per substep, and dormant pairs skip
  constraint construction under the wake-relevance rule above.
- Manifolds can carry duplicate feature points (same pair,
  sub-shapes, and feature id at distinct positions from clipping).
  Warm-cache identity therefore includes the shape-local anchors
  quantized to 1 mm, so duplicates warm-start independently;
  persistence identity stays feature-based (one speculative point
  per feature). Without the anchor distinction, stack settling
  depended on warm-cache tie-breaking among duplicates.
- Resting penetration equals contact slop by design; exact
  raycast/shapecast distance assertions in pre-005 tests assumed
  bodies never moved, so those scenes now freeze dynamics
  explicitly (zero gravity / zero slop / static bodies) with the
  reason recorded at each site.
