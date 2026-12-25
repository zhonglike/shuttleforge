# M8 Contract: C1/C2 Section Freeze Text + C3 Color Spec

GPT 2026-12-16 03:01 PASS WITH CONDITIONS: C1/C2 section
freeze approved, C3 decision accepted pending formal spec,
C5/C6 block whole-contract freeze. Overall contract DRAFT.
Section freeze is NOT whole-contract freeze, NOT VERIFIED.

## C1 Lifecycle & resource ownership — SECTION FROZEN (text)

1. Lifecycle Create→Configure→Start⇄Pause/Resume→Stop/Abort
   →Release. Illegal transitions raise named lifecycle
   errors; no silent no-op, no implicit re-init.
2. Flag-off: zero M8 render-resource allocation, explicit
   stable status, named fallback; fallback never starts a
   second render path.
3. Single ownership ledger; creation failure rolls back in
   reverse order, zero residue, clean retry.
4. Double-release and foreign/alias release are named
   errors; rollback continues past a failing entry.
5. Shutdown: cancel in-flight → await/resolve completion →
   release resources.
Scope limit: interface/lifecycle semantics only. NOT a
guarantee of real RHI device recovery (C5, NOT COVERED).
If C5 evidence contradicts these semantics, C1 reopens;
"frozen" is not a shield.

## C2 Generation & async tasks — SECTION FROZEN (text)

1. Async results generation-tagged; reading an invalidated
   generation raises STALE_GENERATION, never silent old data.
2. Registry bounded/convergent across continuous generations.
3. Cancel/complete/fail resolve to exactly one terminal
   state under all orderings; shutdown drains in-flight
   before releasing dependencies; no double release or
   double completion under cancel/complete concurrency
   (injected-ordering evidence).
4. Unified failure state; named validation errors; NaN
   never propagates silently.
Scope limit: state semantics as tested with injected
orderings. Real thread races NOT COVERED (C5); no
thread-safety claim. C5 contradiction reopens C2.

## C3 Scene linear output — formal spec (decision accepted)

- Primaries/white point: Rec.709 primaries, D65 white.
  "Rec.709" here names primaries+white ONLY, not the
  BT.709 OETF and not sRGB transfer.
- Transfer: linear (identity) on M8 output. Input
  descriptors carry explicit transfer field; non-linear
  input must be linearized by the producer before M8.
- Units: dimensionless linear radiance; sun disc ≈ 1.0 is
  a normalization convention (reference radiance), not a
  physical unit claim. Descriptors carry view/units/
  color_space/exposure_applied fields (REV-07).
- HDR range: values >1.0 legal (sun/glitter), never
  clamped in M8. Negative values are invalid input →
  named error, never silently clamped. NaN/Inf invalid.
  No upper bound is asserted by this spec; downstream
  must not assume ≤1. (Linear Rec.709 ≠ complete HDR
  working-space spec; wide-gamut deferred, recorded.)
- Exposure/tonemap: single responsibility point in
  M9/LIGHT FX. M8 output exposure_applied=False always;
  applying exposure inside M8 violates contract. Double
  exposure is a defect class, tested by descriptor check.

## C4/C5/C6 status

C4 LUT: zenith fix accepted; freeze application prepared
separately (docs/reports/M8_LUT_FREEZE_APPLICATION.md),
tolerance NOT frozen. C5 real device loss/thread races
NOT COVERED, blocks whole freeze. C6 candidate, depends
on C5, cannot claim complete platform recovery.
