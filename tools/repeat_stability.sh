#!/usr/bin/env bash
# WEFTFORGE repeat-stability runner (WF-M7 batch33 P0).
#
# Runs the unit-test binary N times, preserving each run's raw log.
# On failure it reports the exact run index, the binary exit code,
# the failing test-case identity (Catch2 FAILED blocks with their
# test-case headers) and the summary, then exits nonzero. Raw logs
# are never deleted or truncated by this script; a green run never
# cancels a red one (first failure stops the sequence, as before).
#
# Usage: repeat_stability.sh <test-binary> <log-dir> [runs]
set -u

bin="${1:?usage: repeat_stability.sh <test-binary> <log-dir> [runs]}"
log_dir="${2:?usage: repeat_stability.sh <test-binary> <log-dir> [runs]}"
runs="${3:-3}"

mkdir -p "$log_dir"

for i in $(seq 1 "$runs"); do
  log="$log_dir/repeat_stability_$i.log"
  "$bin" > "$log" 2>&1
  code=$?
  if [ "$code" -ne 0 ]; then
    echo "REPEAT_RUN_${i}_FAILED exit_code=$code log=$log"
    echo "--- failing test identity (run $i) ---"
    # Catch2 failure blocks: test-case header, separator, location,
    # then "FAILED:" with the assertion. Print context around each.
    grep -n -B 12 -A 6 'FAILED:' "$log" || true
    echo "--- summary (run $i) ---"
    tail -30 "$log"
    exit "$code"
  fi
  echo "REPEAT_RUN_${i}_OK log=$log"
done

echo "REPEAT_STABILITY_OK runs=$runs"
