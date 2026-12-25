# LUT-BR-1.0.0 — Frozen Manifest (production freeze)

Status: **LUT-BR-1.0.0 FROZEN for production.**
Authority: GPT 2026-12-16 03:34 CST PASS WITH CONDITIONS —
LUT-BR-1.0.0 production freeze approved; C4 FROZEN 1.0.0
(`m8-contract-c4-1.0.0`, `M8_CONTRACT_C4_FROZEN.md`); C1–C4
frozen sections, overall contract still **DRAFT**, C5 OPEN,
C6 candidate, NOT VERIFIED.

Identity is this manifest plus the hashes below (machine-readable
twin: `docs/reports/lut-frozen/lut_br_1_0_0_manifest.json`).
**Branch HEAD is not the identity** — cite `LUT-BR-1.0.0`, not a
commit, wherever the frozen LUT is referenced (C4 does so).
Verify at any time:

```
python3 tools/m8_integration_prep/lut_frozen_verify.py
# exit 0 = every recomputed hash matches; exit 1 = mismatch, listed
```

Landing run: 20/20 checks PASS, exit 0, CPython 3.12.3
(`docs/reports/lut-frozen/lut_frozen_verify_result.json`);
a tampered-manifest negative control exits 1.

## 1. Configuration

- Scheme B+R: scheme B azimuth planes + repair planes
  18.75 / 26.25 = **25 azimuth planes** (0, 3.75, 7.5, 11.25,
  15, 18.75, 22.5, 26.25, 30, 37.5, 45, 52.5, 60, 67.5, 75,
  82.5, 90, 97.5, 105, 112.5, 120, 135, 150, 165, 180).
- Sun axis: **63 nodes**, [-2, 60] deg step 1.
- View axis: **47 nodes** (0, 0.25, 0.5, 0.75, 1, 1.5, 2, 2.5,
  3, 3.5, 4, 5, 6, 7, 8, 9, 10, 13, 16, …, 85, 88, 88.5, 89,
  89.5, 90; densified horizon + zenith tail).
- Declared domain (inclusive): sun [-2,60], view [0,90],
  az [0,180] deg.
- Interpolation: trilinear over the sun/view/azimuth grid;
  view = 90 returns the canonical azimuth-independent row,
  azimuth influence exactly zero there.
- Memory model: 25 × 63 × 47 × RGB × f32 = **888,300 B**
  (B original 23 planes, 817,236 B, superseded, not governed).

## 2. Identity hashes (SHA256, full)

| Artefact | SHA256 |
|---|---|
| Axes definition (`json.dumps({suns,views,azimuths}, sort_keys=True)`) | `02bfcb055f41d0b31a220707aa5688b460b6dc210c95bbf5ff80decbc6938ed3` |
| Table data f64 (az/sun/view/RGB, `struct.pack("<3d")`) | `f5fbaf46b05fccdaa9cdf8f6aadbeb763f8944ea818d39a0e843d60beec27477` |
| Table data f32 (az/sun/view/RGB, `struct.pack("<3f")`) | `d55caa221289a3e36fac6f7285a46ccca0e9a18759d028a8e23485e77451498a` |

An implementation whose axes/table do not reproduce these hashes
is not LUT-BR-1.0.0, whatever it is called.

## 3. Interpolation / build source files (SHA256, full)

| File | Role | SHA256 |
|---|---|---|
| `tools/m8_integration_prep/lut_residual_fix.py` | Lut3DAxes trilinear interpolation + SUNS/VIEWS/REPAIR_AZS axes definition | `340e619337a109c31c8317fa79886053324ba6182dfc9eb2e70c9c0c1d7319fd` |
| `tools/m8_integration_prep/lut_zenith.py` | Lut3DZenith zenith canonical row + ZENITH_VIEWS | `b504dd9c31f046648dc2186e3695ad65b2f0918b7ab5dde39998040e3bab8706` |
| `tools/m8_integration_prep/lut_refine_experiment.py` | Lut3D/build_plane/sample_plane parent of domain-checked path | `477c9ec8e780d07de1a89ce222a4542f4a712e79f791a95f6fc12134279de728` |
| `tools/m8_integration_prep/lut_domain.py` | Lut3DDomainChecked domain rejection + explicit observable clamp (production sampling semantics) | `5a96506a102dfe6882249eba72cd443cff12bb3ad8f4b5bb26c253acad480d2e` |
| `tools/m8_integration_prep/lut_probe.py` | _bracket node bracketing used by interpolation | `e9be78cf1c9ab91515f8f6f123d1590509c93f3996f0705a46da28afab5b06e2` |
| `tools/m8_integration_prep/lut_targeted_refine.py` | SCHEMES scheme-B azimuth planes + base VIEWS | `3b980a0327a6e11325a9d1a2685303e8d60398216d044dc208715587b005aecf` |
| `tools/m8_sky_prototype/sky_prototype.py` | sky_radiance_approx reference function evaluated at every node | `d032dd021b52a8788142d8621bb8d4524f9509b7f84d84b4fe8e97777532186f` |
| `tools/m8_integration_prep/lut_combined_review.py` | ABS_GATE/REL_GATE/err_of dual-gate definitions | `2c53e2789b03797af11ad2df3f1aaa147fb3eade2342625715586b4ed066fd9d` |
| `tools/m8_integration_prep/lut_freeze_review.py` | REL_REF_FLOOR near-zero floor definition | `b36bdd5dc6adb44e3f6cf9b634c97ba6a12aa57039b547eb623d7853e8cbdad6` |
| `tools/m8_integration_prep/lut_dual_gate.py` | dual-gate constants (upstream of lut_refine_experiment) | `0e8d84aa14d743c4c16d52d23a2f2b1f209c8a3a156f7e212003e0a6c2f9e661` |
| `tools/m8_integration_prep/lut_br_final_confirm.py` | final confirmation round seed 20261220 evaluation + hash serialisation definition | `859a79f8f97935e287da010d3d6153cc7fa58938b5d20adbdaf77b5c9d8020f2` |

Hashed sources carry pre-freeze header text (e.g. NOT FROZEN).
That text is part of the hashed bytes and is superseded by this
manifest + the 03:34 ruling; editing it would break identity,
so it is deliberately left untouched.

## 4. Build parameters & toolchain

- Table values: `sky_radiance_approx(sun, view, az)` evaluated
  at every node, defaults `altitude_m=0.0`, `turbidity=1.0`;
  **no other build parameters**.
- Production sampling path: `Lut3DDomainChecked`
  (`lut_domain.py`) on REPAIR_AZS. Legacy
  `Lut3D`/`Lut3DZenith`/`Lut3DAxes` silent-clamp classes are
  evidence-reproduction only, never production sampling.
- Gate: pass iff `abs_err <= 1e-3` OR (`ref_max >= 0.01` AND
  `rel_err <= 3%`); near-zero `ref_max < 0.01` abs leg sole
  criterion, counted separately, never removed; per-group
  reporting; zero-failure rule, no percentage allowance.
- Toolchain at freeze landing: **CPython 3.12.3**,
  Linux-7.0.0-56-generic-x86_64-with-glibc2.39. Recorded for
  reproducibility; identity is the hash set — a toolchain
  reproducing every hash is the same LUT-BR-1.0.0, one that
  does not is not (verify script warns on version difference,
  fails on hash difference).

## 5. Evidence (two rounds, 0/7100 zero-failure)

| Round | Seed | B+R | B original control | Record |
|---|---|---|---|---|
| Repair validation | 20261219 | **0/3300** | 14/3300 | commit 4a3654b, `docs/reports/m8-mainline-integration/lut_residual_fix.json` |
| Final independent confirmation | 20261220 | **0/3800**, every group | 64/3800 (az-zone 62/900) | commit 1223027, `docs/reports/m8-mainline-integration/lut_br_final_confirm.json` |
| Combined | — | **0/7100** | — | audit `docs/design/M8_LUT_BR_FINAL_FREEZE_AUDIT.md` (commit 99541dc) |

Thresholds never changed, no sample removed in any round.
Near-zero samples counted separately (1182/3800 in the final
round; low-sun HDR rel statistics rest on 12 above-floor
samples — caveat retained, not hidden). Determinism: repeat
queries byte-identical, full rebuild table hash identical.
Domain recheck: in-domain exact-equal 293/293 vs the evaluated
path, six faces + NaN/Inf rejected
`LUT_INPUT_OUT_OF_DOMAIN`, explicit clamp observable.
Historical B-original residual 2/2900 (seed 20261217) remains
in the record, disposed by supersession, not by allowance.

## 6. Immutable governance

- **No silent replacement.** Any change to axes, table values,
  reference function, interpolation, domain, gate, or a hashed
  source file produces a different artefact that must not be
  called LUT-BR-1.0.0 and must not ship under this version.
  This manifest is never edited in place.
- **Regression → restore frozen version.** On any regression
  against this manifest (hash mismatch; in-domain dual-gate
  failure on a fresh independent set; silent clamp, domain
  bypass, or NaN/Inf propagation; zenith-invariance break;
  non-determinism), production reverts to the frozen
  LUT-BR-1.0.0 artefact exactly as hashed here; the regressing
  change is withdrawn, not patched in place under the same
  version.
- **Revalidation triggers** — each requires full revalidation
  under the §4 gate policy (dual gate + near-zero + per-group
  + zero-failure, fresh independent seeds) plus a new GPT
  ruling before production use: new input domain (any bound or
  node change); new colour space / C3 meaning change; new
  interpolation scheme; reference-function change;
  gate/threshold change; GPU/production implementation claiming
  equivalence.
- **Version upgrade flow:** (1) propose new version id
  (LUT-BR-1.1.0 / 2.0.0) with stated delta vs 1.0.0;
  (2) pre-register seeds/groups/gate before evaluation;
  (3) fresh independent validation, per-group zero-failure,
  paired control where a defect region exists; (4) new
  manifest + verify script exit 0; (5) GPT ruling approving
  the new version, C4 version bump in the same change;
  (6) LUT-BR-1.0.0 stays available for rollback until the new
  version is ruled in; supersession recorded, old manifest
  retained.

## 7. NOT COVERED

GPU/production implementation equivalence (none claimed);
real atmosphere physics (reference is the
`sky_radiance_approx` prototype); real device loss / real
thread races (C5 OPEN); platform fallback (C6 candidate);
whole-contract freeze (overall DRAFT); VERIFIED status.
CPU-reference evidence only.
