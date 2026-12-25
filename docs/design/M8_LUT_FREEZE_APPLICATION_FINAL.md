# M8 LUT Freeze Application — Final (PENDING APPROVAL)

Status: **application submitted for ruling, NOT FROZEN,
NOT VERIFIED.** Nothing in this document freezes the LUT,
the tolerance, or any production default. Freeze takes
effect only on an explicit GPT ruling approving this
application (GPT 2026-12-16 03:09 PASS WITH CONDITIONS:
LUT production freeze deferred pending this application).
CPU reference implementation only; no GPU claim.

## 1. Configuration proposed for freeze (candidate "B+R")

Scheme B (densified-horizon views + targeted azimuth)
plus the residual repair of §4: two added azimuth planes.

- Sun axis: 63 nodes, [-2, 60] deg, step 1.
- View axis: 47 nodes (densified horizon + zenith tail):
  0, 0.25, 0.5, 0.75, 1, 1.5, 2, 2.5, 3, 3.5, 4, 5, 6, 7,
  8, 9, 10, 13, 16, 19, ..., 85, 88, 88.5, 89, 89.5, 90.
- Azimuth planes (25): 0, 3.75, 7.5, 11.25, 15, **18.75**,
  22.5, **26.25**, 30, 37.5, 45, 52.5, 60, 67.5, 75, 82.5,
  90, 97.5, 105, 112.5, 120, 135, 150, 165, 180
  (bold = repair planes; B original had 23 planes).
- Interpolation: trilinear. View = 90 returns the canonical
  azimuth-independent zenith row (exact invariance, §5).
- Memory: 888,300 B (25 x 63 x 47 x RGB x f32), vs B
  original 817,236 B (+71,064 B, +8.7%). Query cost class
  unchanged (8 texel fetches; B measured ~17 us/sample CPU
  reference, deterministic on repeat).
- Declared domain: sun [-2,60], view [0,90], az [0,180],
  bounds inclusive. Domain semantics per §3.

B original (23 planes) is **not** proposed for freeze; it
is superseded by B+R for the reason in §4. A (17 planes,
604,044 B) and C (25 planes uniform 7.5, 888,300 B) remain
controls, not candidates.

## 2. Tolerance policy (proposed formal text)

Dual gate, thresholds unchanged from the candidate rule
used in all evidence below:

- `abs_err` = max over RGB channels of |got - ref|.
- `ref_max` = max over RGB channels of ref;
  `rel_err = abs_err / ref_max`.
- A sample **passes** iff `abs_err <= 1e-3` OR
  (`ref_max >= 0.01` AND `rel_err <= 3%`).
- Near-zero rule: when `ref_max < 0.01` the rel leg does
  not apply; the abs leg is the sole criterion. Near-zero
  samples are counted and reported separately, never
  removed from the denominator and never hidden.
- Grouping: results are reported per distribution set
  (samples, fail count, pass rate, abs max, near-zero
  count). Pooled totals may accompany, never replace,
  per-set results. No sample removal, no threshold
  adjustment after seeing results.
- Allowed-failure rule: the frozen configuration must show
  **zero** dual-gate failures on every named in-domain
  validation set in §5. There is no percentage allowance:
  any in-domain failure on a fresh independent set is a
  freeze-blocking (pre-freeze) or freeze-revoking
  (post-freeze, §6) event, to be root-caused, not averaged
  away. The historical 2/2900 residual is disposed of in
  §4, not by an allowance.

## 3. Domain policy: valid inside, rejected outside

- Inside the declared domain the tolerance policy of §2
  applies.
- Outside on any axis (sun/view/az, including view > 90),
  and for NaN/Inf on any axis, sampling raises the named
  error `LUT_INPUT_OUT_OF_DOMAIN` (`LutDomainError`,
  `tools/m8_integration_prep/lut_domain.py`,
  `Lut3DDomainChecked`). Silent clamp extrapolation is
  prohibited.
- Clamping exists only as explicit opt-in
  (`clamp=True` / `sample_clamped`) returning
  `(value, clamped_flag, clamped_axes)` so it is always
  observable; NaN/Inf are rejected even then. Clamped
  results never count in accuracy statistics.
- Out-of-domain samples in any evaluation are counted
  separately and excluded from the pass-rate denominator
  (demonstrated in `test_lut_domain.py`, 18/18 tests).
  Historical out-of-domain numbers (e.g. sun > 60 raw
  95.1%/98.8% on the 20261218 sets, clamp extrapolation)
  are retained in the record as out-of-domain behaviour,
  not as accuracy evidence.
- Legacy `Lut3DZenith`/`Lut3D` keep their old clamping
  behaviour so prior evidence stays reproducible; the
  rejection semantics bind the frozen configuration's
  sampling path, not the historical classes.

## 4. Residual 2/2900: disposition

B original failed 2/2900 on the seed-20261217 sets
(v2_uniform 1, v2_azimuth_offset 1; rel 3.47% / 3.06%,
sun 13.6/17.5, view 13.2/15.2, az 17.3/27.0). Root cause
(`lut_residual_fix.py`, commit 4a3654b):

- Both failures sit in azimuth cells 15-22.5 and 22.5-30
  (7.5 deg wide, phase 0.30/0.60), where B's azimuth step
  jumps from 3.75 (0-15) to 7.5 while forward-scattering
  curvature is still high; view cell 13-16 (phase
  0.08/0.72), sun cell 1 deg (phase 0.65/0.46).
- Analytic per-axis interpolation-error terms: azimuth
  +0.0052/+0.0032 (dominant channel) vs sun and view
  negative terms partially cancelling. Empirical controls
  agree: halving the sun step or adding view midpoints
  makes both failures slightly worse (rel 3.51/3.09% and
  3.61/3.30%); adding azimuth midpoints 18.75/26.25
  reduces them to 0.88%/0.15% (record samples, reported
  for the record only).
- Repair candidate B+R was predeclared from this
  decomposition before the new validation set was
  evaluated. On the NEW independent set (seed 20261219,
  new distributions, 3,300 in-domain samples: uniform,
  forward-azimuth, stratified, low-sun/edge, azimuth
  cell-midpoint), paired on identical samples: B original
  14 failures (all az 17.6-26.5, confirming the region),
  **B+R 0 failures, 100% on every set**. Neither the
  20261217 failure set nor the 20261218 final set was
  used to tune B+R or to claim the repair.
- The original 2 failures remain in the record
  (`lut_freeze_review.json`, `lut_residual_fix.json`);
  they are the reason B original is not proposed.

Known evidence gap, stated plainly: B+R has one fresh
independent validation (20261219). The 20261218 final-set
evidence (§5) belongs to B original. This application
proposes as a freeze condition one further fresh-seed
confirmation of B+R (new seed, new distributions,
zero-failure rule of §2) before the freeze is treated as
production-effective, unless the ruling waives it.

## 5. Evidence index

| Evidence | File / commit | Result |
|---|---|---|
| Zenith fix (axis to 90, canonical rule) | `lut_zenith.py`, `lut_zenith_review.json`, 066363b | az-invariance at 90 exact 0.0; continuity 88-90 max step 5.6e-4; zenith band 125/125 |
| A/B/C paired + residual classification + near-zero rule | `lut_freeze_review.py/.json`, 3e4826f | B residual 2/2900 classified; A 9, C 14 on same sets |
| Final validation seed 20261218 (never tuned on) | `lut_freeze_review.json`, 3e4826f | B in-domain 736+567+600 all 100%; A 98.78/99.65/100%; C 99.73/100/100%; out-of-domain sun>60 raw 95.1/98.8% retained |
| Residual root cause + repair + new validation seed 20261219 | `lut_residual_fix.py`, `lut_residual_fix.json`, 4a3654b | az-axis dominant; B+R 0/3300 paired vs B 14/3300; memory +8.7% |
| Domain rejection implementation + tests | `lut_domain.py`, `test_lut_domain.py`, `lut_domain_test.json`, c4a4c62 | 18/18: six faces + NaN/Inf rejected named, clamp explicit+observable, legacy unchanged |
| Scheme definitions (A/B/C) | `lut_targeted_refine.py`, `lut_targeted_refine.json` | B preferred experiment lineage |
| Base LUT / sun axis | `lut_refine_experiment.py` (`Lut3D`, sun [-2,60] 63 nodes) | trilinear CPU reference |

All scripts run locally (CPU). Determinism: repeat
sampling identical (probe hash recorded in
`lut_freeze_review.json`).

## 6. Rollback / freeze-revocation conditions

If approved, the freeze is revoked (configuration returns
to candidate status, production use suspended pending
re-ruling) upon any of:

1. Any in-domain dual-gate failure of the frozen
   configuration on a fresh independent validation set
   (new seed/distributions), per the zero-failure rule.
2. Any silent clamp, domain-rejection bypass, or
   NaN/Inf propagation found in the sampling path.
3. Zenith azimuth-invariance at view=90 not exact, or
   88-90 continuity regression beyond the recorded step
   bound class.
4. Non-determinism: identical inputs yielding different
   outputs across repeats/builds of the same config.
5. Reference function (`sky_radiance_approx`), node axes,
   plane set, or interpolation change without full
   revalidation under §2/§5.
6. A GPU/production implementation diverging from the
   CPU reference beyond the §2 gate on in-domain samples
   (when such an implementation exists; none is claimed
   now).
7. C3 colour-space or C4 contract text changing in a way
   that alters what the LUT values mean (units/space);
   the LUT freeze does not survive a meaning change.

## 7. What is being asked

Approve, approve with conditions (e.g. the §4 extra
fresh-seed confirmation), or reject: (a) B+R configuration
of §1 as the frozen LUT, (b) tolerance policy §2,
(c) domain policy §3, (d) rollback conditions §6.
Until that ruling: **NOT FROZEN, NOT VERIFIED**, B+R is a
candidate, thresholds remain candidate values, and no
production default changes.
