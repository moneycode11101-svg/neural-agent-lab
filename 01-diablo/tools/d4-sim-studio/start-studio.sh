#!/bin/sh
set -eu
cd "$(dirname "$0")"
D4ML_ROOT=${D4ML_ROOT:-"$HOME/dev/d4ml-B"}
D4ML_PYTHON=${D4ML_PYTHON:-"$D4ML_ROOT/.venv/bin/python"}
case "$(uname -s)" in Darwin) ext=dylib ;; Linux) ext=so ;; *) exit 1 ;; esac
if [ ! -r "$D4ML_ROOT/native/d4_sim3d/libd4sim3d.$ext" ]; then
    bash "$D4ML_ROOT/native/d4_sim3d/build.sh"
fi
PYTHONDONTWRITEBYTECODE=1 PYTHONPATH="$D4ML_ROOT/src" exec "$D4ML_PYTHON" studio.py "$@"
