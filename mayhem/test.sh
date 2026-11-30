#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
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

# Known-answer MIP solves with the oracle `cbc` that build.sh built with normal flags: each case
# checks the reported status/objective value and, where given, the solution vector Cbc writes.
CBC="$SRC/mayhem/build/test-prefix/bin/cbc"
TD="$SRC/mayhem/testdata"
[ -x "$CBC" ] || { echo "oracle cbc missing at $CBC (mayhem/build.sh did not build it)" >&2; emit_ctrf cbc-known-answer 0 1; exit 1; }
WORK="$(mktemp -d "${TMPDIR:-/tmp}/cbc-test-XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
pass=0 fail=0
check() { # check <name> <command status> ; prints result
  if [ "$2" -eq 0 ]; then echo "PASS $1"; pass=$((pass+1)); else echo "FAIL $1"; fail=$((fail+1)); fi
}
# solution file lines: "<idx> <name> <value> <reduced cost>" -> "name=value" for nonzero values
solvec() { awk '$1 ~ /^[0-9]+$/ { if ($3+0 != 0) printf "%s=%s ", $2, $3 } $1=="**" { if ($4+0 != 0) printf "%s=%s ", $3, $4 }' "$1"; }

cd "$WORK"
out="$("$CBC" "$TD/knapsack.lp" -solve -solution k.sol -quit 2>&1)"
echo "$out" | grep -Eq '^Objective value: +23$' && grep -q '^Optimal - objective value 23.00000000' k.sol && [ "$(solvec k.sol)" = "a=1 b=1 " ]; check knapsack-lp-optimum $?

out="$("$CBC" "$TD/fuzzmip.mps" -solve -solution f.sol -quit 2>&1)"
echo "$out" | grep -Eq '^Objective value: +-6.25$' && grep -q 'objective value -6.25000000' f.sol && [ "$(solvec f.sol)" = "X2=1 Y1=3 Y2=0.5 " ]; check mixed-mps-optimum $?

out="$("$CBC" "$TD/infeasible.lp" -solve -quit 2>&1)"
echo "$out" | grep -qi 'infeasible' && ! echo "$out" | grep -q 'Optimal - objective'; check infeasible-lp $?

out="$("$CBC" "$TD/fuzzmip.mps" -mipStart "$TD/fuzzmip.mst" -solve -quit 2>&1)"
echo "$out" | grep -q 'MIPStart values read for 5 variables' && echo "$out" | grep -q 'Solution with cost -6.25 found' && echo "$out" | grep -Eq '^Objective value: +-6.25$'; check mipstart-read $?

out="$("$CBC" "$TD/knapsack.lp" -initialSolve -quit 2>&1)"
echo "$out" | grep -Eq 'Optimal - Obj: 23\.5 '; check knapsack-lp-relaxation $?

cd "$SRC"
emit_ctrf cbc-known-answer "$pass" "$fail"
