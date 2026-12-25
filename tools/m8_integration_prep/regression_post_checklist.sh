#!/usr/bin/env bash
# M8 POST-integration regression CHECKLIST (design only).
# Integration branch NOT approved/created; every item below is a
# gate for that future branch. This script only prints the list
# and refuses to claim execution.
set -euo pipefail
cat <<'LIST'
[ ] flag-off vs baseline frame-identity / numeric equivalence proof
[ ] CPU reference vs GPU output sampling, tolerance pre-registered+frozen
[ ] full CTest assembly no regression; frame-graph pass order review
[ ] Ubuntu build evidence + Windows foreground build/run evidence
[ ] fixed-camera screenshot visual acceptance (4 cameras)
[ ] resource aliasing/lifetime review on real RHI resources
[ ] GPT merge ruling (no merge / no default-on without it)
LIST
echo "CHECKLIST ONLY - integration branch not approved, nothing run"
