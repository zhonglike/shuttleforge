# M8 LUT B+R — Final Freeze Audit (P1)

Status: **audit complete; LUT NOT FROZEN, NOT VERIFIED.**
This document audits the freeze application
(`M8_LUT_FREEZE_APPLICATION_FINAL.md`) against the final
independent confirmation round approved by GPT
2026-12-16 03:24 PASS WITH CONDITIONS (the last round;
no further confirmation round is proposed or authorised
here). Freeze takes effect only on an explicit GPT
ruling. Contract status: **C1/C2 FROZEN
(m8-contract-c1c2-1.0.0), C3 FROZEN
(m8-contract-c3-1.0.0), C4 DRAFT (see
`M8_CONTRACT_C4_DRAFT.md`), C5 OPEN (NOT COVERED),
C6 candidate depending on C5; overall contract DRAFT.**
CPU reference only; no GPU/production claim. B50 not
touched by this audit.

## 1. Candidate identity (frozen for the round, hashed)

- B+R: scheme B azimuth planes + 18.75 / 26.25 =
  **25 planes**; sun axis [-2, 60] step 1 (**63 nodes**);
  view axis ZENITH_VIEWS (**47 nodes**, densified horizon
  + 88.5/89/89.5/90); trilinear interpolation; view = 90
  canonical azimuth-independent row; table built by
  evaluating `sky_radiance_approx` at every node, no
  other build parameters. Memory model
  25 x 63 x 47 x RGB x f32 = **888,300 B** (B original
  23 planes, 817,236 B).
- SHA256 (recorded in `lut_br_final_confirm.json`,
  commit 1223027):
  - axes definition:
    `02bfcb055f41d0b31a220707aa5688b460b6dc210c95bbf5ff80decbc6938ed3`
  - table data float64 serialisation (az/sun/view/RGB):
    `f5fbaf46b05fccdaa9cdf8f6aadbeb763f8944ea818d39a0e843d60beec27477`
  - table data float32 serialisation:
    `d55caa221289a3e36fac6f7285a46ccca0e9a18759d028a8e23485e77451498a`
  - B-original control table float64:
    `94fd643304fc6764f4d01adbd154c196c60c2e420fce98f4b6365aa2c5f11e6a`
  - Source files defining candidate/gate hashed in the
    JSON (`lut_br_final_confirm.py` 859a79f8...,
    `lut_residual_fix.py` 340e6193..., `lut_domain.py`
    5a96506a..., `sky_prototype.py` d032dd02..., plus
    freeze/combined/refine/zenith/targeted/probe/
    dual-gate modules).
- Determinism: repeat queries on a 293-sample probe
  byte-identical (probe SHA256 777edf98...); a full
  rebuild reproduced the identical table hash.
- Query cost (CPU reference, median of 3 passes over
  3,800 samples): B+R 27.52 us/sample, B original
  24.10 us/sample. Build 0.58 s / 0.57 s.

## 2. Final confirmation round (seed 20261220)

Pre-registered in the script header and repeated in the
JSON before evaluation: seed **20261220** (20261219 and
earlier forbidden, none used); distribution shapes
deliberately different from the 20261217/20261218/
20261219 rounds (triangular / beta / truncated Gaussian
/ scrambled Halton / exact-face constructions instead of
uniform / power-law / stratified / cell-midpoint ones);
all 3,800 samples asserted inside the declared domain
sun[-2,60] view[0,90] az[0,180]; gate unchanged
(pass iff abs_err <= 1e-3 OR (ref_max >= 0.01 AND
rel_err <= 3%); near-zero ref_max < 0.01 abs-leg sole,
counted separately); **zero-failure rule**: B+R zero
failures on every group, any failure reported as-is
with no tuning and no extra round.

| Group | n | B+R fails | B+R abs max | B+R rel max (ref>=0.01) | near-zero | B orig fails |
|---|---|---|---|---|---|---|
| fc_az_failure_zone (az 15-30 triangular) | 900 | **0** | 2.844e-3 | 2.500% | 53 | 62 |
| fc_zenith (view 87.5-90, 1/7 exactly 90) | 700 | **0** | 2.950e-4 | 0.684% | 55 | 0 |
| fc_low_sun_hdr (sun -2..12, view 0..8 beta) | 700 | **0** | 6.028e-4 | 2.024% | 688 | 0 |
| fc_uniform_halton (full domain) | 900 | **0** | 2.545e-2 | 2.535% | 147 | 2 |
| fc_boundary (corners + exact faces) | 600 | **0** | 1.707e-2 | 1.344% | 239 | 0 |
| **Total** | **3800** | **0** | — | — | 1182 | **64** |

**Zero-failure verdict: PASS.** B+R 0/3800 on every
group; no failures to enumerate. Error distributions
(p50/p90/p95/p99/max for abs, and for rel above the
floor) are in the JSON per group; worst rel p99 above
floor is 1.255% (Halton), worst single rel above floor
2.535% (Halton) / 2.500% (az zone) — inside the 3% leg
with margin, not on the boundary.

Control reading: B original paired on identical samples
failed 64/3800, of which 62/900 in the az 15-30 failure
zone (rel max above floor 4.776%) and 2/900 Halton.
The control confirms the round actually stresses the
historical defect region; B+R's zero is not a vacuous
pass on an easy set. Zenith/boundary groups are
identical between B and B+R (repair planes do not affect
them), as expected.

Honest caveats, not hidden:

- Near-zero samples are 1182/3800 (31%); in the low-sun
  HDR group 688/700 are near-zero, so its rel statistics
  rest on only 12 above-floor samples (rel max 2.024%).
  For near-zero samples the abs leg is sole criterion
  and all passed (abs max in that group 6.028e-4 <
  1e-3). Raw rel_max over all samples reaches 45.5
  (4550%) purely from near-zero denominators; that is
  exactly why the floor rule exists, and the JSON
  reports both numbers.
- B original shows 0 failures in low-sun HDR despite
  rel max above floor 4.713%, because the abs leg
  passed those samples; dual-gate semantics working as
  specified, recorded here so it is not misread.
- This is still CPU-reference evidence against
  `sky_radiance_approx`, a prototype reference function.
  It says nothing about GPU implementation, real
  atmosphere physics, or production readiness.

## 3. Domain semantics recheck

`Lut3DDomainChecked` built with REPAIR_AZS. Its parent
`Lut3D` hard-codes the sun axis in `build_plane`
([-2,60], 63 nodes); verified value-identical to the
B+R SUNS list, and views/azimuths identical, so the
domain-checked class serves exactly the frozen
candidate — no substitute combination was needed.

- In-domain probe (293 samples): values **exactly
  equal** to the evaluated `Lut3DAxes` (293/293, max
  abs diff 0.0). The accuracy evidence above therefore
  applies to the domain-checked sampling path.
- All six domain faces rejected just outside the bound
  with named error `LUT_INPUT_OUT_OF_DOMAIN` and
  per-axis violation tags, including view > 90.
- NaN/Inf on every axis rejected, also under
  `clamp=True`.
- Explicit clamp observable: (65,95,200) clamp returns
  flag True, axes (az,sun,view), value equal to the
  domain-edge sample; in-domain clamp returns flag
  False; single-axis clamp reported as (sun,).
  Clamped results never enter accuracy statistics.
- Zenith view=90 azimuth independence exact across
  both classes.
- Note: the legacy experiment class `Lut3DAxes.sample`
  still silently clamps (historical behaviour, prior
  evidence reproducible). The freeze binds the
  domain-checked path; production code must not sample
  through the legacy class. This is stated as a C4
  clause in `M8_CONTRACT_C4_DRAFT.md`.

## 4. Evidence chain audit

| Round | Seed | B+R | B original | Note |
|---|---|---|---|---|
| v2 residual discovery | 20261217 | — | 2/2900 | root-caused to az cells 15-22.5/22.5-30 |
| final validation (B only) | 20261218 | — | 0 in-domain | out-of-domain sun>60 retained separately |
| repair validation | 20261219 | 0/3300 | 14/3300 | B+R predeclared before evaluation |
| **final confirmation** | **20261220** | **0/3800** | **64/3800** | this audit; new shapes, az-zone stressed |

The application §4 evidence gap ("B+R has one fresh
independent validation; one further fresh-seed
confirmation proposed as freeze condition") is now
closed by the 20261220 round: two independent fresh-seed
validations, 0/7100 combined, thresholds never changed,
no sample removed in any round, original 2/2900
retained in the record as the reason B original is not
proposed.

## 5. Freeze readiness assessment

Ready for a freeze ruling on: (a) B+R configuration as
identified by the hashes in §1, (b) tolerance policy
(dual gate + near-zero floor + per-group reporting +
zero-failure rule), (c) domain policy (rejection named
error, explicit observable clamp only), (d) rollback /
revocation conditions of the application §6, unchanged.

Not claimed / still open: GPU or production
implementation equivalence (none exists), real-device
behaviour (C5 OPEN), platform fallback (C6 candidate),
whole-contract freeze (overall DRAFT), VERIFIED status.
Any change to reference function, axes, planes,
interpolation, or C3 meaning reopens validation per
application §6.

Recommendation to the ruling: approve freeze of B+R +
tolerance + domain policy as scoped above, or state
remaining conditions; no further confirmation round is
needed or proposed. Until ruled: **NOT FROZEN**.
