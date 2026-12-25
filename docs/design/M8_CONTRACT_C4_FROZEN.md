# M8 Contract C4 — LUT Input Domain, Interpolation &
# Tolerance — FROZEN (section freeze)

## Freeze record

- Version: **m8-contract-c4-1.0.0**
- Frozen: 2026-12-16
- Authority: GPT 2026-12-16 03:34 CST PASS WITH CONDITIONS
  (LUT-BR-1.0.0 production freeze approved; C4 FROZEN 1.0.0).
  Source text: `docs/design/M8_CONTRACT_C4_DRAFT.md`
  (retained, annotated as superseded by this document).
- Governed artefact: **LUT-BR-1.0.0**, as identified by
  `docs/design/LUT_BR_1_0_0_FROZEN_MANIFEST.md` +
  `docs/reports/lut-frozen/lut_br_1_0_0_manifest.json`.
  This section references the LUT by version id, **not by
  branch HEAD**: a commit citation never substitutes for
  LUT-BR-1.0.0 identity, and moving HEAD does not move C4.
- Scope: input domain, rejection/clamp semantics, zenith rule,
  interpolation, dual-gate tolerance policy, and
  rollback/upgrade governance for LUT-BR-1.0.0.
- Section freeze only. Overall M8 contract remains **DRAFT**:
  C1/C2 FROZEN (m8-contract-c1c2-1.0.0), C3 FROZEN
  (m8-contract-c3-1.0.0), C4 FROZEN (this document,
  m8-contract-c4-1.0.0), C5 OPEN (real device loss / real
  thread races, NOT COVERED), C6 candidate depending on C5.
  Whole contract NOT VERIFIED. C1/C2/C3 frozen text is not
  modified by this document.
- Values under C4 are expressed in the C3 space (Rec.709
  primaries, D65, identity linear transfer, dimensionless
  radiance sun~1 normalisation, HDR >1 legal, never clamped);
  a C3 meaning change reopens C4.
- Change policy: no silent edits. Any clause change bumps the
  version with date + ruling reference recorded here and
  triggers dependent revalidation (see C4.6).

## C4.1 Frozen LUT identity

The LUT governed by this section is exactly LUT-BR-1.0.0:

- Sun axis: 63 nodes, [-2, 60] deg, step 1.
- View axis: 47 nodes — 0, 0.25, 0.5, 0.75, 1, 1.5, 2,
  2.5, 3, 3.5, 4, 5, 6, 7, 8, 9, 10, 13, 16, ..., 85,
  88, 88.5, 89, 89.5, 90 (densified horizon + zenith
  tail; no clamp extrapolation inside [0,90]).
- Azimuth planes: 25 — 0, 3.75, 7.5, 11.25, 15, 18.75,
  22.5, 26.25, 30, 37.5, 45, 52.5, 60, 67.5, 75, 82.5,
  90, 97.5, 105, 112.5, 120, 135, 150, 165, 180
  (scheme B + repair planes 18.75/26.25; B original
  23-plane configuration is superseded, not governed).
- Table values: `sky_radiance_approx(sun, view, az)`
  evaluated at every node (defaults altitude_m=0.0,
  turbidity=1.0), RGB, no other build parameters.
  Memory model 888,300 B (25 x 63 x 47 x RGB x f32).
- Identity hashes (SHA256): axes
  `02bfcb055f41d0b31a220707aa5688b460b6dc210c95bbf5ff80decbc6938ed3`;
  table float64
  `f5fbaf46b05fccdaa9cdf8f6aadbeb763f8944ea818d39a0e843d60beec27477`;
  table float32
  `d55caa221289a3e36fac6f7285a46ccca0e9a18759d028a8e23485e77451498a`.
  Full source-file hashes, build parameters and toolchain are
  in the frozen manifest. An implementation whose axes/table
  do not reproduce these hashes is not the C4 LUT, whatever
  it is called. Conformance check:
  `python3 tools/m8_integration_prep/lut_frozen_verify.py`
  (exit 0 = identity holds, exit 1 = mismatch).

## C4.2 Input domain and rejection semantics

- Declared domain, bounds inclusive: sun [-2,60],
  view [0,90], az [0,180] degrees.
- Sampling outside the domain on any axis (including
  view > 90), or with NaN/Inf on any axis, **must** raise
  the named error `LUT_INPUT_OUT_OF_DOMAIN` (reference
  implementation `Lut3DDomainChecked` / `LutDomainError`,
  `tools/m8_integration_prep/lut_domain.py`). Silent clamp
  extrapolation is prohibited; NaN/Inf must never propagate
  into output.
- Clamping exists only as explicit opt-in
  (`clamp=True` / `sample_clamped`) returning
  `(value, clamped_flag, clamped_axes)` so clamping is
  always observable to the caller. NaN/Inf are rejected
  even under explicit clamp. Clamped results must never be
  counted in in-domain accuracy statistics; out-of-domain
  samples in any evaluation are counted separately and
  excluded from pass-rate denominators.
- The legacy experiment classes (`Lut3D`, `Lut3DZenith`,
  `Lut3DAxes`) keep historical silent-clamp behaviour
  solely so prior evidence stays reproducible. Production
  sampling under C4 must go through the domain-checked
  semantics above, never the legacy classes.

## C4.3 Interpolation and zenith semantics

- Trilinear interpolation over the sun/view/azimuth node
  grid (8 texel fetches per sample class).
- Zenith rule: view = 90 returns the canonical
  azimuth-independent row; azimuth influence decays to
  exactly zero at 90 and azimuth invariance there is exact
  (measured max abs diff 0.0). No fabricated azimuth at the
  zenith. View > 90 is out-of-domain (C4.2), not a zenith
  extension.
- Determinism: identical inputs yield identical outputs
  across repeats and rebuilds of LUT-BR-1.0.0 (verified:
  repeat probe byte-identical, rebuild table hash identical,
  seed-20261220 round).
- Domain-checked and reference trilinear paths agree exactly
  in-domain (293/293 probe samples, max abs diff 0.0 in the
  final confirmation round).

## C4.4 Error / tolerance policy (dual gate, near-zero)

- `abs_err` = max over RGB channels of |got - ref|;
  `ref_max` = max over RGB channels of ref;
  `rel_err = abs_err / ref_max`, ref being
  `sky_radiance_approx` at the same inputs.
- A sample passes iff `abs_err <= 1e-3` OR
  (`ref_max >= 0.01` AND `rel_err <= 3%`).
- Near-zero rule: when `ref_max < 0.01` the rel leg does
  not apply; the abs leg is the sole criterion. Near-zero
  samples are counted and reported separately, never
  removed from denominators.
- Reporting is per distribution group (samples, fail count,
  pass rate, abs max, rel max above floor, near-zero count,
  error-distribution quantiles); pooled totals may
  accompany, never replace, per-group results. No sample
  removal, no threshold adjustment after seeing results.
- Zero-failure rule: LUT-BR-1.0.0 must show zero dual-gate
  failures on every named in-domain validation group. There
  is no percentage allowance; any in-domain failure on a
  fresh independent set is freeze-revoking (C4.6), to be
  root-caused, not averaged away.
- Evidence bound to this policy: seed 20261219 B+R 0/3300
  (B original 14/3300); seed 20261220 final confirmation
  B+R **0/3800** across az-failure-zone / zenith / low-sun
  HDR / Halton-uniform / boundary groups (B original paired
  control 64/3800, az zone 62/900); combined **0/7100**.
  Historical B-original residual 2/2900 (seed 20261217)
  remains in the record; it is disposed by supersession
  (B+R), not by allowance.

## C4.5 Fallback (回退) semantics

- If LUT-BR-1.0.0 identity cannot be established at load /
  build time (verify exit 1, hash mismatch, missing source),
  the LUT path must not silently substitute another table,
  another plane set, or legacy silent-clamp sampling. The
  named fallback is the C1 flag-off path
  (`existing_sky_water_path`) with an explicit stable status
  naming the LUT identity failure; fallback never starts a
  second render path (C1 clause 2).
- Out-of-domain input is never a fallback trigger that
  converts to clamped output: it is the C4.2 named error,
  unless the caller explicitly opted into observable clamp.
- Regression fallback: on any C4.6 revocation trigger,
  production reverts to the frozen LUT-BR-1.0.0 artefact
  exactly as hashed in the manifest; the regressing change
  is withdrawn, not patched in place under the same version.

## C4.6 Change, revocation and upgrade

C4 freeze is revoked, returning the configuration to
candidate status, upon any of: (1) any in-domain dual-gate
failure on a fresh independent validation set; (2) any
silent clamp, domain-rejection bypass, or NaN/Inf
propagation in the sampling path; (3) zenith
azimuth-invariance not exact or 88-90 continuity regression
beyond the recorded bound class; (4) non-determinism across
repeats/builds; (5) reference function, axes, plane set, or
interpolation change without full revalidation under C4.4;
(6) a GPU/production implementation diverging from the CPU
reference beyond the C4.4 gate in-domain (none is claimed
now; C5/C6 territory); (7) C3 text changing what the LUT
values mean.

Upgrade path (new domain / new colour space / new
interpolation / any C4.6 item 5 change): new LUT version id
+ new manifest + pre-registered fresh-seed validation under
C4.4 + GPT ruling + C4 version bump in the same change, per
the frozen manifest §6 flow. LUT-BR-1.0.0 and this version
of C4 remain the rollback target until a successor is ruled
in. No silent edits, no in-place manifest edits.

## Status summary

| Section | Status |
|---|---|
| C1 lifecycle/ownership | FROZEN m8-contract-c1c2-1.0.0 (semantics only) |
| C2 generation/async | FROZEN m8-contract-c1c2-1.0.0 (semantics only) |
| C3 colour space | FROZEN m8-contract-c3-1.0.0 |
| C4 LUT domain/interpolation/tolerance | **FROZEN m8-contract-c4-1.0.0** (this document), governing LUT-BR-1.0.0 |
| C5 device loss / races | OPEN, NOT COVERED, blocks whole-contract freeze |
| C6 platform recovery/fallback | candidate, depends on C5 |
| Whole M8 contract | **DRAFT, NOT VERIFIED** |
