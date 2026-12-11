# D4 Baal floor 1 and 3: native generator companion

[Experiment, inputs, and results](../EXP-012-baal-random-floor1-floor3-prototype.md) · [tile metadata](tile-catalog.csv) · [abstract topology](topology.md).

This directory contains only authored generator, pack adapter, and probe sources. It intentionally does not include engine sources, game bytes, a runnable asset pack, or screenshots. Use an existing authorized D4 C++17 simulator tree and its `d4_sim3d.h`/`d4_sim3d.cpp`. Place these four source files beside those two dependencies for testing, without overwriting the engine. The Python pack helper also requires NumPy and your existing authorized CASC heightfield archive plus manifest. Keep generated pack files outside the repo.

With those dependencies present:

```sh
python3 pack_baal_tiles.py /path/to/heightfield-manifest.json /path/to/heightfields.npz /tmp/d4-baal-tiles.bin
clang++ -std=c++17 -O2 -ffp-contract=off d4_baal_test.cpp d4_sim3d.cpp -o /tmp/d4-baal-check
/tmp/d4-baal-check /tmp/d4-baal-tiles.bin
clang++ -std=c++17 -O2 -ffp-contract=off d4_baal_walk_probe.cpp d4_sim3d.cpp -o /tmp/d4-baal-walk
/tmp/d4-baal-walk /tmp/d4-baal-tiles.bin
/tmp/d4-baal-walk /tmp/d4-baal-tiles.bin clearance
/tmp/d4-baal-walk /tmp/d4-baal-tiles.bin clearance holdout
```

The graph-test exit is a generated-scene initialization and reachability check, not a live-game fidelity pass. The WALK probe measures relative simulated tracking with no claim of source-game ground truth.
