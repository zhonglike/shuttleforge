# M8 Contract C6 — Platform Capability & Fallback (candidate)

Status: **C6 candidate, depends on C5 (OPEN); not frozen.**
Authority: GPT 2026-12-16 03:34 CST PASS WITH CONDITIONS
(C1–C4 frozen sections, overall contract DRAFT, C5 OPEN,
C6 candidate, NOT VERIFIED). Ubuntu leg probed locally this
batch; Windows leg is a VM checklist only — **no VM was
touched**, and no Windows value below is filled from Ubuntu
results.

Probe: `tools/m8_integration_prep/c6_platform_probe.py`
(probes the current platform only, exit 0 on completion;
capability absence is a finding). Local evidence:
`docs/reports/m8-c6/c6_platform_probe_local.json`.

## 1. Capability matrix

| Capability | Ubuntu (probed 2026-12-16, local) | Windows (VM leg) |
|---|---|---|
| OS / arch | Linux 7.0.0-56-generic x86_64, glibc 2.39 | NOT PROBED |
| Python | CPython 3.12.3 | NOT PROBED (record embed/system version) |
| CPU | 4 cores visible | NOT PROBED |
| Display | no DISPLAY, no /dev/dri devices | NOT PROBED |
| Vulkan devices | 2× llvmpipe (LLVM 20.1.2), `PHYSICAL_DEVICE_TYPE_CPU`, API 1.4.318 — **software only** | NOT PROBED |
| Real GPU | **none** | NOT PROBED (VMware SVGA class expected; must be recorded, not assumed) |
| Toolchain | cc/c++/cmake/ninja present; glxinfo absent | NOT PROBED (cl / cmake / ninja / vulkaninfo presence) |
| Float digest (sin/cos/exp fingerprint) | `c2b2620ee467864cfdf91648894ceeaaaff6bf355e2c48e69a6d6bfd424ac8ad` | NOT PROBED (compare; see §3) |
| Flag-off fallback | live_resources 0, `existing_sky_water_path` | NOT PROBED |
| LUT-BR-1.0.0 domain-checked probe | 888,300 B, zenith az-independence exact, out-of-domain `LUT_INPUT_OUT_OF_DOMAIN` | NOT PROBED |

## 2. Fallback paths (decision order)

1. **Real GPU device present** → GPU path is a *candidate*
   only: equivalence to the CPU reference is NOT VERIFIED,
   and the LUT-BR-1.0.0 dual gate (C4.4) must be re-run on
   device before any claim. Device loss handling is C5,
   still OPEN.
2. **Software Vulkan only** (llvmpipe / SwiftShader / CPU
   device type — the probed Ubuntu situation) → **CPU
   reference + named fallback**. A software device is not a
   GPU and grants no GPU claim, no performance claim, and
   no device-loss evidence.
3. **No Vulkan device / probe failure** → flag-off named
   fallback `existing_sky_water_path`, zero M8 render-
   resource allocation, explicit stable status (C1.2).
   Fallback never silently starts a second render path.
4. **LUT identity failure** (verify exit 1 / hash mismatch)
   → C4.5 named fallback; never substitute another table,
   plane set, or legacy silent-clamp sampling.
5. **Out-of-domain LUT input** → `LUT_INPUT_OUT_OF_DOMAIN`
   named error (C4.2); explicit observable clamp only on
   caller opt-in. Never a silent fallback to clamped output.

The probe script implements paths 1–3 as its
`fallback_decision`; the local run decided
`cpu_reference_named_fallback`.

## 3. Float comparison rule

Platform-internal results must be byte-identical across
repeats (LUT determinism already evidenced, seed 20261220).
Cross-platform numeric comparison uses a stated tolerance
bound, never silent normalisation that could mask
regressions: the probe's float digest and the LUT table
hashes (`lut_frozen_verify.py`, exit 0/1) are the comparison
artefacts. A Windows digest/hash differing from Ubuntu is
reported as a platform difference with magnitude, not
normalised away; LUT-BR-1.0.0 identity on Windows is
established only by the same hash set reproducing there.

## 4. Windows VM checklist (not run this batch)

Run in the VM foreground, single serial session, when the
owner next authorises VM use; record VM configuration
(cores/RAM/GPU adapter) with the results and do not
mix-compare against a different VM configuration baseline:

- [ ] `python tools\m8_integration_prep\c6_platform_probe.py
      --json-out docs\reports\m8-c6\c6_platform_probe_windows.json`
      (record Python version actually used)
- [ ] `python tools\m8_integration_prep\lut_frozen_verify.py`
      — exit code and any hash mismatch listed verbatim
- [ ] `python tools\m8_integration_prep\adapter_contract_audit.py`
      — compare counts with Ubuntu 8/13/2
- [ ] `python tools\m8_integration_prep\c5_race_test.py`
      — violation counts vs Ubuntu (generation pollution /
      double release expected until the lock fix)
- [ ] Existing legs: `platform_verify_windows.ps1`,
      `run_m8_prep_windows.ps1` results recorded separately
      from Ubuntu evidence
- [ ] Fill §1 Windows column only from these outputs;
      software-GPU classification recorded as probed

## 5. NOT COVERED

Real GPU behaviour/equivalence; real device loss (C5 OPEN,
blocks C6 freeze); all Windows values until the VM leg runs;
whole-contract freeze; VERIFIED status.
