# ADR-0004: Third-Party Dependency Policy

Status: ACCEPTED (M0, pending GPT ratification)
Date: 2026-12-08

## Decision

1. Prefer reliable **official release packages** (distro packages, official
   release artifacts). No unaudited vendored source dumps.
2. Every dependency is recorded in `docs/DEPENDENCIES.md` before use:
   source, version, SHA-256, license, platform support.
3. Every dependency sits behind a WEFTFORGE-owned **adapter layer** so it
   can be replaced without rewriting engine code.
4. Code license, model-weight license, training-data license and asset
   license are reviewed **separately**. "Open source" never automatically
   means "commercially usable".
5. M0 adopts **zero** runtime dependencies (C++20 stdlib + OS APIs only),
   keeping the foundation supply chain trivially auditable.

## Consequences

Adopting a dependency is an ADR-level event: evaluation, pinning, adapter
design and ledger entry land together.
