#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

# Ensure common Windows/MinGW tool paths are visible under Git Bash
if [[ "$(uname -s)" == MINGW* || "$(uname -s)" == MSYS* ]]; then
  export PATH="/c/Program Files/CMake/bin:/c/ProgramData/mingw64/mingw64/bin:$PATH"
  if [[ -n "${USERPROFILE:-}" ]]; then
    PY_SCRIPTS="$(cygpath -u "$USERPROFILE")/AppData/Roaming/Python/Python314/Scripts"
    [[ -d "$PY_SCRIPTS" ]] && export PATH="$PY_SCRIPTS:$PATH"
  fi
  export CMAKE_GENERATOR="${CMAKE_GENERATOR:-MinGW Makefiles}"
fi

BUILD_DIR="${BUILD_DIR:-build-coverage}"
REPORTS_DIR="$ROOT_DIR/reports"
COV_HTML_DIR="$REPORTS_DIR/coverage"

mkdir -p "$REPORTS_DIR" "$COV_HTML_DIR"

# Remove stale .gcda files before running tests so coverage reflects this run cleanly
if [[ -d "$BUILD_DIR" ]]; then
  find "$BUILD_DIR" -name "*.gcda" -delete 2>/dev/null || true
fi

echo "=== 1. Configuring & building coverage target (${BUILD_DIR}) ==="
cmake --preset coverage -B "$BUILD_DIR"
cmake --build "$BUILD_DIR" -j4

echo "=== 2. Running unit & integration tests ==="
set +e
ctest --test-dir "$BUILD_DIR" --output-on-failure 2>&1 | tee "$REPORTS_DIR/test_output.txt"
CTEST_EXIT=${PIPESTATUS[0]}
set -e
if [[ $CTEST_EXIT -ne 0 ]]; then
  echo "ERROR: ctest failed with exit code $CTEST_EXIT"
  exit "$CTEST_EXIT"
fi

echo "=== 3. Generating gcovr coverage reports (target >= 80% line coverage on src/) ==="
GCOVR_CMD=(gcovr)
if ! command -v gcovr >/dev/null 2>&1; then
  GCOVR_CMD=(python -m gcovr)
fi

set +e
"${GCOVR_CMD[@]}" \
  --root . \
  --filter "src/" \
  --exclude "tests/" \
  --exclude ".*_deps.*" \
  --exclude ".*CMakeFiles.*" \
  --txt "$REPORTS_DIR/coverage_summary.txt" \
  --txt-summary \
  --html-details "$COV_HTML_DIR/index.html" \
  --fail-under-line 80 \
  "$BUILD_DIR"
GCOVR_EXIT=$?
set -e

echo ""
echo "=== Coverage Summary (reports/coverage_summary.txt) ==="
cat "$REPORTS_DIR/coverage_summary.txt"

if [[ $GCOVR_EXIT -ne 0 ]]; then
  echo "ERROR: Coverage check failed (below 80% line coverage on src/ or gcovr error)."
  exit "$GCOVR_EXIT"
fi

echo "=== All tests passed and line coverage >= 80% ==="
