# M8 Contract C1/C2 — FROZEN (section freeze)

## Freeze record

- Version: **m8-contract-c1c2-1.0.0**
- Frozen: 2026-12-16
- Authority: GPT 2026-12-16 03:01 PASS WITH CONDITIONS
  (C1/C2 section freeze approved) and GPT 2026-12-16
  03:09 PASS WITH CONDITIONS (C1/C2 section freeze
  confirmed for landing). Source text:
  `docs/design/M8_CONTRACT_C1C2_FREEZE_C3_SPEC.md`.
- Scope: C1 (lifecycle & resource ownership) and C2
  (generation & async tasks) **interface/state semantics
  only**, as evidenced by injected-ordering tests.
- This is a section freeze, **not** a whole-contract
  freeze. The overall M8 contract remains **DRAFT**:
  C4 (LUT) freeze is pending application
  (`M8_LUT_FREEZE_APPLICATION_FINAL.md`, NOT FROZEN),
  C5 (real device loss / real thread races) is
  NOT COVERED, C6 depends on C5 and is not frozen.
  C3 is frozen separately
  (`M8_CONTRACT_C3_FROZEN.md`).
- NOT VERIFIED: freezing this text asserts no real-RHI
  guarantee. It does not claim real device recovery,
  real thread-race safety, or platform behaviour; those
  are C5/C6 territory and remain open.

## C5 dependency declaration and reopening rule

C1/C2 semantics depend on C5 evidence that does not yet
exist (real device loss, real concurrent execution). If
C5 evidence contradicts any clause below, the affected
section **reopens** and this freeze does not shield it:
the contradiction is reported, the clause is revised
under a new version (m8-contract-c1c2-1.1.0 or later)
with a new ruling, and dependents are re-checked.
"Frozen" means "change only by versioned ruling", never
"immune to contrary evidence".

Change policy: no silent edits. Any wording change to
§C1/§C2 bumps the version, records date + ruling
reference in this record, and states what changed and
why. Editorial fixes that cannot change meaning may be
recorded as errata under the same version.

## C1 Lifecycle & resource ownership — FROZEN text

1. Lifecycle Create→Configure→Start⇄Pause/Resume→
   Stop/Abort→Release. Illegal transitions raise named
   lifecycle errors; no silent no-op, no implicit
   re-init.
2. Flag-off: zero M8 render-resource allocation, explicit
   stable status, named fallback; fallback never starts
   a second render path.
3. Single ownership ledger; creation failure rolls back
   in reverse order, zero residue, clean retry.
4. Double-release and foreign/alias release are named
   errors; rollback continues past a failing entry.
5. Shutdown: cancel in-flight → await/resolve completion
   → release resources.

Scope limit: interface/lifecycle semantics only. NOT a
guarantee of real RHI device recovery (C5, NOT COVERED).

## C2 Generation & async tasks — FROZEN text

1. Async results are generation-tagged; reading an
   invalidated generation raises STALE_GENERATION, never
   silent old data.
2. Registry bounded/convergent across continuous
   generations.
3. Cancel/complete/fail resolve to exactly one terminal
   state under all orderings; shutdown drains in-flight
   before releasing dependencies; no double release or
   double completion under cancel/complete concurrency
   (injected-ordering evidence).
4. Unified failure state; named validation errors; NaN
   never propagates silently.

Scope limit: state semantics as tested with injected
orderings. Real thread races NOT COVERED (C5); no
thread-safety claim is made by this freeze.

## Status summary

| Section | Status |
|---|---|
| C1 lifecycle/ownership | FROZEN m8-contract-c1c2-1.0.0 (semantics only) |
| C2 generation/async | FROZEN m8-contract-c1c2-1.0.0 (semantics only) |
| C3 colour space | FROZEN separately, see M8_CONTRACT_C3_FROZEN.md |
| C4 LUT | NOT FROZEN, application pending |
| C5 device loss / races | NOT COVERED, blocks whole-contract freeze |
| C6 platform recovery | NOT FROZEN, depends on C5 |
| Whole M8 contract | **DRAFT, NOT VERIFIED** |
