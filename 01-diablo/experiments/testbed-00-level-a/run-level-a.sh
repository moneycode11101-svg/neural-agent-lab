#!/usr/bin/env bash
# Public reproduction entrypoint. The executable tests and inputs remain local.
set -euo pipefail
umask 077
here="$(cd "$(dirname "$0")" && pwd)"
: "${D4KH_PROJECT_DIR:?Set this to a local checkout with TESTBED-00 and the portal fixture}"
: "${D4KH_E2E_GOLD:?Set this to the pinned local 37-map fixture JSON}"
: "${D4KH_E2E_V5:?Set this to the pinned local v5 Core ML package}"
[[ "$(uname -s)" == Darwin ]] || { echo "This harness requires macOS." >&2; exit 2; }
[[ -r "$D4KH_PROJECT_DIR/scripts/test.sh" && -r "$D4KH_E2E_GOLD" && -r "$D4KH_E2E_V5/Manifest.json" ]] || {
  echo "Missing local checkout, fixture, or model. This public repository does not contain them." >&2; exit 2;
}
command -v python3 >/dev/null || { echo "Python 3 is required." >&2; exit 2; }
D4KH_E2E_GOLD="$(cd "$(dirname "$D4KH_E2E_GOLD")" && pwd)/$(basename "$D4KH_E2E_GOLD")"
D4KH_E2E_V5="$(cd "$D4KH_E2E_V5" && pwd)"
export D4KH_E2E_GOLD D4KH_E2E_V5
export D4KH_TESTBED_FIXED_WORK=1 D4KH_TESTBED_VISIBLE_ONLY_TAB=1
unset D4KH_E2E_MAPS D4KH_E2E_TRACE D4KH_TESTBED_SCALE_PROBE D4KH_TESTBED_HUD_PROBE
r="$(mktemp -d "${TMPDIR:-/tmp}/testbed00-level-a.XXXXXX")"
echo "Results (local only): $r"
cd "$D4KH_PROJECT_DIR"
for i in 1 2; do
  out="$r/repeat-$i"
  mkdir "$out"
  export D4KH_TESTBED_OUT="$out" D4KH_E2E_OUT="$out" D4KH_TESTBED_PORTAL_OUT="$out"
  if [[ "$i" == 2 ]]; then set -- --skip-build; else set --; fi
  echo "Running repeat $i/2"
  if ! bash scripts/test.sh -c release "$@" --filter 'BaalLiveWrapperE2ESimTests.testbed00' > "$out/test.log" 2>&1; then
    tail -40 "$out/test.log" >&2
    exit 1
  fi
done
python3 - "$r" "$here/validation.json" <<'PY' | tee "$r/verification.txt"
import json
import sys
from pathlib import Path

def require(condition, message):
    if not condition:
        raise SystemExit(message)
def load(path):
    return json.loads(path.read_text())
root, reference = map(Path, sys.argv[1:])
ref = load(reference)
reports = [load(root / f"repeat-{i}/summary.json") for i in (1, 2)]
def cells(report):
    return {(c["policy"], c["profile"]): c for c in report}
a, b = map(cells, reports)
expected = {(c["policy"], c["condition"]): c for c in ref["cells"]}
require(len(a) == len(b) == 4 and a.keys() == b.keys() == expected.keys(), "Unexpected matrix")
for key, baseline in expected.items():
    x, y = a[key], b[key]
    require(x["tabObservation"] == y["tabObservation"] == "visible-only-proxy", "Wrong observation profile")
    require(x["scale"] == y["scale"] == 2.4, "Wrong scale")
    index = lambda cell: {(r["name"], r["seed"]): r for r in cell["rows"]}
    p, q = map(index, (x, y))
    require(len(p) == len(q) == len(x["rows"]) == len(y["rows"]) == baseline["maps"], "Missing or duplicate fixture")
    require(p == q and all(len(row.get("actionSHA256", "")) == 64 for row in p.values()), f"{key}: repeat/evidence mismatch")
    solved = sum(row["outcome"] == "SOLVED" for row in p.values())
    require(solved == baseline["arrivals"], f"{key}: differs from published aggregate")
    times = (x["wallSeconds"], y["wallSeconds"])
    require(all(0 < t <= 30 for t in times), f"{key}: exceeded 30 seconds")
    print(f"{key}: {solved}/{len(p)}; {times[0]:.3f}s / {times[1]:.3f}s; repeated exactly")
p, q = [load(root / f"repeat-{i}/portal-summary.json") for i in (1, 2)]
want = [(r["condition"], r["classification"], r["outcome"]) for r in ref["synthetic_portal"]]
require(p == q and [(r["condition"], r["classification"], r["outcome"]) for r in p] == want, "Synthetic portal mismatch")
print("PASS: 148/148 repeat equality and five synthetic portal controls.")
PY
