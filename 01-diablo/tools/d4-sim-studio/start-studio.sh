#!/bin/sh
set -eu
cd "$(dirname "$0")"
D4ML_ROOT=${D4ML_ROOT:-/Volumes/Dev/d4ml}
test -r "$D4ML_ROOT/native/d4_sim3d/d4_geom3d.hpp"
test -x "$D4ML_ROOT/.venv/bin/python"
/usr/bin/clang++ -std=c++17 -dynamiclib -O2 -I "$D4ML_ROOT/native/d4_sim3d" bridge.cpp -o bridge.dylib
PYTHONPATH="$D4ML_ROOT/src" PYTHONDONTWRITEBYTECODE=1 exec "$D4ML_ROOT/.venv/bin/python" studio.py --ui-dir "$PWD/ui" "$@"
