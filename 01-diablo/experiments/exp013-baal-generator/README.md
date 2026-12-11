# EXP-013: variable-size CASC and Studio companion

[Experiment and limitations](../EXP-013-baal-multisize-studio.md). Source only: do not commit generated tiles, data packs, screenshots, original recordings, or asset bytes.

## Mac Studio
Apply `studio-exp013.patch` in a clean Studio checkout based on `1bfbc90203ad975385488f082c74f7a9e7f48891` (the existing `d4-sim-studio-v0.1.0` work branch). The patch preserves the fixed-scene mode and only enables random controls if both launch arguments are provided.

```sh
git -C "$STUDIO_REPO" apply --check /path/to/studio-exp013.patch
git -C "$STUDIO_REPO" apply /path/to/studio-exp013.patch
cp /path/to/exp013_adapter.py "$STUDIO_REPO/01-diablo/tools/d4-sim-studio/"
export STUDIO_DIR="$STUDIO_REPO/01-diablo/tools/d4-sim-studio"
export NATIVE_DIR=/path/to/existing/native/d4_sim3d
export CASC_MANIFEST=/path/to/private/blizzard_heightfields_v1_manifest.json
export CASC_HEIGHTFIELDS=/path/to/private/blizzard_heightfields_v1.npz
export PYTHON_BIN=/path/to/python-with-numpy
./start-exp013.sh --port 49567
```

Open http://127.0.0.1:49567/ on the same Mac. Fixed mode opens first. In EXP-013 select 1 or 3, enter an unsigned 64-bit seed, and click 생성. The original Studio launcher still expects its existing `D4ML_ROOT` with a configured Python environment and fixed-tile data. Random mode uses the separate authored native bridge. Both input packs are read locally; data is not hosted externally.

## Re-run on the existing engine
With `NATIVE_DIR` as above, compile against the unchanged native ABI:

```sh
python3 pack_exp013.py "$CASC_MANIFEST" "$CASC_HEIGHTFIELDS" /tmp/exp013-tiles.bin
clang++ -std=c++17 -O2 -ffp-contract=off -DEXP013_PROBE -I "$NATIVE_DIR" probe_exp013.cpp "$NATIVE_DIR/d4_sim3d.cpp" -o /tmp/probe-exp013
/tmp/probe-exp013 /tmp/exp013-tiles.bin grid 1000
/tmp/probe-exp013 /tmp/exp013-tiles.bin walk 100
/tmp/probe-exp013 /tmp/exp013-tiles.bin diagnostic
```

Ablations are diagnostics against the preceding EXP-012 data. Build `ablate_exp012.cpp` against the same C ABI and include `../exp012-baal-generator`; use its original DBA1 pack. Set `D4_ABLATION` to `baseline`, `radius`, `slope`, `step`, `layers`, `actors`, or `flat`. Pass `clearance` (seeds 0–19) or `clearance holdout` (1000–1019). The planned path stays frozen when one collision parameter changes. `bench_exp013.cpp` needs both headers; invocation: `bench 12|13 1|3 /path/to/versioned-pack.bin`.

Graph pass and WALK pass are separate. The tested generated volume is an approximation. No exact real-map seed, pixel alignment, original DRLG, or live-game physics claim.
