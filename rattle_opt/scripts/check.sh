#!/usr/bin/env bash
set -euo pipefail

RO_DIR="$(cd "$(dirname "$0")/.." && pwd)"
REPO_DIR="$(cd "$RO_DIR/.." && pwd)"
CACHE="${RATTLE_BAZEL_DISK_CACHE:-$HOME/.cache/rattle-bazel-disk-cache}"

cd "$RO_DIR"
bazel test --disk_cache="$CACHE" --jobs=2 --nocache_test_results \
  @rattle_dsp_proofs//dsp_core:dsp_core_test //base/... //opt/...
bazel build --disk_cache="$CACHE" --jobs=2 \
  //:ginkgo_bridge //:libginkgo_rattle.so

python3 "${RATTLE_DSP:-$HOME/rattle}/docs/dsp/tools/dup_scan.py" \
  --min 2 --extra "$RO_DIR"

echo "Checking for axioms / unproved / unsafe in rattle_opt:"
if grep -rnE '^\s*(axiom|postulate)\b|proved\s*=\s*False|\bunproved\b' base opt src 2>/dev/null; then
  echo "ERROR: forbidden axiom/unproved marker found!" >&2
  exit 1
fi
echo "OK: 0 axioms, 0 unproved."
