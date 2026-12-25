# M8 Contract Formalization C1–C6 (DRAFT, freeze NOT applied)

GPT 2026-12-16 02:45: contract stays DRAFT; formalization
preparation approved. This maps each section to existing
evidence and remaining freeze blockers. Nothing here freezes
LUT tolerance or grants VERIFIED.

## C1 Lifecycle & resource ownership
Create→Configure→Start⇄Pause/Resume→Stop/Abort→Release;
flag-off = zero allocation + named fallback (REV-01 closed);
single ownership ledger, reverse rollback, double-release
named error, injected creation failure zero residue.
Evidence: test_rev_fixes, matrix9 R1/R2/R5/R7 (local+VM 9/9).
Freeze blocker: real RHI resource types not yet bound.

## C2 Generation & async tasks
Generation-tagged results; stale read = STALE_GENERATION named
error (REV-02 closed); registry bounded/convergent (10 gens);
cancel/complete/fail single terminal state (matrix9 R3/R4);
shutdown cancels in-flight before release.
Freeze blocker: real thread race NOT COVERED.

## C3 Scene linear output
Linear arbitrary units (sun≈1), exposure_applied=False;
EV/tonemap single-point responsibility in M9/LIGHT FX;
explicit view/units/color_space fields (REV-07 closed).
Freeze blocker: working color space / HDR range unselected.

## C4 LUT input domain & tolerance
Axes: sun [-2,60], view densified-horizon (ends 88°),
azimuth B targeted 23 planes (747,684B, preferred experiment
candidate). Dual-gate abs≤1e-3 OR rel≤3% is candidate rule
only, NOT frozen. Fresh independent review (seed 20261216):
uniform 100%, horizon 99.83%, az-offset 99.83%, low-sun HDR
100%, boundary 89.25% — all 43 fails at view=90° zenith
(clamp extrapolation past 88° axis end).
Freeze blockers: zenith domain rule (extend axis to 90° or
define domain), near-zero rel rule, per-domain thresholds,
independent-set pass standard, exception policy.

## C5 Threading & device recovery
Simulated failure rollback ≠ real RHI device-loss validation.
Contract must separate: simulated tests (done), device-loss
semantics (designed), real-device verification (NOT COVERED).
Freeze blocker: no real GPU/device-loss evidence.

## C6 Platform & fallback
Ubuntu-first; Windows VM foreground evidence scoped separate;
CPU prototype implies no Vulkan GPU claim. Float comparison
rule: platform-internal byte-identical required; cross-platform
numeric tolerance with stated bound; normalization must not
mask regressions (R7 digest difference registered).
Fallback: flag-off named fallback, never silent second path.

## Freeze application checklist (future)
C1–C6 evidence complete; LUT zenith resolved + fresh
independent pass; device-loss semantics reviewed; float
comparison bound stated; GPT freeze adjudication. Until then
DRAFT.
