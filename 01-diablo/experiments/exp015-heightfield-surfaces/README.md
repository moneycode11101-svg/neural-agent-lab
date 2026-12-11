# EXP-015 reproduction

C++17 compiler, Python + NumPy for raw audit, and existing private DBA packs required. No private asset is bundled.

```sh
clang++ -std=c++17 -O3 -ffp-contract=off src/experiment.cpp src/d4_sim3d.cpp -o experiment
clang++ -std=c++17 -O3 -ffp-contract=off src/synthetic.cpp -o synthetic
./synthetic
./experiment /private/DBA1.bin /private/DBA2.bin frozen > frozen.csv
./experiment /private/DBA1.bin /private/DBA2.bin 5000 > old.csv
./experiment /private/DBA1.bin /private/DBA2.bin 7000 > new.csv
python3 audit_raw.py /private/heightfields.npz /private/manifest.json > raw.csv
```

For debug use `-O0 -g`. A–D conversion is explicit; the default engine remains baseline. `x15_set_initial_pose` is a test-only replay hook, not a production geometry workaround. CLI errors fail instead of becoming zero-valued successes. Fixed-input replay stops at the end of the baseline recording and is not a whole-route completion test.

To build the browser edition, copy `web/` to `dist/`, activate existing Emscripten, then `sh build-wasm.sh`. Site metadata and private credentials are deliberately excluded. Build output includes only synthetic procedural tiles and browser-local pack support. Do not upload packs. The existing hosted owner's private Site was updated separately through Sites.

The new holdout, hashes and timestamp were frozen before modifications in `freeze.json`. `eval-*.csv` are full A/B/C/D metrics; `synthetic.csv`, `raw-audit.csv`, `bench.csv`, `parity.json`, `determinism.json` report checks. Determinism excludes elapsed time. Native/WASM numeric tolerance is 1e-9, not a bit-exact claim.
