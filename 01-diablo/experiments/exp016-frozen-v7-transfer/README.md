# EXP-016 local reproduction

Use the authenticated owner archive with the final v7 checkpoint. Model state, ONNX binaries, input packs, raw replay data and traces are deliberately missing from this branch. Versions used: Mac Python 3.12, PyTorch 2.15, ONNX Runtime 1.32. No optimizer call, training or live-game automation.

1. Verify archived v7 and checkpoint fingerprints from the report. Unpack the v7 evaluation bundle to an isolated internal-disk directory $V7_ROOT. Build native/d4_minisim/build.sh there and keep $V7_ROOT/src first on PYTHONPATH. The 10-channel v7.1 checkout cannot load this 8-channel checkpoint.
2. Prepare $ENGINE_INPUT from EXP-015 local native engine and EXP-013/014/015 companions: d4_sim3d.{cpp,h}, d4_geom3d.hpp, exp015.hpp, native_walk.hpp, d4_exp013.hpp, d4_baal_generator.hpp. Keep original native paths unchanged.
3. Run python build_bridge.py "$V7_ROOT" "$ENGINE_INPUT" "$RUN/bridge" (checks hash and patches only a scratch copy). Arm A uses the unpatched v7 runner: python arm_a.py --root "$V7_ROOT" --checkpoint "$WEIGHTS" --out "$RUN".
4. Run python run_transfer.py --bridge "$RUN/bridge/libexp16.dylib" --checkpoint "$WEIGHTS" --pack13 "$DBA2" --pack12 "$DBA1" --group frozen --out "$RUN/frozen" --trace . For holdout use --group holdout --batch 40 --out "$RUN/holdout" . Both use 2,700 ticks (180 s), nav-only, same start/goal and policy base seed 2026. Local ONNX: python export_bench.py "$WEIGHTS" "$RUN/v7-local.onnx" ; pass --onnx "$RUN/v7-local.onnx" --onnx-sha256 "$ONNX_SHA256" . Do not mix backends within a paired comparison. Site does not receive the model.
5. Run python replay_audit.py "$MANIFEST" "$STITCHED_DIRECTORY" "$RUN/replay-audit.csv" . Reference planner is EXP-015's release executable with DBA1, DBA2 and 9000, writing reference-9000-private.csv. Different controller/radius, not an agent or physical fidelity baseline.
6. Run python make_synthetic_pack.py "$RUN/synthetic.dba" ; use --group smoke --batch 1 --ticks 900 --trace with the synthetic DBA2 into "$RUN/synthetic-fixture". Only wholly synthetic cases 2 and 3 (both seed 9000) may be published as playable traces. Use python aggregate.py "$RUN" "$RUN/public" to validate all paired layout, start, initial observations and export safe results.

The app runs simulated policy decisions only. XYZ ground truth, recorded images, camera pose, direct match numbers and fixed 3D boss transfer are not claimed by this record.

Optional diagnostics: python test_parity.py "$V7_ROOT/native/d4_minisim/libd4minisim.dylib" "$RUN/bridge/libexp16.dylib" "$V7_ROOT/cache.noindex/d4_minisim/eval_unseen_real.npz"; python open_loop_prefix.py "$RUN/bridge/libexp16.dylib" "$WEIGHTS" "$DBA2" "$DBA1". The held commands are policy outputs, not gameplay.
