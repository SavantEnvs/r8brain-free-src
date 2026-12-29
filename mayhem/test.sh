#!/usr/bin/env bash
# RUNS the known-answer self-test built by build.sh (mayhem/selftest.cpp): resampled sine RMS,
# DC gain, stop-band rejection, output counts and the C API. Counts PASS/FAIL lines; a neutered
# binary prints nothing and therefore fails for the missing checks.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
cd "$SRC"
EXPECTED=13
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
RUNNER=/mayhem/r8b_selftest
if [ ! -x "$RUNNER" ]; then echo "missing $RUNNER (build.sh bug)" >&2; emit_ctrf r8b-selftest 0 1; exit 1; fi
out="$("$RUNNER" 2>&1)"; echo "$out"
passed=$(printf '%s\n' "$out" | grep -c '^PASS ')
failed=$(printf '%s\n' "$out" | grep -c '^FAIL ')
if [ $(( passed + failed )) -lt "$EXPECTED" ]; then failed=$(( failed + EXPECTED - passed - failed )); fi
emit_ctrf r8b-selftest "$passed" "$failed"
