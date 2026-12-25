#!/usr/bin/env bash
# WEFTFORGE CTest segmented checkpoint runner (B49 P1).
# Contract: docs/design/M7_BATCH49_CTEST_CHECKPOINT_CONTRACT.md
# Usage: ctest_checkpoint.sh <build-dir> <evidence-dir>
# Append-only manifest.tsv; PASS groups skipped on resume;
# START without END = INTERRUPTED (rerun as new attempt);
# FAILED preserved, rerun only as new attempt.
set -u
build="${1:?build dir}"
ev="${2:?evidence dir}"
mkdir -p "$ev"
manifest="$ev/ctest_manifest.tsv"
heartbeat="$ev/heartbeat.txt"
touch "$manifest"

group_passed() { awk -F'\t' -v g="$1" '$1==g && $6=="PASS"{f=1} END{exit !f}' "$manifest"; }
attempt_count() { awk -F'\t' -v g="$1" '$1==g && $6=="START"{c++} END{print c+0}' "$manifest"; }

run_group() {
  local group="$1"; shift
  if group_passed "$group"; then
    echo "SKIP_PASS $group (already PASS, not double-counted)"
    return 0
  fi
  local attempt=$(( $(attempt_count "$group") + 1 ))
  local log="$ev/ctest_${group}_attempt${attempt}.log"
  local start end code result sha load
  start=$(date -u +%FT%TZ)
  load=$(cut -d' ' -f1 /proc/loadavg)
  printf '%s\t%s\t%s\t-\t-\tSTART\t-\tloadavg1=%s\n' \
    "$group" "$attempt" "$start" "$load" >> "$manifest"
  echo "START $group attempt=$attempt $start loadavg1=$load"
  ( while true; do
      printf 'group=%s attempt=%s time=%s loadavg=%s mem_avail_kb=%s\n' \
        "$group" "$attempt" "$(date -u +%FT%TZ)" \
        "$(cut -d' ' -f1-3 /proc/loadavg)" \
        "$(awk '/MemAvailable/{print $2}' /proc/meminfo)" \
        > "$heartbeat"
      sleep 60
    done ) &
  local hb=$!
  timeout 7200 "$@" > "$log" 2>&1
  code=$?
  kill "$hb" 2>/dev/null; wait "$hb" 2>/dev/null
  end=$(date -u +%FT%TZ)
  if [ "$code" -eq 0 ]; then result=PASS; else result=FAILED; fi
  sha=$(sha256sum "$log" | cut -d' ' -f1)
  printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\tlog=%s\n' \
    "$group" "$attempt" "$start" "$end" "$code" \
    "$result" "$sha" "$log" >> "$manifest"
  echo "END $group attempt=$attempt result=$result exit=$code $end sha256=$sha"
  tail -5 "$log"
  [ "$code" -eq 0 ]
}

# Mark interrupted groups from a previous invocation.
for g in unit stress rest16 repeat_run1 repeat_run2 repeat_run3; do
  starts=$(attempt_count "$g")
  ends=$(awk -F'\t' -v g="$g" '$1==g && ($6=="PASS"||$6=="FAILED"){c++} END{print c+0}' "$manifest")
  if [ "$starts" -gt "$ends" ] && ! group_passed "$g"; then
    printf '%s\t%s\t%s\t%s\t-\tINTERRUPTED\t-\tstart_without_end\n' \
      "$g" "$starts" "$(date -u +%FT%TZ)" "$(date -u +%FT%TZ)" >> "$manifest"
    echo "INTERRUPTED $g attempt=$starts (not counted PASS)"
  fi
done

overall=0
run_group unit ctest --test-dir "$build" -R '^weftforge_unit_tests$' --output-on-failure || overall=1
run_group stress ctest --test-dir "$build" -R '^weftforge_stress_tests$' --output-on-failure || overall=1
run_group rest16 ctest --test-dir "$build" -E 'weftforge_unit_tests|weftforge_stress_tests|weftforge_repeat_stability' --output-on-failure || overall=1
for i in 1 2 3; do
  run_group "repeat_run$i" bash tools/repeat_stability.sh \
    "$build/weftforge_tests" "/tmp/wf-b50-repeat-run$i" 1 || overall=1
done
echo "CHECKPOINT_DONE overall=$overall manifest=$manifest"
exit "$overall"
