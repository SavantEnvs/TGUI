#!/usr/bin/env bash
# mayhem/test.sh — runs TGUI's own Catch2 test suite (built by build.sh in build-tests/) against the
# SDL_RENDERER backend with SDL's offscreen video driver (no display needed). The suite asserts
# widget behavior, layouts, form/theme (de)serialization and compares rendered output to the
# expected images in tests/expected. Emits CTRF counts per Catch test case.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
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

RUNNER="$SRC/build-tests/tests/tests"
if [ ! -x "$RUNNER" ]; then
  echo "test runner $RUNNER missing — run mayhem/build.sh first" >&2
  emit_ctrf "catch2" 0 1
  exit 1
fi

# The suite reads resources/ and expected/ relative to its own directory and writes screenshots there.
cd "$SRC/build-tests/tests"
out=$(SDL_VIDEODRIVER=offscreen "$RUNNER" --backend=SDL_RENDERER 2>&1); rc=$?
printf '%s\n' "$out" | tail -n 15

# Catch summary: "All tests passed (A assertions in N test cases)" or
#                "test cases: N | P passed | F failed"
line=$(printf '%s\n' "$out" | grep -E '^(All tests passed|test cases:)' | tail -n 1)
total=0; passed=0; failed=0
if [[ "$line" =~ ^All\ tests\ passed\ \(([0-9]+)\ assertions?\ in\ ([0-9]+)\ test\ cases?\) ]]; then
  total=${BASH_REMATCH[2]}; passed=$total
elif [[ "$line" =~ test\ cases:\ +([0-9]+)\ \|\ +([0-9]+)\ passed\ \|\ +([0-9]+)\ failed ]]; then
  total=${BASH_REMATCH[1]}; passed=${BASH_REMATCH[2]}; failed=${BASH_REMATCH[3]}
elif [[ "$line" =~ test\ cases:\ +([0-9]+)\ \|\ +([0-9]+)\ failed ]]; then
  total=${BASH_REMATCH[1]}; failed=${BASH_REMATCH[2]}
fi
if [ "$total" -eq 0 ] || [ "$rc" -ne 0 -a "$failed" -eq 0 ]; then
  echo "no Catch summary parsed or runner exited $rc without reported failures" >&2
  failed=$(( failed + 1 ))
fi
emit_ctrf "catch2" "$passed" "$failed"
