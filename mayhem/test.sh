#!/usr/bin/env bash
#
# mayhem/test.sh — RUNS upstream's gtest suite (Qt-free wxdata subset: awips, common, gr, types, util,
# wsr88d, over the real test data) plus the small known-answer oracle (mayhem/oracle.cpp), both built
# by build.sh with the project's normal flags. Emits one CTRF report.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
cd "$SRC"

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

# 1) Upstream's gtest suite (Qt-free wxdata subset; build.sh lists the excluded files), run against the
#    real test data (test/data submodule, cached in /opt/toolchains/deps by the Dockerfile).
GTEST=build-test/wxgtest
ORACLE=build-test/wxoracle
for r in "$GTEST" "$ORACLE"; do
  if [ ! -x "$r" ]; then
    echo "missing $r (mayhem/build.sh builds it)" >&2
    emit_ctrf wxtest 0 1 0
    exit 1
  fi
done

gout="$("$GTEST" 2>&1)"; grc=$?
printf '%s\n' "$gout" | tail -40
gp="$(sed -nE 's/^\[  PASSED  \] ([0-9]+) tests?\..*/\1/p' <<<"$gout" | tail -1)"
gs="$(sed -nE 's/^\[  SKIPPED \] ([0-9]+) tests?, listed below.*/\1/p' <<<"$gout" | tail -1)"
gf="$(sed -nE 's/^\[  FAILED  \] ([0-9]+) tests?, listed below.*/\1/p' <<<"$gout" | tail -1)"
gp="${gp:-0}"; gs="${gs:-0}"; gf="${gf:-0}"
if [ "$gp" -eq 0 ] && [ "$gf" -eq 0 ]; then gf=1; fi        # nothing ran, or the runner crashed
if [ "$grc" -ne 0 ] && [ "$gf" -eq 0 ]; then gf=1; fi        # non-zero exit with no FAILED list = crash

# 2) Supplementary known-answer oracle (mayhem/oracle.cpp).
out="$("$ORACLE" 2>&1)"; rc=$?
echo "$out"
line="$(printf '%s\n' "$out" | grep '^ORACLE passed=' | tail -1)"
if [ -z "$line" ]; then
  op=0; of=1
else
  op="$(sed -E 's/.*passed=([0-9]+).*/\1/' <<<"$line")"
  of="$(sed -E 's/.*failed=([0-9]+).*/\1/' <<<"$line")"
  [ "$rc" -eq 0 ] || of=$(( of > 0 ? of : 1 ))
fi
emit_ctrf gtest+wxoracle $(( gp + op )) $(( gf + of )) "$gs"
