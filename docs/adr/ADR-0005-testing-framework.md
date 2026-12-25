# ADR-0005: Testing Framework

Status: ACCEPTED (M1, WF-M1-001; GPT verdict #1 requires the decision first)
Date: 2026-12-08

## Decision

Adopt **Catch2 v3.7.1** (amalgamated distribution) as the WEFTFORGE test
framework.

- Source: official GitHub release `catchorg/Catch2` v3.7.1,
  `catch_amalgamated.hpp` + `catch_amalgamated.cpp`, vendored under
  `third_party/catch2/` so builds are reproducible offline.
- SHA-256 (recorded at adoption, verified on every clean checkout):
  - `catch_amalgamated.hpp`: `91d47e2ddfb2949df22ff582d6c292554184da743e11d3811dcdd06b5b0a159b`
  - `catch_amalgamated.cpp`: `450fc5f213a87668f0f48c91a2afa4f4226186fef453d36e6fa3bc184ccdb9ba`
- License: Boost Software License 1.0 (test-only dependency; never linked
  into engine runtime or game builds).
- Integration: separate `weftforge_catch2` static target compiled without
  project warning flags; engine code never includes Catch2 headers (adapter
  boundary = test targets only).

## Test taxonomy (tags)

- `[unit]` — single-module behavior
- `[integration]` — multi-module end-to-end scenarios
- `[stress]` — multithreaded/high-volume load
- `[fault]` — fault injection and error paths

## CI/reporting contract

- CTest runs the suite with the JUnit reporter (`build/test-results.xml`)
  for automated test reports.
- Dedicated CTest entries: full suite, `[stress]` subset, repeat-stability
  (3 consecutive full runs), smoke run, content audit, state check.
- VERIFIED status still requires passing tests with recorded evidence.

## Alternatives considered

- Keep the M0 in-repo harness: zero dependencies and fast, but lacks
  sections/fixtures, tag filtering, structured reporters and benchmarking
  support that M1 gates require (stress/fault/repeat/report). Rejected as
  the long-term framework; its 29 tests migrate to Catch2.
- GoogleTest: strong, but heavier build integration (FetchContent network
  fetch or vendored tree) and no amalgamated single-file option. Rejected
  for now; revisit if mocking (gMock) becomes necessary.
