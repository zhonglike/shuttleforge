# M8 Contract C4 — LUT Input Domain, Interpolation &
# Tolerance (DRAFT, pending B+R freeze ruling)

> **FREEZE NOTE (2026-12-16, GPT 03:34 CST PASS WITH
> CONDITIONS): superseded.** LUT-BR-1.0.0 production freeze
> was approved and C4 is now **FROZEN 1.0.0**
> (`m8-contract-c4-1.0.0`) in `M8_CONTRACT_C4_FROZEN.md`,
> governing LUT-BR-1.0.0 per
> `LUT_BR_1_0_0_FROZEN_MANIFEST.md`. C1-C4 frozen sections,
> overall contract DRAFT, C5 OPEN, C6 candidate, NOT
> VERIFIED. The draft text below is retained unedited as
> the pre-freeze record; where it says DRAFT / NOT FROZEN /
> pending ruling, the frozen document governs.


Status: **C4 DRAFT — NOT FROZEN.** This is the formal
C4 contract text prepared under GPT 2026-12-16 03:24
PASS WITH CONDITIONS, bound to the B+R candidate and
its final confirmation evidence
(`M8_LUT_BR_FINAL_FREEZE_AUDIT.md`,
`lut_br_final_confirm.json` commit 1223027). C4 freezes
only together with, and no earlier than, an explicit
GPT ruling freezing B+R; until then every clause below
is proposed text. Contract status: **C1/C2 FROZEN
(m8-contract-c1c2-1.0.0), C3 FROZEN
(m8-contract-c3-1.0.0), C4 DRAFT (this document),
C5 OPEN (NOT COVERED — real device loss / real thread
races), C6 candidate depending on C5; overall contract
DRAFT, NOT VERIFIED.** C1/C2/C3 frozen text is not
modified by this document. Values produced under C4
are expressed in the C3 space (Rec.709 primaries, D65,
identity linear transfer, dimensionless radiance sun~1
normalisation, HDR >1 legal, never clamped); a C3
meaning change reopens C4.

## C4.1 Frozen-candidate identity

The LUT governed by this section is exactly:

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
  evaluated at every node, RGB, no other build
  parameters. Memory model 888,300 B
  (25 x 63 x 47 x RGB x f32).
- Identity hashes (SHA256): axes
  `02bfcb055f41d0b31a220707aa5688b460b6dc210c95bbf5ff80decbc6938ed3`;
  table float64
  `f5fbaf46b05fccdaa9cdf8f6aadbeb763f8944ea818d39a0e843d60beec27477`;
  table float32
  `d55caa221289a3e36fac6f7285a46ccca0e9a18759d028a8e23485e77451498a`.
  An implementation whose axes/table do not reproduce
  these hashes is not the C4 LUT, whatever it is called.

## C4.2 Input domain and rejection semantics

- Declared domain, bounds inclusive: sun [-2,60],
  view [0,90], az [0,180] degrees.
- Sampling outside the domain on any axis (including
  view > 90), or with NaN/Inf on any axis, **must**
  raise the named error `LUT_INPUT_OUT_OF_DOMAIN`
  (reference implementation `Lut3DDomainChecked` /
  `LutDomainError`, `tools/m8_integration_prep/
  lut_domain.py`). Silent clamp extrapolation is
  prohibited; NaN/Inf must never propagate into output.
- Clamping exists only as explicit opt-in
  (`clamp=True` / `sample_clamped`) returning
  `(value, clamped_flag, clamped_axes)` so clamping is
  always observable to the caller. NaN/Inf are rejected
  even under explicit clamp. Clamped results must
  never be counted in in-domain accuracy statistics;
  out-of-domain samples in any evaluation are counted
  separately and excluded from pass-rate denominators.
- The legacy experiment classes (`Lut3D`, `Lut3DZenith`,
  `Lut3DAxes`) keep historical silent-clamp behaviour
  solely so prior evidence stays reproducible.
  Production sampling under C4 must go through the
  domain-checked semantics above, never the legacy
  classes.

## C4.3 Interpolation semantics

- Trilinear interpolation over the sun/view/azimuth
  node grid (8 texel fetches per sample class).
- Zenith rule: view = 90 returns the canonical
  azimuth-independent row; azimuth influence decays to
  exactly zero at 90 and azimuth invariance there is
  exact (measured max abs diff 0.0). No fabricated
  azimuth at the zenith.
- Determinism: identical inputs yield identical outputs
  across repeats and rebuilds of the same configuration
  (verified: repeat probe byte-identical, rebuild table
  hash identical, seed-20261220 round).
- Domain-checked and reference trilinear paths agree
  exactly in-domain (293/293 probe samples, max abs
  diff 0.0 in the final confirmation round).

## C4.4 Error / tolerance policy

- `abs_err` = max over RGB channels of |got - ref|;
  `ref_max` = max over RGB channels of ref;
  `rel_err = abs_err / ref_max`, ref being
  `sky_radiance_approx` at the same inputs.
- A sample passes iff `abs_err <= 1e-3` OR
  (`ref_max >= 0.01` AND `rel_err <= 3%`).
- Near-zero rule: when `ref_max < 0.01` the rel leg
  does not apply; the abs leg is the sole criterion.
  Near-zero samples are counted and reported
  separately, never removed from denominators.
- Reporting is per distribution group (samples, fail
  count, pass rate, abs max, rel max above floor,
  near-zero count, error-distribution quantiles);
  pooled totals may accompany, never replace, per-group
  results. No sample removal, no threshold adjustment
  after seeing results.
- Zero-failure rule: the governed configuration must
  show zero dual-gate failures on every named in-domain
  validation group. There is no percentage allowance;
  any in-domain failure on a fresh independent set is
  freeze-blocking (pre-freeze) or freeze-revoking
  (post-freeze), to be root-caused, not averaged away.
- Evidence bound to this policy: seed 20261219
  B+R 0/3300 (B original 14/3300); seed 20261220 final
  confirmation B+R **0/3800** across az-failure-zone /
  zenith / low-sun HDR / Halton-uniform / boundary
  groups (B original paired control 64/3800, az zone
  62/900). Historical B-original residual 2/2900
  (seed 20261217) remains in the record; it is disposed
  by supersession (B+R), not by allowance.

## C4.5 Change and revocation

C4 freeze (once ruled) is revoked, returning the
configuration to candidate status, upon any of:
(1) any in-domain dual-gate failure on a fresh
independent validation set; (2) any silent clamp,
domain-rejection bypass, or NaN/Inf propagation in the
sampling path; (3) zenith azimuth-invariance not exact
or 88-90 continuity regression beyond the recorded
bound class; (4) non-determinism across repeats/builds;
(5) reference function, axes, plane set, or
interpolation change without full revalidation under
C4.4; (6) a GPU/production implementation diverging
from the CPU reference beyond the C4.4 gate in-domain
(none is claimed now; C5/C6 territory); (7) C3 text
changing what the LUT values mean.

No silent edits: any change to this section bumps its
version with date + ruling reference, and triggers
dependent revalidation. Until the B+R freeze ruling:
**C4 DRAFT, LUT NOT FROZEN, NOT VERIFIED.**
