# EXP-014 native walking diagnostics and Studio patch

Continue from the EXP-013 companion in the parent directory. The trace build copies the original engine files and instruments only that copy. No engine ABI or production physics thresholds are changed.

```sh
E=/path/to/existing/native/d4_sim3d
T=$(mktemp -d)
python3 instrument_native.py "$E" "$T"
clang++ -std=c++17 -O2 -ffp-contract=off -I "$T" -I ../exp012-baal-generator -I ../exp013-baal-generator exp014_probe.cpp "$T/d4_sim3d.cpp" -o "$T/exp014-probe"
"$T/exp014-probe" /path/to/DBA1-private.bin /path/to/DBA2-private.bin freeze
"$T/exp014-probe" /path/to/DBA1-private.bin /path/to/DBA2-private.bin ablate
"$T/exp014-probe" /path/to/DBA1-private.bin /path/to/DBA2-private.bin holdout2
"$T/exp014-probe" /path/to/DBA1-private.bin /path/to/DBA2-private.bin determinism
"$T/exp014-probe" /path/to/DBA1-private.bin /path/to/DBA2-private.bin bench baseline
"$T/exp014-probe" /path/to/DBA1-private.bin /path/to/DBA2-private.bin bench modified
clang++ -std=c++17 -O2 -ffp-contract=off -I "$T" test_corner.cpp "$T/d4_sim3d.cpp" -o "$T/test-corner"
"$T/test-corner"
```

Mode `dump 12 1 14` (or any of the 14 frozen seed triples) returns plans and measured traces to standard output. Do not publish them as raw derived data. Ablation modes: 0 original; 1 smaller radius; 2 uphill threshold range; 3 step range; 4 flat geometry; 5 drop lower-layer span handling; 6 remove actors; 7 same-route seam-only height smoothing; 8 synthetic upper support added to existing lower-only columns. None of 1–8 are production options.

For Studio, take the existing Studio source **after applying EXP-013 Studio patch and installing its adapter**; then apply `studio-exp014.patch` from its repository root. Copy `walk-debug.js` into the Studio `ui` directory. Add `--walk-debug-bin "$T/exp014-probe" --walk-debug-exp012-pack /path/to/DBA1-private.bin` to your existing EXP-013 start command. Only the 14 frozen triples are accepted by the diagnostic endpoint. Private assets are local. Original fixed and seeded-random controls remain available.
