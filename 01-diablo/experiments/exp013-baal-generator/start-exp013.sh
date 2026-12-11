#!/bin/sh
# Local run: private CASC inputs never copied into the source tree.
set -eu
HERE=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
: "${STUDIO_DIR:?existing Studio directory with studio.py and start-studio.sh}"
: "${NATIVE_DIR:?directory with d4_sim3d.cpp and d4_sim3d.h}"
: "${CASC_MANIFEST:?existing private heightfield manifest}"
: "${CASC_HEIGHTFIELDS:?existing private npz}"
PYTHON_BIN=${PYTHON_BIN:-python3}
CACHE_DIR=${CACHE_DIR:-"${TMPDIR:-/tmp}/d4-exp013-local"}
mkdir -p "$CACHE_DIR"
"$PYTHON_BIN" "$HERE/pack_exp013.py" "$CASC_MANIFEST" "$CASC_HEIGHTFIELDS" "$CACHE_DIR/tiles-v2.bin"
clang++ -std=c++17 -dynamiclib -O2 -ffp-contract=off -I "$NATIVE_DIR" "$HERE/studio_exp013_bridge.cpp" "$NATIVE_DIR/d4_sim3d.cpp" -o "$CACHE_DIR/exp013-bridge.dylib"
exec "$STUDIO_DIR/start-studio.sh" --exp013-lib "$CACHE_DIR/exp013-bridge.dylib" --exp013-pack "$CACHE_DIR/tiles-v2.bin" "$@"
