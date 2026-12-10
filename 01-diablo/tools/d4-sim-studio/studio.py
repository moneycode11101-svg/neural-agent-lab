import argparse
import ctypes
import json
import math
import os
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path

from d4ml.sim3d import Action, ActionKind, CALIBRATION_REAL_V1, Env
from d4ml.sim3d.casc import tile_scene, zone_scene
from d4ml.world_sim.casc_heightfield import (
    BAAL_ZONE_LAYOUTS, RAW_CELL_SIZE_WU, build_sim_heightfield_from_tile,
    load_heightfield_dataset, stitch_zone_heightfield,
)

ROOT = Path(__file__).resolve().parent
PRESET = "d4_sim3d_calibration_real_v1"


def encode(value, typ=None):
    if isinstance(value, ctypes.Structure):
        return {k: encode(getattr(value, k), t) for k, t in value._fields_}
    if isinstance(value, ctypes.Array):
        return [encode(x, value._type_) for x in value]
    return str(value) if typ is ctypes.c_uint64 else value


def uint(x, bits, decimal=False):
    if decimal and isinstance(x, str) and x.isascii() and x.isdigit():
        x = int(x)
    if type(x) is not int or not 0 <= x < 1 << bits:
        raise ValueError("invalid integer")
    return x


def unpack(data):
    if set(data) - {k for k, _ in Action._fields_}:
        raise ValueError("unknown Action field")
    dt = uint(data["dt_ns"], 64, True)
    kind = ActionKind(uint(data["kind"], 32))
    u, v = (data.get(k, 0.) for k in ("u", "v"))
    if not all(type(x) in (int, float) and math.isfinite(x) for x in (u, v)):
        raise ValueError("invalid coordinates")
    return Action(dt, kind, uint(data.get("observer_id", 0), 32), u, v,
                  uint(data.get("flags", 0), 32), uint(data.get("reserved", 0), 32))


def terrain(root, zone, tile):
    cache = root / "cache.noindex/d4_minisim"
    meta, tiles = load_heightfield_dataset(cache / "blizzard_heightfields_v1.npz",
                                          cache / "blizzard_heightfields_v1_manifest.json")
    if tile is None:
        scene = zone_scene(zone, tiles)
        z = stitch_zone_heightfield(zone, tiles)
        floor, walk = z["floor_y"], z["walkable"]
    else:
        t = tiles[tile]
        if not t.eligible:
            raise ValueError("ineligible tile")
        scene = tile_scene(t)
        floor, walk = t.floor_y_raw, t.walkable_raw
    g = build_sim_heightfield_from_tile(floor, walk, tile_cell_size=RAW_CELL_SIZE_WU,
                                        sim_cell_size=RAW_CELL_SIZE_WU)
    geometry = dict(name=scene.name, cols=scene.cols, rows=scene.rows, origin=g["origin"],
                    cell_size=g["cell_size"], heights=g["vertex_heights_f32"].ravel().tolist(),
                    walkable=g["walkable_u8"].ravel().tolist(), game_build=meta["game_build"],
                    overhang_policy=meta["height_extraction_model"]["overhang_policy"])
    measurement = json.loads((root / "analysis/d4_sim3d_calibration.json").read_bytes())
    verified = measurement["verified_environment"]
    if verified["casc_game_build"] != meta["game_build"]:
        raise ValueError("CASC calibration build mismatch")
    obs = [verified["casc_observers"][s] for s in ("exploration", "combat", "throne")]
    cross = measurement["path_a_vs_path_b_cross_check"]
    context = dict(camera_geometry=dict(camera_offset=obs[0]["camera_offset"],
                                        look_offsets=[o["look_at"] for o in obs],
                                        near_depth=.05, far_depth=500., reference_aspect=16/9),
                   measurement={k:cross[k] for k in ("recommended_nominal_map_scale",
                                                        "recommended_map_scale_uncertainty_band")})
    return scene, geometry, context


def frame(env, action):
    return dict(truth=encode(env.get_truth()), report=encode(env.get_last_report()),
                observation=encode(env.observe()), state_hash=str(env.state_hash()),
                action=None if action is None else encode(action))


class Session:
    def __init__(self, scene, calibration, seed):
        self.scene, self.calibration, self.seed = scene, calibration, seed
        self.env = Env(scene, calibration, seed)
        self.current = frame(self.env, None)
        self.save()

    def save(self):
        self.checkpoint = self.env.snapshot()
        self.base_hash = str(self.env.state_hash())
        self.base_action = self.current["action"]
        self.log = []

    def result(self, **extra):
        return dict(frame=self.current, count=len(self.log), snapshot_hash=self.base_hash, **extra)

    def step(self, data):
        act = unpack(data)
        self.env.step(act)
        self.current = frame(self.env, act)
        self.log.append((act, self.current["state_hash"]))
        return self.result()

    def restore(self):
        self.env.restore(self.checkpoint)
        self.current = frame(self.env, None if self.base_action is None else unpack(self.base_action))
        self.log.clear()

    def replay(self):
        trial = Env(self.scene, self.calibration, self.seed)
        trial.restore(self.checkpoint)
        if str(trial.state_hash()) != self.base_hash:
            raise RuntimeError("snapshot hash mismatch")
        hashes = []
        for i, (act, expected) in enumerate(self.log):
            trial.step(act)
            actual = str(trial.state_hash())
            if actual != expected:
                raise RuntimeError(f"replay mismatch at {i}: {actual} != {expected}")
            hashes.append(actual)
        self.env = trial
        a = self.log[-1][0] if self.log else None if self.base_action is None else unpack(self.base_action)
        self.current = frame(trial, a)
        return self.result(hashes=hashes)

    def reset(self):
        self.env.reset(self.seed)
        self.current = frame(self.env, None)
        self.save()


class Handler(BaseHTTPRequestHandler):
    def send(self, status, body, kind="application/json"):
        if kind == "application/json":
            body = json.dumps(body, allow_nan=False, separators=(",", ":")).encode()
        self.send_response(status)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.end_headers()
        self.wfile.write(body)

    def allowed(self):
        host = self.headers.get("Host")
        port = self.server.server_port
        return (host in (f"127.0.0.1:{port}", f"localhost:{port}") and
                self.headers.get("Origin") in (None, f"http://{host}") and
                self.headers.get("Sec-Fetch-Site") not in ("cross-site", "same-site"))

    def do_GET(self):
        if not self.allowed():
            return self.send(403, {"error": "local only"})
        if self.path == "/api/bootstrap":
            return self.send(200, dict(**self.server.boot, **self.server.session.result()))
        if self.path == "/api/frame":
            return self.send(200, self.server.session.result())
        files = {"/": ("index.html", "text/html; charset=utf-8"),
                 "/index.html": ("index.html", "text/html; charset=utf-8"),
                 "/studio.js": ("studio.js", "text/javascript; charset=utf-8")}
        if self.path in files:
            name, kind = files[self.path]
            return self.send(200, (ROOT / "ui" / name).read_bytes(), kind)
        self.send(404, {"error": "not found"})

    def do_POST(self):
        if not self.allowed():
            return self.send(403, {"error": "local only"})
        if self.path not in {"/api/" + s for s in ("step", "reset", "snapshot", "restore", "replay")}:
            return self.send(404, {"error": "not found"})
        if self.headers.get_content_type() != "application/json":
            return self.send(415, {"error": "JSON required"})
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if not 0 < length <= 2048:
                raise ValueError("invalid length")
            data = json.loads(self.rfile.read(length))
            if not isinstance(data, dict) or (self.path != "/api/step" and data):
                raise ValueError("invalid input")
            s = self.server.session
            if self.path == "/api/step":
                result = s.step(data)
            elif self.path == "/api/replay":
                result = s.replay()
            else:
                {"/api/reset": s.reset, "/api/snapshot": s.save, "/api/restore": s.restore}[self.path]()
                result = s.result()
        except (KeyError, ValueError, OverflowError) as ex:
            return self.send(400, {"error": str(ex)})
        except RuntimeError as ex:
            return self.send(409, {"error": str(ex)})
        self.send(200, result)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--data-root", type=Path, default=Path(os.environ.get("D4ML_DATA", Path.home()/"dev/d4ml-data")))
    p.add_argument("--port", type=int, default=48643)
    p.add_argument("--seed", type=int, default=7)
    select = p.add_mutually_exclusive_group()
    select.add_argument("--zone", choices=BAAL_ZONE_LAYOUTS, default="throneOfDestruction")
    select.add_argument("--tile")
    p.add_argument("--self-test", action="store_true")
    a = p.parse_args()
    if a.port in (48641, 48642) or not 0 <= a.port < 65536 or not 0 <= a.seed < 1 << 64:
        p.error("invalid port or seed")
    scene, geometry, context = terrain(a.data_root, a.zone, a.tile)
    cal = CALIBRATION_REAL_V1
    with HTTPServer(("127.0.0.1", 0 if a.self_test else a.port), Handler) as server:
        server.session = Session(scene, cal, a.seed)
        server.boot = dict(scene=geometry, calibration=encode(cal), calibration_preset=PRESET,
                           action_kinds={k.name:k.value for k in ActionKind}, **context)
        print(f"D4 Sim Studio v0.2.0 http://127.0.0.1:{server.server_port} {scene.name} {PRESET} "
              f"state_hash={server.session.current['state_hash']}", flush=True)
        if a.self_test:
            from studio_test import run
            run(server, scene, cal, a.seed)
        else:
            server.serve_forever()


if __name__ == "__main__":
    main()
