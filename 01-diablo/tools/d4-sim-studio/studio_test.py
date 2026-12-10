import ctypes
import json
import math
from threading import Thread
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from d4ml.sim3d import Action, ActionKind, Env, ExecState, Sensor


def abi_value(value, field=None):
    if field is ctypes.c_uint64:
        return str(value)
    if isinstance(value, ctypes.Structure):
        return {name: abi_value(getattr(value, name), typ) for name, typ in value._fields_}
    if isinstance(value, ctypes.Array):
        return [abi_value(item, value._type_) for item in value]
    return value


def project_frame(player, point, observer_id, calibration):
    def dot(a, b):
        return sum(x * y for x, y in zip(a, b))

    def unit(v):
        length = math.sqrt(dot(v, v))
        return tuple(x / length for x in v)

    look = (.25, .25, .5 if observer_id == 2 else -.20000000298023224)
    eye = tuple(p + d * calibration.zoom[observer_id] + (l if calibration.pose_convention else 0.)
                for p, l, d in zip(player, look, (9.5600004196167, 9.5600004196167, 14.5)))
    f = unit(tuple(p + l - e for p, l, e in zip(player, look, eye)))
    r = unit((f[1], -f[0], 0.))
    up = unit((r[1] * f[2], -r[0] * f[2], r[0] * f[1] - r[1] * f[0]))
    q = tuple(p - e for p, e in zip(point, eye))
    depth = dot(q, f)
    content_height = calibration.frame_height - calibration.title_bar_pixels
    aspect = calibration.width / content_height
    tan_y = math.tan(calibration.fov_radians / 2)
    if calibration.fov_convention:
        tan_y /= aspect if calibration.fov_convention == 1 else 16 / 9
    u = .5 + dot(q, r) / (2 * depth * tan_y * aspect)
    v = .5 - dot(q, up) / (2 * depth * tan_y)
    return u, (v * content_height + calibration.title_bar_pixels) / calibration.frame_height


def run(server, scene, calibration, seed):
    worker = Thread(target=server.serve_forever, daemon=True)
    worker.start()
    base = f"http://127.0.0.1:{server.server_port}"

    def http(path, data=None, extra=None):
        headers = dict(extra or {})
        if data is not None:
            headers["Content-Type"] = "application/json"
        request = Request(base + path, data=None if data is None else json.dumps(data).encode(),
                          headers=headers)
        with urlopen(request, timeout=30) as response:
            content = response.read()
            return json.loads(content) if response.headers.get_content_type() == "application/json" else content

    def must_fail(status, path, data=None, extra=None):
        try:
            http(path, data, extra)
        except HTTPError as exc:
            assert exc.code == status, (path, status, exc.code, exc.read())
        else:
            raise AssertionError((path, status))

    env = Env(scene, calibration, seed)
    trail = []
    observations = 0

    def compare(actual, action):
        nonlocal observations
        before = env.state_hash()
        obs = env.observe(Sensor.ALL)
        report = env.get_last_report()
        expected = {
            "state_hash": str(env.state_hash()),
            "truth": abi_value(env.get_truth()),
            "report": abi_value(report),
            "observation": abi_value(obs),
            "action": abi_value(action) if action is not None else None,
        }
        assert before == env.state_hash() == report.state_hash_fnv64
        assert int.from_bytes(env.snapshot()[-8:], "little") == before
        for field, value in expected.items():
            assert actual[field] == value, (field, expected["state_hash"], actual.get("state_hash"))
        observations += 1
        return actual

    def action(kind, dt=0, uv=(0., 0.), observer=0, flags=0):
        return Action(dt, kind, observer, *uv, flags, 0)

    def step(a):
        env.step(a)
        actual = compare(http("/api/step", abi_value(a))["frame"], a)
        trail.append((ActionKind(a.kind).name, actual["state_hash"]))
        return actual

    try:
        bootstrap = http("/api/bootstrap")
        assert bootstrap["calibration_preset"] == "d4_sim3d_calibration_real_v1"
        assert bootstrap["calibration"] == abi_value(calibration)
        terrain = bootstrap["scene"]
        assert (terrain["name"], terrain["cols"], terrain["rows"]) == (scene.name, scene.cols, scene.rows)
        assert len(terrain["heights"]) == (scene.cols + 1) * (scene.rows + 1)
        assert len(terrain["walkable"]) == scene.cols * scene.rows
        initial = compare(bootstrap["frame"], None)
        assert http("/api/frame")["frame"] == initial
        assert b"studio.js" in http("/")
        assert b"/api/bootstrap" in http("/studio.js")
        must_fail(404, "/bridge.cpp")
        must_fail(404, "/studio.py")
        must_fail(403, "/api/reset", {}, {"Origin": "https://example.invalid"})
        must_fail(400, "/api/step", {"kind": 4294967296, "dt_ns": "0", "u": 0., "v": 0.})
        assert http("/api/frame")["frame"] == initial

        title_dt = calibration.delay_max_ns
        if calibration.title_bar_pixels:
            title = step(action(ActionKind.LEFT_CLICK_FRAME, title_dt, (.5, 0.)))
            assert title["report"]["click_outcome"] == 0 and not title["truth"]["has_walk_target"]
        player = tuple(env.get_truth().player_xyz)
        walk_target = (player[0] + .7, player[1] - .7, player[2])
        walk_uv = project_frame(player, walk_target, env.get_truth().observer_id, calibration)
        clicked = step(action(ActionKind.LEFT_CLICK_FRAME, title_dt, walk_uv))
        assert clicked["report"]["click_outcome"] == 5 and clicked["truth"]["has_walk_target"], clicked["report"]
        assert math.dist(clicked["truth"]["walk_target"], walk_target[:2]) < .45
        stopped = step(action(ActionKind.MOVE_VELOCITY_XY, title_dt, flags=1))
        assert not stopped["truth"]["has_walk_target"]
        player = tuple(env.get_truth().player_xyz)
        tp_target = (player[0] - .83, player[1] + .83, player[2])
        tp_uv = project_frame(player, tp_target, env.get_truth().observer_id, calibration)
        casting_action = action(ActionKind.RIGHT_CLICK_TP_FRAME, title_dt, tp_uv)
        casting = step(casting_action)
        assert casting["truth"]["exec_state"] == ExecState.TP_CAST and casting["report"]["tp_outcome"] == 4294967295
        checkpoint = env.snapshot()
        assert compare(http("/api/snapshot", {})["frame"], casting_action) == casting

        timeline = [
            action(ActionKind.NONE, calibration.tp_cast_ns),
            action(ActionKind.NONE, calibration.tp_recovery_ns),
            action(ActionKind.SET_OBSERVER, calibration.delay_max_ns, observer=2),
            action(ActionKind.TOGGLE_MAP, calibration.delay_max_ns),
            action(ActionKind.MOVE_VELOCITY_XY, calibration.delay_max_ns + 100_000_000, (.5, -.5), flags=1),
            action(ActionKind.MOVE_VELOCITY_XY, calibration.delay_max_ns, flags=1),
            action(ActionKind.INTERACT_F, calibration.delay_max_ns),
            action(ActionKind.NONE, calibration.tp_cooldown_ns),
        ]
        rounds = [step(a) for a in timeline]
        landed = rounds[0]
        assert landed["report"]["tp_outcome"] == 2, landed["report"]
        assert math.dist(landed["truth"]["player_xyz"][:2], tp_target[:2]) < .55
        assert rounds[2]["observation"]["observer_id"] == 2
        assert rounds[3]["observation"]["map_open"] == (initial["observation"]["map_open"] ^ 1)
        assert math.hypot(rounds[4]["observation"]["odom_dx_map"], rounds[4]["observation"]["odom_dy_map"]) > 0
        terminal = env.snapshot()
        hashes = [frame["state_hash"] for frame in rounds]
        replay = http("/api/replay", {})
        assert replay["hashes"] == hashes
        assert replay["frame"] == rounds[-1]
        env.restore(checkpoint)
        assert compare(http("/api/restore", {})["frame"], casting_action) == casting
        assert [step(a) for a in timeline] == rounds
        differing = sum((a ^ b).bit_count() for a, b in zip(terminal, env.snapshot(), strict=True))
        assert differing == 0
        env.reset(seed=seed)
        assert compare(http("/api/reset", {})["frame"], None) == initial

        for index, (name, state_hash) in enumerate(trail, 1):
            print(f"{index:02} {name} state_hash={int(state_hash):016x}", flush=True)
        print(f"UV walk={walk_uv}, click_outcome={clicked['report']['click_outcome']}; "
              f"tp={tp_uv}, tp_outcome={landed['report']['tp_outcome']}", flush=True)
        print(f"PASS {scene.name} {scene.cols}x{scene.rows}: HTTP/direct steps={len(trail)}, "
              f"bit differences=0; ABI frames={observations}; replay steps={len(hashes)}; "
              f"snapshot bytes={len(terminal)}, differing bits={differing}; reset/origin/static checks", flush=True)
    finally:
        server.shutdown()
        worker.join()
