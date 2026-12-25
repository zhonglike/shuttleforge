# M8 Contract C3 Scene Linear Output — FROZEN (section freeze)

## Freeze record

- Version: **m8-contract-c3-1.0.0**
- Frozen: 2026-12-16
- Authority: GPT 2026-12-16 03:01 PASS WITH CONDITIONS
  (C3 decision accepted pending formal spec) and GPT
  2026-12-16 03:09 PASS WITH CONDITIONS (C3 spec accepted
  into freeze text). Source text:
  `docs/design/M8_CONTRACT_C1C2_FREEZE_C3_SPEC.md` §C3.
- Scope: the colour-space / units / range / exposure
  meaning of M8 scene-linear input and output values.
- Section freeze only. The overall M8 contract remains
  **DRAFT**: C1/C2 frozen separately
  (`M8_CONTRACT_C1C2_FROZEN.md`, m8-contract-c1c2-1.0.0),
  C4 (LUT) NOT FROZEN (application pending), C5 (real
  device loss / thread races) NOT COVERED, C6 depends on
  C5 and is not frozen. Whole contract NOT VERIFIED.
- Change policy: no silent edits. Any meaning change
  (primaries, white point, transfer, normalization, range
  rules, exposure point) bumps the version with date +
  ruling reference recorded here, and triggers dependent
  revalidation — including the C4 LUT, whose values are
  expressed in this space (see the LUT freeze
  application's rollback condition 7).

## C3 clauses — FROZEN text

1. **Primaries / white point**: Rec.709 primaries, D65
   white point. "Rec.709" here names primaries + white
   point ONLY — not the BT.709 OETF and not the sRGB
   transfer function.
2. **Transfer**: linear (identity) on M8 output. Input
   and output live in the **same linear space**: M8
   neither applies nor removes a transfer function.
   Input descriptors carry an explicit transfer field;
   non-linear input must be linearized by the producer
   before M8. Feeding non-linear values labelled as
   linear is a producer defect, not an M8 conversion
   duty.
3. **Units / normalization**: dimensionless linear
   radiance. Sun disc ≈ 1.0 is a normalization convention
   (reference radiance), not a physical-unit claim.
   Descriptors carry view / units / color_space /
   exposure_applied fields (REV-07).
4. **HDR range**: values > 1.0 are legal (sun, glitter)
   and are never clamped in M8. No upper bound is
   asserted by this spec; downstream must not assume
   ≤ 1. (Linear Rec.709 is not a complete HDR
   working-space spec; wide-gamut is deferred and
   recorded as such.)
5. **Invalid values**: negative values are invalid input
   and raise a named error, never silently clamped.
   NaN/Inf are invalid input under the same rule. (Same
   named-error, no-silent-clamp doctrine as C2 clause 4
   and the C4 LUT domain policy.)
6. **Exposure / tonemap single point**: exposure and
   tonemapping have exactly one responsibility point, in
   M9 / LIGHT FX. M8 output always carries
   exposure_applied = False; applying exposure inside M8
   violates this contract. Double exposure is a defect
   class, tested by descriptor check.

## Status summary

| Section | Status |
|---|---|
| C1 lifecycle/ownership | FROZEN m8-contract-c1c2-1.0.0 (semantics only) |
| C2 generation/async | FROZEN m8-contract-c1c2-1.0.0 (semantics only) |
| C3 colour space | **FROZEN m8-contract-c3-1.0.0** (this document) |
| C4 LUT | NOT FROZEN, application pending |
| C5 device loss / races | NOT COVERED, blocks whole-contract freeze |
| C6 platform recovery | NOT FROZEN, depends on C5 |
| Whole M8 contract | **DRAFT, NOT VERIFIED** |
