# M8 Contract C5 — Validation Design & Software-Layer Evidence

Status: **C5 OPEN.** Authority: GPT 2026-12-16 03:34 CST
PASS WITH CONDITIONS (C1–C4 frozen sections, overall
contract DRAFT, C5 OPEN, C6 candidate, NOT VERIFIED).
This document advances C5 at the software layer and states
exactly what remains uncovered. It freezes nothing.

## 1. Three layers, never substituted

1. **Simulated failure semantics** — injected failures,
   named terminal states (`DEVICE_LOST`), generation
   invalidation, explicit re-init. Done, see §3.
2. **Software real-multithreading races** — real
   `threading.Thread` concurrency against the adapter
   harness. Done this batch, see §2: **violations found**.
3. **Real hardware** — GPU/RHI device loss, driver recovery,
   native-code races. **NOT COVERED.** No real GPU device
   exists in the current environments; nothing in §2/§3 is
   evidence for this layer, and C5 cannot freeze without it.

CPython's GIL additionally bounds layer 2: a zero-violation
run would not prove thread-safety of a native implementation.
Conversely, violations observed under the GIL are real
defects in the harness logic (check-then-act without locks),
not artefacts to dismiss.

## 2. Software race evidence (P3, this batch)

Script: `tools/m8_integration_prep/c5_race_test.py`
(barrier-synchronised thread starts, switch interval 1e-7 s,
alternating thread order; exits 1 on any violation).
Evidence: `docs/reports/m8-c5/c5_race_test.json`
(CPython 3.12.3, Linux x86_64). Landing run exit 1,
**132 violations** in total:

| Scenario | Rounds | Violations | Reading |
|---|---|---|---|
| cancel vs complete | 3000 | **0** | single terminal state every round; cancelled 1505 / completed 1495, loser named error |
| cancel vs fail | 1500 | **0** | single terminal; cancelled 753 / failed 747 |
| shutdown with 4 in-flight jobs | 500 | **0** | shutdown always ok, state shutdown, live 0, every job exactly one of cancelled/completed, success ⇔ completed |
| generation pollution (3 scheduler threads × 200 attempts vs shutdown+re-init) | 200 | **128 rounds** | old-generation jobs present in the new generation's registry after settle (1 polluted job in 123 rounds, 2 in 5 rounds); no unexpected errors |
| double release (ledger, 2 threads, 1 resource) | 3000 | **2** | both releases reported success, `release_order == ('a','a')` |
| concurrent double shutdown | 1000 | **2** | duplicate entries in release order; one round also `ROLLBACK_INCOMPLETE` |

Root cause, uniform: `adapter.py` contains no lock; every
transition is check-then-act (`AsyncJob` state checks,
`ResourceLedger.release` ownership check,
`M8Adapter.schedule_async` state/generation check then
append, `shutdown` iterate-then-clear). Cancel/complete and
shutdown-in-flight happened to hold under the GIL in these
rounds — that is an observation, not a guarantee — while
generation pollution fails in most rounds and double
release fails rarely but reproducibly. Per the C1/C2 freeze
record, C5 evidence contradicting frozen semantics reopens
the affected clause rather than being shielded by the
freeze: C2.2/C2.3 and C1.4/C1.5 are the clauses this
evidence touches, at the software-harness layer.

Required fix direction (future ruled batch, not done here):
one lock (or atomic state transitions) covering job state,
ledger ownership, registry+generation, and shutdown; then
re-run this script to zero violations at equal or larger
round counts before any C5 software-layer claim. Round
counts must not be lowered to make the result pass.

## 3. Simulated device-loss semantics

Single deterministic check in the same script
(`device_loss_SIMULATED`): job fails with named
`DEVICE_LOST` → terminal `failed`, `result()` raises
`ASYNC_FAILED`; shutdown releases all resources (live 0);
post-shutdown read raises `STALE_GENERATION`; re-init is
explicit (generation 2, no auto-recreate hiding state
loss). Violations: 0. **This is simulation.** It validates
the designed semantics vocabulary only.

## 4. NOT COVERED / C5 freeze blockers

- Real GPU/RHI device loss and recovery (layer 3) — no
  device, no driver, no native RHI binding yet.
- Native-code (C++) thread races; GIL-bound results do not
  transfer.
- Software-layer violations in §2 unfixed (generation
  pollution, double release, double shutdown).
- Platform fallback behaviour (C6 candidate, depends on C5).
- Whole-contract freeze and VERIFIED status.

C5 remains **OPEN**. Next evidence, in order: lock fix +
this script green at ≥ current rounds; then real-device
layer when hardware/RHI binding exists.
