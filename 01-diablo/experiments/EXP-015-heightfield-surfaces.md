# EXP-015 — Heightfield Reconstruction & Multi-layer Surface Support

Status: implemented experimental conversions, measured, and deployed diagnostics; **partial closure, not a validated replacement**. Existing engine/default geometry remain intact.

## Result

- Source-backed upper support C closes frozen Floor 3 seed 2082. **1/14 closed, 13/14 remain**.
- With the unchanged EXP-014 controller, C reaches **Floor 3 WALK 200/200** on both old and new holdouts. New Floor 1 stays **187/200**, below 98%. Do not generalize simulator completion to real-game physics fidelity.
- Reconstruction B reduces cell-center error but creates additional steep triangles and worsens fixed-route WALK. **B and D rejected as defaults**, retained as inspectable experiments.
- C is also explicitly experimental: DBA packs preserve upper/lower surface heights but not slab undersides, intermediate surfaces, or source connectivity. A zero-thickness upper support sheet is not a complete multi-layer collision model.

## Provenance and frozen protocol

Parent: EXP-014 commit `44e693b55772e7a93828f57a33a6f6aad877f31e`; no main changes. Sole worker `gpt-6-astra`, task `/root/exp015_astra60`; start 2026-12-11 16:36:41 UTC, owner MacBook Pro, internal SSD scratch. No API Run ID was issued. Baseline file hashes and seed lists are in `exp015-heightfield-surfaces/freeze.json`.

New holdout was frozen before implementation: **7000–7199, 200 per floor**. Prior evaluation: 5000–5199, 200 per floor. Four EXP-012 and ten EXP-013 failures retained without substitution. Original map placements, map hashes, masks, actors, seed, radius, speed, slope/step limits and controller code preserved. No user gameplay or recordings requested.

A: original conversion. B: eight deterministic half-relaxed center-residual projections onto the two diagonal vertices, without changing source cells or masks. This is a **center-constrained experimental reconstruction**, not a recovered original triangulation and not a validated discontinuity-aware method. C: additionally register source `upper` sample as walkable Surface ID 3, preserve existing lower ID 2, sort spans by cell. D: B+C. Existing native support query keeps current surface where possible, then considers only candidates within unchanged step limits and adequate headroom; no unconditional highest/lowest selection.

Three comparisons are separate:
1. `fixed_route_done`: original route and unchanged feedback controller. Commands can differ because geometry changes feedback. Initial Z is resampled for these route-following runs and its change is recorded.
2. `replanned_done`: same legacy planner recomputes its route on the candidate geometry. No planner tuning.
3. `exp014_controller_done`: unchanged EXP-014 improved planner/controller, which is the correct comparator to the earlier 186/200 and 193/200 report.

`replayed_commands`/`xy_max_divergence` are a fourth, strictly fixed-input diagnostic: replay original commands with baseline initial XYZ and Surface ID restored by an experiment-only hook. No later commands are invented after the baseline failed, so this replay **cannot prove whole-route completion**. The hook does not change physical thresholds or run on the hosted Site.

## Measured WALK results

| Cohort | Floor | Variant | Fixed route | Replanned legacy | Existing EXP-014 controller | Existing TP |
|---|---:|---|---:|---:|---:|---:|
| Old frozen | 1 | A | 186/200 | 186/200 | 186/200 | 186/200 |
| Old frozen | 1 | B | 127/200 | 123/200 | 185/200 | 185/200 |
| Old frozen | 1 | C | 186/200 | 186/200 | 186/200 | 186/200 |
| Old frozen | 1 | D | 127/200 | 123/200 | 185/200 | 185/200 |
| Old frozen | 3 | A | 190/200 | 190/200 | 193/200 | 193/200 |
| Old frozen | 3 | B | 131/200 | 160/200 | 179/200 | 190/200 |
| Old frozen | 3 | C | 197/200 | 197/200 | 200/200 | 199/200 |
| Old frozen | 3 | D | 136/200 | 164/200 | 187/200 | 195/200 |
| New holdout | 1 | A | 187/200 | 187/200 | 187/200 | 185/200 |
| New holdout | 1 | B | 127/200 | 125/200 | 187/200 | 186/200 |
| New holdout | 1 | C | 187/200 | 187/200 | 187/200 | 185/200 |
| New holdout | 1 | D | 127/200 | 125/200 | 187/200 | 186/200 |
| New holdout | 3 | A | 190/200 | 190/200 | 194/200 | 196/200 |
| New holdout | 3 | B | 139/200 | 164/200 | 182/200 | 190/200 |
| New holdout | 3 | C | 194/200 | 194/200 | 200/200 | 200/200 |
| New holdout | 3 | D | 142/200 | 167/200 | 190/200 | 194/200 |

All 800 requested old/new map instances generated; no failed seed was dropped. CSVs include map hash, first native rejection kind, contacts, stuck time, seam counts, reconstruction residuals, over-45° cell count, replay divergence and timings. Successful point connectivity is not asserted to be cylinder traversability.

## Source audit: observed facts versus assumptions

Read the existing local `world_sim/casc_heightfield.py`, its tests, heightfield manifest and NPZ. The extractor operates on 0.5-WU walkable voxel slabs, applies the established 2-WU vertical offset, selects the highest observed primary surface, and preserves lowest/highest surface samples. At 1-WU resolution it averages four primary samples, takes overhang upper maximum/lower minimum, then EXP-013 averages incident walkable cell heights again into shared vertices.

**Verified mismatch:** original overhang primary floor is the upper observed walkable surface, while the assembled scene previously registered only its lower support. C tests this omission using retained upper observations, not an invented height from the averaged mesh. It changes Floor 3 2082 from failure to completion; other frozen failures remain or expose a later slope rejection. First rejection categories alone do not prove the source terrain is wrong.

All 189 tiles audited in `raw-audit.csv`. For the 125 iceCave/keep tiles, unweighted per-tile mean raw-sample residual RMSE: coarse cells **0.08542 WU**, diagonal-triangulated reconstruction **0.10513 WU**, bilinear comparison **0.10437 WU**. Bilinear is a comparison only, never substituted for native triangles. The mean finite-difference slope-proxy discrepancy is **7.27091°**, not a ground-truth mesh normal error. Walkable sample masks and coordinate spacing are explicit in `audit_raw.py`.

Raw surface normals and original triangle topology are not in these packs. Full-surface thickness, lower ceiling underside, source layer adjacency and intermediate layers cannot be recovered from extrema alone. The broader 189-tile source includes up to three layers; iceCave/keep subset contains at most two under this extractor. These are limitations of the exported representation, not proof that the engine can safely fill missing geometry.

No smoothing, collision-radius reduction, step/slope relaxation, discarded failures or successful-route substitution was used. Constrained triangulation and discontinuity-aware reconstruction remain unvalidated; implementing them without source topology would move the uncertainty rather than close it. No new generator, RL training, runtime memory access or anti-cheat interaction.

## Synthetic and reproducibility checks

`synthetic.cpp`: **13/13** analytical checks: flat/continuous/steep ramps, staircase plateaus, cliff preserved, bridge lower and upper support, low-ceiling rejection, no layer teleport, valid transition, rejected oversized step, narrow-corridor clearance, and exact triangle raycast. These are geometry-query tests, not a claim that a full dynamic controller test suite is complete.

Native/WASM: **48** cases over synthetic and private actual packs, floors 1/3, seeds 2002/2082/7000, A–D. All numeric values within 1e-9; 28/48 JSON outputs exact; maximum observed difference **9.992e-14**. Cross-platform bit-exact physics is **not** claimed. 1,600 repeated new-holdout A–D metric rows identical after excluding timings (`determinism.json`). No new multithreaded stress test in this experiment; existing EXP-014 concurrency design preserved.

## Performance

`bench.csv` separates ABI step-only timing (100 repeats of fixed recorded simulator commands; reset outside timer) from delivered steps/s including unchanged legacy path planning and controller. Debug `-O0 -g`, release `-O3 -ffp-contract=off`, WASM `-O3`; floors 1/3 seed 7000, A/C. Single process measurements, not a statistically stable speedup claim. Peak footprint during repeat cohort: **27,509,120 bytes**. Browser linear memory was not exposed by the modularized runtime; no invented value.

| Runtime | Floor | Variant | Step-only SPS | Delivered SPS |
|---|---:|---|---:|---:|
| release | 1 | A | 6,633,861 | 781,955 |
| debug | 1 | A | 872,723 | 175,264 |
| wasm | 1 | A | 3,852,219 | 522,113 |
| release | 1 | C | 6,616,537 | 755,788 |
| debug | 1 | C | 869,081 | 174,076 |
| wasm | 1 | C | 3,932,489 | 576,139 |
| release | 3 | A | 6,355,025 | 759,649 |
| debug | 3 | A | 835,187 | 182,811 |
| wasm | 3 | A | 3,882,843 | 646,065 |
| release | 3 | C | 6,457,370 | 790,632 |
| debug | 3 | C | 831,551 | 177,994 |
| wasm | 3 | C | 3,810,635 | 613,032 |

These timings are not directly comparable with EXP-014's 400-map aggregate because this is a two-map microbenchmark. No general throughput-recovery claim is made.

## D4 Sim Studio

Same owner-private Site: https://d4-sim-studio-moneycode.workspace-857682.chatgpt.site/

Added independent A/B/C/D selection, original source-cell samples, original/candidate triangular height, surface-normal arrows, source upper/lower supports and IDs, thin-span views, headroom annotation, collision cylinder, first rejection-cell cross-section, WALK/TP outcomes and cohort summary. Existing EXP-014 controls and WASM engine retained. Source samples are coarse exported CASC observations, not a full original mesh. The cross-section is an X–Z projected slice, not a complete orbitable 3D renderer.

Actual owner Chrome verified deployed page, WASM map generation, A/D switching and existing TP selection; toolbar says private. Access metadata remained sole owner, zero external visitors. Local actual-pack file chooser QA was blocked by the extension's file-URL permission; permission was not changed. Actual packs were still validated in Native/Node-WASM without transfer. No IndexedDB cache added; original browser-memory-only loading remains. No raw/derived map geometry or personal recording uploaded to GitHub or hosting.

## Follow-up required for full closure

1. Preserve full per-0.5WU vertical voxel spans and slab undersides in a local-only versioned pack, rather than min/max extrema, and prove connected surface identities across cells before promoting C.
2. Compare source-resolution triangulation and discontinuity boundaries against the exact 13 unresolved map locations, with raw walkable slab evidence. Do not tune the planner to conceal geometry defects.
3. Expand synthetic tests to full swept-cylinder motions, sloped multilayer supports and stair traversal, then rerun untouched new holdouts. No further user data collection is required.

The 98% Floor 1 target and full 14-case root-cause closure are **not achieved**. Current deliverable is tested experimental code and a working private diagnostic Site, with the successful Floor 3 contribution isolated and the harmful reconstruction candidate rejected.

## Primary implementation references

- [Recast span representation](https://recastnav.com/structrcSpan.html): explicit vertical minimum/maximum; supports retaining full spans rather than surface extrema.
- [Bullet heightfield implementation](https://github.com/bulletphysics/bullet3/blob/master/src/BulletCollision/CollisionShapes/btHeightfieldTerrainShape.cpp): triangle diagonal selection is part of collision geometry, not equivalent to bilinear sampling.
- [Jolt CharacterBase](https://github.com/jrouwe/JoltPhysics/blob/master/Jolt/Physics/Character/CharacterBase.h): supporting-volume and ground-state distinction informs diagnostics, not a controller replacement.
- [PhysX character controllers](https://nvidia-omniverse.github.io/PhysX/physx/5.3.1/docs/CharacterControllers.html): step/slope constraints remain separate from collision shape and sweep behavior.

## Reproduction

See `exp015-heightfield-surfaces/README.md`. Source code, seed manifest and numeric summaries only. Private DBA1/DBA2 and original NPZ/manifest are required locally; never commit or upload them.
