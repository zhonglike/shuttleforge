# M8 Contract Batch-02: C1/C2 Freeze Candidates, C3 Decision, C5/C6

GPT 2026-12-16 02:53 ACCEPTED WITH CONDITIONS. Overall contract
remains DRAFT. Section freeze candidates are NOT whole-contract
freeze. Nothing here grants VERIFIED or freezes LUT tolerance.

## C1 Lifecycle & resource ownership — freeze candidate

Normative clauses proposed for section freeze:
1. Lifecycle: Create→Configure→Start⇄Pause/Resume→Stop/Abort
   →Release. Illegal transitions raise named lifecycle errors;
   no silent no-op, no implicit re-init.
2. Flag-off: zero M8 render-resource allocation, explicit
   stable status, named fallback; fallback never starts a
   second render path (REV-01 closed, 20 toggle cycles exact).
3. Single ownership ledger; creation failure rolls back in
   reverse order, zero residue, retry from clean state
   (matrix9 R2, per-position failure 1/2/3).
4. Double-release and foreign/alias release are named errors;
   rollback continues past a failing entry (REV-04 closed).
5. Shutdown order: cancel in-flight → await/resolve completion
   → release resources (matrix9 R5).
Evidence: test_rev_fixes, matrix9 R1/R2/R5/R7 local+VM 9/9,
REV closure matrix. Open dependency: binding to real RHI
resource types is C5 territory and stays NOT COVERED; C1
freeze covers semantics, not device resource behavior.

## C2 Generation & async tasks — freeze candidate

1. Every async result is generation-tagged. Reading a result
   from an invalidated generation raises STALE_GENERATION;
   old data is never silently returned (REV-02 closed).
2. Registry is bounded and convergent: continuous generations
   do not leak entries (10-generation bound evidenced).
3. Cancel/complete/fail resolve to exactly one terminal state
   under all six orderings (matrix9 R3).
4. Failure state is unified across paths (REV-03); invalid
   inputs raise named validation errors, NaN never propagates
   silently (REV-05).
Open dependency: real thread races NOT COVERED (C5). C2
freeze covers the state semantics as tested single-threaded
with injected orderings, not a thread-safety claim.

## C3 Scene linear output — color-space decision (candidate)

Decision proposed, NOT frozen, pending GPT adjudication:
- Working space: linear Rec.709 primaries (sRGB primaries,
  linear transfer). Rationale: matches SDR display chain and
  existing scene output; wide-gamut (Rec.2020/ACEScg) deferred
  until HDR display path exists — recorded as future option,
  not silently assumed.
- Units: dimensionless linear radiance, sun disc ≈ 1.0
  (existing convention, REV-07 explicit fields retained:
  view, units, color_space on every output descriptor).
- HDR semantics: values may exceed 1.0 (sun/glitter); no
  clamping in M8. Negative values are invalid input, named
  error, never clamped silently.
- Exposure/tonemap: single responsibility point in
  M9/LIGHT FX. M8 output carries exposure_applied=False;
  applying exposure inside M8 is a contract violation.
- Responsibility split: M8 = linear scene radiance only.
  LIGHT FX = exposure, tonemap, bloom/grade. M9 Capture =
  encoding of the tonemapped result + metadata recording the
  color_space/exposure actually applied.
Freeze blockers remaining: GPT decision on working space;
HDR range upper bound statement; LIGHT FX interface binding.

## C4 LUT domain — zenith resolved in experiment, not frozen

Zenith fix landed (lut_zenith.py): view axis extended to 90°,
view>=90 returns azimuth-independent canonical value (exact
invariance), 88–90 continuity + perturbation tested, fresh
seed 20261217 boundary 100% (old axis 93.2% same sets).
Tolerance still NOT frozen: near-zero rel rule, per-domain
thresholds, independent-set pass standard, exception policy
remain open. B-zenithfix memory 817,236B vs B-old 747,684B.

## C5 Threading & device recovery — evidence design only

Three layers kept separate, never substituted:
1. Simulated failure rollback — done (matrix9 R2/R6).
2. Device-loss semantics — designed: on device loss, in-flight
   async tasks resolve to named DEVICE_LOST terminal state,
   generation invalidated, resources released in ledger order,
   re-init requires explicit Create (no auto-recreate hiding
   state loss). NOT yet implemented against real RHI.
3. Real-device verification — NOT COVERED. No real GPU, no
   Vulkan device in current environments (VMware SVGA D3D11
   smoke only). Real thread-race testing also NOT COVERED.
Freeze blocked until layer 3 evidence exists.

## C6 Platform & fallback — candidate, depends on C5

Ubuntu-first; Windows VM foreground evidence scoped separately;
CPU prototype implies no Vulkan GPU claim. Float comparison:
platform-internal byte-identical required; cross-platform
numeric tolerance with stated bound (R7 digest difference
registered, normalization must not mask regressions).
Fallback: flag-off named fallback, never silent second path.
C6 candidate explicitly depends on unfinished C5 device
recovery; section freeze must carry that dependency note.
