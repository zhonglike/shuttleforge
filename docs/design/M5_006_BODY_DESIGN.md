# WF-M5-006 — WEFT BODY Character Controller Design

- Status: VERIFIED (GPT closing review 2026-12-09,
  `docs/reviews/M5_006_CLOSING_REVIEW.md`); character teleport
  integration continues in WF-WORLD-001 E-006 (teleport design
  section 20)
- Authority: ADR-0012 §9 (kinematic capsule decision,
  `CharacterInteractionPolicy`, review ruling 6), ADR-0012 §7
  generation rule 4 (006 sweeps run in the step query phase after
  that step's generation is published), WF-M5-005 solver/surface
  contracts.

## 1. Scope and non-scope

WEFT BODY is the engine's kinematic character controller: a
character body (registered with `BodyDesc.character = true`,
Kinematic) whose motion is owned by the controller and resolved
by swept collide-and-slide against real collision shapes. It
covers ground/slope/step/ceiling handling, jump/fall/land state,
pushing dynamic bodies under `CharacterInteractionPolicy`, being
carried by moving ground and by the explicit external-impulse
channel, surface-aware locomotion (friction/support/sinkage from
the WF-M5-005 surface interface), teleport consistency, and the
full contact/push/teleport/destruction lifecycle.

Non-scope: character animation, camera, input devices, vehicles
(later module configures the same policy surface), character
persistence file format (WF-M5-008; §11 records the state seam),
cross-region character migration policy (WF-M5-007; the
controller already runs per-region through the normal body
migration path).

Forbidden (closing-review boundary): directly writing rigid-body
internal positions to bypass collision; animation/interpolation
masking collision failure; presenting controller movement as
physics verification. The controller moves exactly one body —
its own character — and only through swept, collision-checked
displacement. Dynamic bodies are affected exclusively through
the formal impulse channel (`apply_impulse` semantics) and the
solver's own kinematic-contact response.

## 2. Architecture

### 2.1 Ownership and step placement

`PhysicsWorld` owns one controller state per attached character
(`std::map<BodyId, CharacterControllerState>`, BodyId order =
deterministic processing order). The character phase runs inside
`step_once()` **after** the dynamics substeps (whose final
collide stage publishes the step's broadphase generation and
contact set) and **before** snapshot publication. This is the
ADR-0012 §7 step query phase: sweeps read the generation
published for this step and current-step body positions. The
character's swept displacement is written to its body record;
the snapshot published for the step therefore contains the
post-move character transform.

Consequences, stated honestly:

- Solver constraints for character↔dynamic pairs in the *next*
  step are built from manifolds published at this step's collide
  stage (pre-character-move poses). Manifold anchors are
  shape-local and the solver recomputes separation from current
  poses, so the constraint remains geometrically meaningful; a
  contact first created by the character's own move receives its
  solver response one step later. The controller's bounded push
  impulse (§6) covers the immediate response. This one-step
  solver latency for newly created character contacts is a
  documented property, not a hidden defect.
- The character body does not integrate in the dynamics substeps:
  `SolverBody.character` bodies skip position integration (the
  controller owns their motion), and their solver angular
  velocity is zero (orientation is gameplay-owned and changes
  only between steps via `set_body_orientation`). Their solver
  linear velocity is the previous step's actual velocity
  (displacement / dt, written back by the controller), which is
  what pushes dynamics through kinematic contacts.

### 2.2 Query path (no private index, no bypass)

All collision judgement uses WF-M5-004 exact geometry over
WF-M5-003 candidate screening:

- Candidates: `query_aabb` over the character's swept AABB
  (shape bounds at start ∪ end placement, expanded by
  skin + step height + snap distance), filter excludes the
  character itself, includes sleeping bodies, class mask all.
  Layer/mask filtering uses the character body's
  `CollisionFilter` (symmetric rule), so a character never
  collides with bodies its filter excludes — and the solver
  applies the same filter to the pair, keeping both paths
  consistent.
- Per candidate: `shapecast_pair` (sweep), `overlap_pair`
  (depenetration/penetration checks) in a character-centered
  float frame (offsets relative to the character's world
  position; double-precision world positions are converted once
  per candidate, keeping float error local to the character).
- Hard geometry failures (named `Error` from a pair query) abort
  the character's move for the step: the character stays in
  place, a `QueryFailed` character event is emitted with the
  error code, and a counter increments. Algorithm failure is
  never read as "no collision" (004 contract).

Character shapes: Sphere, Box, Capsule, ConvexHull, Compound
(the convex cast set of `shapecast_pair`). Plane, TriangleMesh,
and HeightField character shapes are rejected at attach with
`InvalidArgument` (surface shapes are not cast volumes). The
ADR-0012 default authoring shape is the capsule; Box and
Compound are first-class (task boundary).

### 2.3 Public API (PhysicsWorld)

- `attach_character(BodyId, CharacterConfig) -> Status` —
  validates: body registered, `character == true`, Kinematic,
  shape present and castable, config in range (named
  `InvalidArgument` per field). Re-attaching an attached body is
  `AlreadyExists`.
- `detach_character(BodyId) -> Status` — removes controller
  state; the body remains a plain kinematic body. Detaching an
  unattached body is `NotFound`.
- `set_character_config(BodyId, CharacterConfig) -> Status` —
  validated; applies from the next character phase; the applied
  step is recorded in the state readout.
- `set_character_input(BodyId, CharacterInput) -> Status` —
  stores the input consumed by subsequent character phases.
  `jump_requested` is edge-triggered: consumed by the first
  phase that sees it, then cleared.
- `character_state(BodyId) -> Result<CharacterState>` — readout
  (§8).
- `apply_character_impulse(BodyId, Vec3 impulse_ns) -> Status` —
  the explicit external-impulse channel (explosions, knockback):
  adds `impulse / config.mass_kg` to the character's own
  velocity, counted. Physics never writes character velocity on
  its own (ADR-0012 §9); this channel and locomotion are the
  only writers.
- `drain_character_events() -> std::vector<CharacterContactEvent>`
  — deterministic order (step, character BodyId, emission
  order).
- `surface_sample_at(BodyId, WorldPosition, Vec3 normal) ->
  SurfaceMaterial` — public surface resolution (state provider →
  material provider → body material fallback, with the 005
  validation/staleness counting), extracted from the solver's
  resolution path so controller and solver read identical
  surface truth.

Character bodies without an attached controller behave exactly
as before 006 (scripted kinematic velocity). Attaching is the
opt-in that transfers motion ownership to the controller.

## 3. Configuration

`CharacterConfig` (all values validated, named per-field errors):

| Field | Default | Range | Meaning |
|---|---|---|---|
| `max_speed_mps` | 6.0 | (0, 100] | horizontal speed cap (surface-scaled, §7) |
| `max_acceleration_mps2` | 30.0 | (0, 1000] | ground acceleration toward wish velocity (traction-capped, §7) |
| `air_acceleration_mps2` | 8.0 | (0, 1000] | airborne horizontal acceleration |
| `jump_speed_mps` | 5.5 | [0, 50] | vertical velocity set on jump |
| `gravity_scale` | 1.0 | [0, 10] | multiplier on world gravity |
| `max_fall_speed_mps` | 50.0 | (0, 500] | terminal fall speed |
| `max_slope_degrees` | 50.0 | [0, 89] | walkable slope limit (ADR default) |
| `step_height_m` | 0.35 | [0, 2] | maximum step-up height (ADR default) |
| `snap_distance_m` | 0.3 | [0, 2] | ground snap distance while grounded |
| `skin_width_m` | 0.01 | (0, 0.1] | sweep stop margin |
| `mass_kg` | 80.0 | (0, 1e5] | character mass for impulse channel and push computation |
| `max_slide_iterations` | 4 | [1, 8] | collide-and-slide iteration cap (ADR: 4) |
| `stick_speed_mps` | 2.0 | [0, 20] | downward velocity while grounded (ground stick) |

`CharacterInput`: `wish_velocity` (world m/s; only the
horizontal components drive locomotion — vertical motion is
owned by jump/gravity/ground logic), `jump_requested` (bool,
edge-triggered). The wish velocity is clamped to the effective
max speed; input never teleports the character.

## 4. Movement solve (per character, per step)

Notation: `dt` = world step seconds, `g` = |gravity_y| ×
`gravity_scale`, own velocity `v` (character-relative, stored),
carry velocity `c` (§6.3), total velocity `v + c`.

1. **Depenetrate.** Overlap-test the character at its current
   placement against candidates. For each penetrating candidate
   (deepest first, BodyId tiebreak), push out along the overlap
   normal by depth + skin, at most 4 iterations total. If
   penetration remains after the budget, emit
   `DepenetrationFailed`, set `stuck`, and skip movement this
   step (named failure, never a silent teleport). Depenetration
   respects policy `Ignore` (ignored bodies do not depenetrate).
2. **Ground probe.** Downward shape cast from the current
   placement, distance = skin + (was grounded and not jumping ?
   snap_distance : ground_tolerance 0.02 m). The nearest
   non-ignored hit with normal `n`:
   - `n.y >= cos(max_slope)` → walkable ground: grounded
     candidate, ground body/normal/point recorded, surface
     sampled (§7).
   - otherwise → steep contact: slope state (§5.2).
   The probe uses exact shape casts — ground truth never comes
   from visual position.
3. **Velocity update.**
   - Horizontal (grounded): accelerate `v.xz` toward the
     clamped wish velocity. Acceleration magnitude is
     traction-capped (§7): accelerating uses
     `min(max_acceleration, mu_static * g * support_factor)`;
     decelerating (wish slower than current speed or opposing)
     uses `mu_dynamic * g * support_factor` (friction-limited
     stopping). On a walkable slope the wish velocity is
     projected onto the ground plane before comparison, so
     uphill/downhill speeds are slope-plane speeds.
   - Horizontal (airborne): accelerate toward wish with
     `air_acceleration` (no friction stop; wish clamp still
     applies to the target, existing excess speed decays only
     through the acceleration limit toward the wish).
   - Vertical: if grounded and jump requested → `v.y =
     jump_speed`, grounded clears, `LeftGround` event. If
     grounded → `v.y = -stick_speed`. If airborne → `v.y -=
     g * dt`, clamped to `-max_fall_speed`. On steep contact →
     slope slide acceleration (§5.2) replaces the grounded
     branch.
4. **Sweep-and-slide.** Displacement `d = (v + c) * dt`. Repeat
   up to `max_slide_iterations`:
   - Cast the character shape along `d` (remaining) against
     candidates. `Ignore`-policy dynamics are excluded from
     blocking (event still emitted on overlap, §6).
   - No hit: advance by `d`; done.
   - Hit at distance `t` with normal `n` (target surface normal
     toward the character): advance by `max(0, t - skin)` along
     `d`; record the contact (§6). Then slide: `d -= n (d·n)`.
     Slope rule: if `n` is not walkable and the slid `d.y > 0`,
     set `d.y = 0` (a steep face is a wall; projection must not
     manufacture climb). If `n.y < 0` (ceiling) and `v.y > 0`:
     `v.y = 0`, ceiling contact recorded. If `n` is walkable:
     ground contact refreshes (ground body/normal/surface).
   - **Step-up attempt** (once per step, when grounded or in
     slope contact, the blocking hit is non-walkable, and
     horizontal remaining motion exceeds epsilon): lift by
     `step_height`, cast forward by the remaining horizontal
     displacement, cast down by `step_height + skin`. Accept
     iff the lifted placement is penetration-free, the forward
     cast reaches at least the un-lifted advance, and the down
     cast finds walkable ground. On accept, the character ends
     at the stepped placement and slide continues from there.
     On reject, the un-lifted slide result stands.
5. **Ground snap.** If the character was grounded at phase
   start, did not jump, and `v.y <= 0`: cast down
   `snap_distance + skin` from the new placement. A walkable
   hit moves the character down to `hit - skin` and keeps
   grounded (downhill and stair descent stay glued). No hit →
   airborne from next step (`LeftGround` when the state flips).
6. **Write-back.** Body position = final placement;
   `desc.linear_velocity` = (final − start) / dt (actual
   velocity, the solver's kinematic velocity for the next
   step); `desc.angular_velocity` unchanged (gameplay-owned
   facing; solver treats character angular velocity as zero,
   §2.1). Own velocity `v` persists in controller state.
   Migration flag set when the home chunk changed. Grounded
   transitions emit `Landed` / `LeftGround`.

The character's final placement is always penetration-checked:
after the slide loop, an overlap test verifies no penetration
beyond skin against blocking candidates; residual penetration
feeds the next step's depenetration (and is counted), it is
never silently accepted as a rest state.

## 5. Ground, slopes, steps, air

### 5.1 Grounded

Grounded means: the ground probe (or a walkable sweep contact
this step) found support with `n.y >= cos(max_slope)` within
probe distance, and the character is not jumping. Grounded
characters stick (`v.y = -stick_speed` before the move, snap
after it), so walking downhill and down steps ≤ snap distance
does not flicker airborne. `Landed` fires on the
airborne→grounded transition with the impact speed
(|v.y| at landing) recorded.

### 5.2 Slopes

- Walkable (angle ≤ max_slope): normal locomotion on the slope
  plane. Standing still requires `tan(angle) <= mu_static` of
  the ground surface pair for no slip: the grounded branch
  applies gravity's slope-parallel component each step and
  friction (traction cap) cancels it when static friction
  suffices — implemented as: slope-parallel gravity accel
  `g_parallel = g * sin(angle)` downhill; friction accel
  capacity `mu_static * g * cos(angle) * support_factor`; net
  slide accel `max(0, g_parallel - capacity)` when the wish
  velocity is zero. With nonzero wish, locomotion accel (§4.3)
  already accounts traction; the slope-parallel gravity term is
  added to own velocity before the wish approach, so uphill
  climbing is slowed by gravity and downhill is assisted —
  both bounded by the traction cap.
- Steep (angle > max_slope): not grounded. The character
  slides: acceleration along the downhill direction
  `a = g * (sin(angle) - mu_dynamic * cos(angle))` when
  positive (kinetic friction), integrated into own velocity;
  the sweep slide rule (§4.4) prevents climbing. Walking into
  a steep slope from below is wall-blocked; landing on a steep
  slope transitions to sliding, not grounded.

### 5.3 Steps

Step-up per §4.4 (height ≤ `step_height_m`, walkable landing,
penetration-free lift). Step-down is ground snap (§4.5) up to
`snap_distance_m`; deeper drops become falls. A step taller
than `step_height_m` blocks like a wall.

### 5.4 Air

Jump sets `v.y = jump_speed` only from grounded (no double
jump; airborne jump requests are consumed and ignored, counted
as `jump_requests_ignored`). Falling integrates gravity with
terminal clamp. Landing requires a walkable ground probe hit
after downward motion; landing on a steep slope enters slope
slide; landing impact speed is reported in the `Landed` event
(gameplay decides fall damage — physics reports facts).

## 6. Dynamic interaction

Policy resolution is the existing
`resolve_character_interaction` (ADR-0012 §9): Static and
non-character Kinematic always Block; character vs character
Block + slide; Dynamic uses its effective
`CharacterInteractionPolicy` (per-body override else world
default).

### 6.1 Character pushes dynamic (Push)

On a sweep contact with a Push-policy dynamic body, the
controller applies one bounded impulse per contact-step:

```
closing = -( (v_char - v_body) . n )      // > 0 when approaching
J = min(policy.max_push_impulse_ns, mass_kg * closing)
```

applied at the contact point through the formal impulse path
(wakes the body/island, angular response about the COM). The
character still stops/slides at the contact this step; the
dynamic body moves under the impulse and solver response in
subsequent steps, opening the path. A Push body backed against
a wall therefore blocks the character once it cannot move —
pushing is physical, not a pass-through. Impulse magnitude,
cap enforcement, and wake behavior are counted and emitted
(`Pushed` event). Sleeping bodies wake through the impulse
path only (island wake is never bypassed).

### 6.2 Block / GameplayEvent / Ignore

- **Block**: contact stops/slides the character; no impulse.
  The body still wakes if the character's solver contact in the
  next step demands it (kinematic contact with nonzero
  character velocity wakes via the solver's wake pass — formal
  channel, not a bypass).
- **GameplayEvent**: contact stops/slides; no impulse; a
  `Contact` event with impact data (closing speed, point,
  normal) is emitted for gameplay response (projectiles,
  damage, knockback decisions belong to gameplay).
- **Ignore**: the body does not block the sweep and does not
  depenetrate the character; overlap emits a `Contact` event
  when the policy enables events. Solver pairs between the
  character and an Ignore body still follow the broadphase
  filter rules (the policy governs the controller, not pair
  generation).

### 6.3 Dynamic/kinematic affects character

Ordinary dynamics never displace the character (kinematic,
infinite mass — ADR ruling 6). The three explicit channels:

1. **Ground carry**: when grounded on a moving body (Dynamic or
   Kinematic), carry velocity `c` = ground body's velocity at
   the contact point (linear + angular × r), plus the surface
   sample's `surface_velocity` when present. Carry moves the
   character with the platform; own velocity stays relative.
   A platform accelerating out from under the character leaves
   it airborne via the normal probe (no glue beyond snap).
2. **External impulse channel**: `apply_character_impulse`
   (§2.3) — gameplay-applied knockback/explosions. The
   resulting velocity is then subject to normal locomotion
   (friction stops it over the analytic stopping distance).
3. **Impact events**: a dynamic body striking the character
   produces solver contacts (next-step manifold) and, when the
   character's sweep or depenetration encounters it, controller
   contact events with closing speed. The character is not
   moved by the impact; gameplay may answer with the impulse
   channel. This asymmetry is the ADR ruling, stated here so
   tests pin it.

### 6.4 Character vs character

Block + slide for both (each sweep treats the other as a
blocking kinematic). No solver involvement, no push impulses
between characters. Deterministic order (BodyId) makes
head-on resolution reproducible; neither character penetrates
the other beyond skin.

## 7. Surface-aware locomotion

Ground surface is sampled through `surface_sample_at` at the
ground contact point (005 resolution order and counting). The
character's own body material does not blend: locomotion reads
the ground side's surface (the character is the moving agent;
its material governs solver contacts, not its gait). Derived
factors (all deterministic functions of the sample):

- `support_factor = clamp(support_strength * (0.5 + 0.5 * compaction), 0.05, 1)`
  — scales traction caps (§4.3, §5.2).
- `sinkage_m = clamp(surface_depth_m * deformation_response * (1 - support_strength), 0, 0.6)`
  — the ground probe and snap targets are lowered by sinkage:
  the character rests sunk into deformable surfaces (snow)
  instead of floating on the undeformed surface. Sinkage is
  recomputed from the live sample each step (compaction
  feedback through `report_contact_load` is reported for
  character ground contacts with load `mass_kg * g * dt`, so
  snow compacts underfoot through the same channel as solver
  contacts).
- Effective max speed: `max_speed * (1 - 0.5 * clamp(sinkage_m / 0.3, 0, 1))`
  — deep sinkage drags locomotion (floor 50% of configured).

On hard surfaces (depth 0 or support 1) every factor reduces
to the material-only model: stopping distance
`v^2 / (2 * mu_dynamic * g)`, traction cap `mu_static * g`.
Snow (low mu, low support, depth > 0) measurably lengthens
stopping distance, lowers top speed, and sinks the character —
from the same formulas, never a snow-specific branch.

Airborne characters sample no surface (factors default to the
hard-surface model; air control is surface-independent).

## 8. State, events, metrics

`CharacterState` readout: attached, grounded, slope_contact,
ceiling_contact, stuck, ground_body, ground_normal,
ground_slope_degrees, ground_surface_type, own velocity,
actual velocity (last step), carry velocity (last step),
config applied step, counters (steps_moved, contacts_total,
pushes_total, last_push_impulse_ns, depenetration_failures,
query_failures, jump_requests_ignored, landings).

`CharacterContactEvent`: kind (`Contact`, `Pushed`, `Landed`,
`LeftGround`, `DepenetrationFailed`, `QueryFailed`,
`Detached`), character, other body, world point, normal,
impulse_ns (Pushed), closing_speed_mps, step_index. Events are
emitted only when the resolved policy enables them (Contact /
Pushed), except lifecycle kinds (Landed/LeftGround/
DepenetrationFailed/QueryFailed/Detached) which always emit.

Aggregate counters join `PhysicsStats` (characters_attached,
character_contacts, character_pushes, character_query_failures,
character_depenetration_failures).

## 9. Teleport and lifecycle consistency

- Teleport commits apply at the step boundary (005 queue)
  before the character phase of that step. On commit to a
  character body, controller state resets deterministically:
  grounded/slope/ceiling cleared, ground body cleared; own
  velocity follows the commit's velocity policy (Preserve keeps
  own velocity; Reset zeroes; Set replaces own velocity with
  the set value; Transform rotates own velocity by the
  orientation delta — mirroring the body-velocity semantics of
  005 §6). Depenetration runs at the next character phase
  before any movement, so a teleport into geometry resolves by
  push-out or named failure, never by silent interpenetration.
  The controller does not modify the teleport transaction
  contract; WORLD E-005 consumes the same boundary semantics.
- Direct `set_body_position` on an attached character (editor /
  script path) likewise clears grounded state; velocity is
  preserved; depenetration applies next phase. TeleportService
  remains the formal gameplay path.
- Body destruction (`unregister_body`, region deactivation):
  controller state is removed, a `Detached` event is emitted
  (reason BodyDestroyed), no dangling references. Region
  deactivation captures the body record (including character
  flag and velocities) through the existing chunk-state path;
  controller locomotion state (grounded, own velocity) is
  rebuilt on re-attach — the persistence seam for full
  controller state is recorded for WF-M5-008 (character state
  joins `PhysicsBodyRecord` there; 006 exposes
  `CharacterState` as the capture source).
- Ground body destruction while standing: next probe finds no
  ground → airborne → falls. No stale ground references.
- Region inactivity: a character whose home region is inactive
  does not move (dormant, like other bodies); input is retained
  but unapplied until reactivation.

## 10. Determinism

Characters process in BodyId order; candidates sort by BodyId;
sweep tie-breaks by (distance, BodyId); all math is
double-precision accumulation over float geometry results from
004 pair functions (same inputs → same outputs). The controller
runs single-threaded in the step query phase, so results are
worker-count independent by construction. Fixed input scripts
reproduce bitwise-identical character trajectories within a
build (acceptance B13).

## 11. Acceptance matrix

Each case: repeatable input, independent analytic reference
(computed in the test from first principles, never controller
code), stated thresholds, repeat-run determinism. Tag `[body]`.

| ID | Case | Reference / threshold |
|---|---|---|
| B1 | Flat walk: accelerate to max speed, cruise, stop | speed reaches max ±5%; stopping distance `v²/(2·mu_d·g)` ±10% |
| B2 | Walkable slope up/down; stand on slope | climbs 30° slope; standing slip < 1 cm over 2 s when `tanθ ≤ mu_s`; slides when `tanθ > mu_s` |
| B3 | Steep slope (60°) slide | slide accel `g(sinθ − mu_d·cosθ)` ±15%; never climbs |
| B4 | Step up 0.35 m / blocked 0.5 m; step down | climbs 0.35; 0.5 blocks (advance < 1 cm past face); descends 0.3 without airborne flicker |
| B5 | Jump/fall/land | apex `v²/(2g)` ±5%; airtime `2v/g` ±2 steps; Landed event with impact speed |
| B6 | Ceiling | upward jump under ceiling: vy zeroed at contact, no penetration |
| B7 | Push crate (Push) / heavy crate (Block) / wall-backed crate | crate displaced > 0.2 m; impulse ≤ cap every step; Block crate: character advance stops; wall-backed: character stops once crate wedged |
| B8 | Moving platform carry | character displacement = platform displacement ±1 cm over 2 s; platform stops → character stops |
| B9 | External impulse knockback | Δv = J/m ±2%; stopping distance analytic ±10% |
| B10 | Snow surface (mu_d 0.1, support 0.4, depth 0.3) | stopping distance ≥ 3× hard floor; top speed < hard floor; rest height sunk by sinkage ±2 cm |
| B11 | Teleport (queue commit, each velocity policy) | position exact at boundary step; grounded cleared then re-lands; velocity per policy ±2% |
| B12 | Lifecycle: destroy character / destroy ground / detach | Detached event; falls after ground destroyed; detached body no longer controller-moved |
| B13 | Determinism | scripted input sequence twice → bitwise-equal positions; broadphase/narrowphase workers 1 vs 4 → equal |
| B14 | Depenetration: spawn overlapped / embedded | overlap resolved to ≤ skin in ≤ 4 iterations; embedded → DepenetrationFailed event, position unchanged, finite state |
| B15 | Character vs character head-on | neither penetrates beyond skin + 1 mm; both slide/stop deterministically |
| B16 | Wall slide diagonal | slides along wall, forward progress along wall > 0, penetration ≤ skin |
| B17 | No tunneling: 30 m/s into 0.1 m wall | stops at wall face − skin ±1 cm |
| B18 | Sleeping crate push wake | crate BodyWoke emitted; crate moves; character not blocked after wake |
| B19 | Box and Compound character shapes | B1/B4 subset passes with Box and Compound characters |
| B20 | Query failure honesty | shape cook-version bump mid-run → QueryFailed event + character holds position (no silent pass-through) |

Performance note: character sweeps are O(candidates) exact pair
casts; M5-PERF-005 governance covers solver cost, character
cost joins the same stage-timing discipline (character phase
time recorded in metrics; no frame-budget claim is made here).

## 12. Implementation refinements (recorded during 006)

The acceptance run exposed five mechanism details that the
sections above did not pin down; they are recorded here as part
of the design contract (each is covered by the B-matrix):

1. **Rest separation, not cast distance.** Ground classification
   and snap use signed separation against a rest separation of
   `skin - sinkage_m`. Cast distance cannot express the sunk
   rest state (a sunk capsule starts overlapped, distance 0);
   separation can. Depenetration treats penetration up to
   sinkage against walkable ground as rest, not penetration.
2. **Stick along -normal.** The ground-stick velocity is
   applied along the negative ground normal. A -Y stick has a
   downhill tangential component on slopes that slide converts
   into creep, defeating static-friction hold (B2).
3. **Step-edge support.** A capsule resting on a step edge has
   a diagonal contact normal beyond the slope limit although
   it is genuinely supported. When the support point is at the
   capsule periphery and a flatter walkable top face exists
   within one step height in the travel direction, the contact
   counts as ground ("edge support") and the motor drives with
   the full acceleration budget (leg force through the combined
   edge+face contacts; the single-contact friction cone of the
   diagonal normal does not cap the climb). Edge support is
   sticky across the walkable-threshold crossing mid-climb
   (hysteresis), and never applies on continuous slopes (the
   forward probe there sees the same slope normal).
4. **Step-up guards.** Landing support may not rise more than
   `step_height_m` above the support the character came from
   (a taller obstacle is a wall even when the lifted capsule
   clears its edge diagonally), and step-up triggers only when
   the blocking normal opposes the travel direction (a support
   contact during edge descent must not re-trigger step-up and
   undo the descent). Ground snap tolerance is
   `max(snap_distance_m, step_height_m)` so stepping down a
   maximum step stays grounded.
5. **Accelerate-only air control.** Air/slope steering only
   adds velocity along the wish direction up to wish speed;
   it never brakes existing motion (approaching the wish
   velocity vector would cancel a slope slide at wish = 0).
   A cast that starts overlapped but moves tangentially/away
   from the surface does not block (a sunk capsule overlaps
   the ground plane; counting it would freeze locomotion).
6. **Stale own-shape guard.** A character whose own shape
   cook version is stale holds position with a named
   QueryFailed (ParseError): the broadphase generation
   excludes stale-version shapes, so sweeping would silently
   pass through geometry. Candidate-side staleness follows
   world broadphase semantics (stale bodies are absent from
   the generation; recook + re-register is the world-level
   recovery). Bodies cannot register against failed-cook
   shapes (bounds validation surfaces the cook error), so
   unavailable candidate geometry is named at the
   registration boundary (B20).

## 13. Implementation map

- `include/weftforge/physics/weft_body.h` — config, input,
  state, events, validation.
- `src/physics/weft_body.cpp` — controller phase logic.
- `PhysicsWorld`: controller registry + API (§2.3),
  `surface_sample_at` extraction, character phase in
  `step_once`, teleport-commit hook, destruction hook,
  `SolverBody.character` integration skip.
- Tests: `tests/test_physics_body.cpp` (`[body]`).
- Evidence: `docs/evidence/m5_006_*`.

VERIFIED at the WF-M5-006 closing review 2026-12-09
(`docs/reviews/M5_006_CLOSING_REVIEW.md`). GPU performance,
Windows/macOS runtime, and real-display verification remain
NOT VERIFIED under their own gates.
