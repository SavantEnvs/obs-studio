#!/usr/bin/env bash
#
# mayhem/test.sh — runs obs-studio's own cmocka unit tests (test/cmocka) plus mayhem/selftest's
# known-answer checks of the fuzzed parsers, all built by mayhem/build.sh with normal flags.
# exit 0 = pass. PATCH-grade oracle: the grader rebuilds (build.sh) then runs this.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

T="$SRC/mayhem/out/tests"
passed=0; failed=0
for t in test_serializer test_darray test_bitstream test_os_path; do
  if [ ! -x "$T/$t" ]; then echo "missing $T/$t (build.sh bug)" >&2; failed=$((failed+1)); continue; fi
  out="$("$T/$t" 2>&1)"; rc=$?
  echo "$out"
  # cmocka prints "[  PASSED  ] N test(s)." / "[  FAILED  ] N test(s)..."
  p=$(printf '%s\n' "$out" | sed -n 's/^\[  PASSED  \] \([0-9]*\) test.*/\1/p' | tail -1)
  f=$(printf '%s\n' "$out" | sed -n 's/^\[  FAILED  \] \([0-9]*\) test.*/\1/p' | tail -1)
  if [ -z "$p$f" ]; then echo "FAIL $t: no cmocka summary (rc=$rc)"; failed=$((failed+1)); continue; fi
  passed=$((passed+${p:-0})); failed=$((failed+${f:-0}))
  [ "$rc" -eq 0 ] || [ -n "$f" ] || failed=$((failed+1))
done
# obs-x264-test is not cmocka: one test, its exit code is the verdict (CHECK() exits 1 on failure)
if [ ! -x "$T/obs-x264-test" ]; then
  echo "missing $T/obs-x264-test (build.sh bug)" >&2; failed=$((failed+1))
elif "$T/obs-x264-test"; then
  echo "PASS obs-x264-test"; passed=$((passed+1))
else
  echo "FAIL obs-x264-test (rc=$?)"; failed=$((failed+1))
fi
if [ -x "$T/obs_selftest" ]; then
  out="$("$T/obs_selftest" 2>&1)"; echo "$out"
  passed=$((passed+$(printf '%s\n' "$out" | grep -c '^PASS ')))
  failed=$((failed+$(printf '%s\n' "$out" | grep -c '^FAIL ')))
  [ "$(printf '%s\n' "$out" | grep -c '^PASS ')" -eq 8 ] || { echo "FAIL obs_selftest: expected 8 PASS lines"; failed=$((failed+1)); }
else
  echo "missing $T/obs_selftest (build.sh bug)" >&2; failed=$((failed+1))
fi
emit_ctrf "cmocka+selftest" "$passed" "$failed" 0
