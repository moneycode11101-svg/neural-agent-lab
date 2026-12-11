#!/bin/sh
set -eu
cd "$(dirname "$0")"
em++ -O3 -std=c++17 -fexceptions src/studio.cpp src/d4_sim3d.cpp -o dist/engine.mjs -sMODULARIZE -sEXPORT_ES6 -sENVIRONMENT=web,node -sALLOW_MEMORY_GROWTH -sMAXIMUM_MEMORY=268435456 -sEXPORTED_FUNCTIONS=_studio_run,_studio_exp15,_studio_bench -sEXPORTED_RUNTIME_METHODS=cwrap,FS -sFILESYSTEM=1
