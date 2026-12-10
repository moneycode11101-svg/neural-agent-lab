import ast
import hashlib
import json
import re
from pathlib import Path
from zipfile import ZipFile

ROOT2D = Path.home() / "dev/exp011-tiles2d/runs.noindex/tiles185-physics2d"
NPZ = "train_exp011_tiles185_physics2d.npz"


def array_from_zip(archive, key):
    data = archive.read(key + ".npy")
    if data[:8] != b"\x93NUMPY\x01\x00":
        raise ValueError("unsupported array version")
    offset = 10 + int.from_bytes(data[8:10], "little")
    meta = ast.literal_eval(data[10:offset].decode("ascii").strip())
    if meta["fortran_order"]:
        raise ValueError("unsupported array layout")
    return meta, data[offset:]


def payload(tile=None, folder=ROOT2D):
    npz = folder / NPZ
    smoke = json.loads((folder / "smoke.json").read_bytes())
    src = npz.read_bytes()
    from io import BytesIO
    with ZipFile(BytesIO(src)) as z:
        info, raw = array_from_zip(z, "meta_json")
        if not re.fullmatch(r"<U[0-9]+", info["descr"]) or info["shape"] != ():
            raise ValueError("unsupported metadata encoding")
        bank = json.loads(raw.decode("utf-32-le").rstrip("\x00"))
        rows = [dict(name=m["name"], start=m["start"], goal=m["goal"]) for m in bank]
        if tile is None:
            return dict(count=len(rows), tiles=rows, sha256=hashlib.sha256(src).hexdigest(),
                        totals=smoke["totals"], abi=smoke["native_abi"], tp=smoke["teleport_smoke"],
                        observation=smoke["observations"])
        index = next(i for i, m in enumerate(bank) if m["name"] == f"casc_tile_{tile}")
        info, data = array_from_zip(z, f"w_{index}")
        if info["descr"] != "|u1" or len(info["shape"]) != 2:
            raise ValueError("unsupported mask encoding")
        r, c = info["shape"]
        if not 0 < r * c == len(data) or set(data) - {0, 1}:
            raise ValueError("malformed mask")
        return dict(name=rows[index]["name"], rows=r, cols=c, mask=list(data),
                    start=rows[index]["start"], goal=rows[index]["goal"], result=smoke["tiles"][index])
