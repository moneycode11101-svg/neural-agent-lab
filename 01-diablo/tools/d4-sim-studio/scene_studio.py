import argparse
import hashlib
import json
import re
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from scene_grid2d import payload as grid2d

ROOT = Path(__file__).resolve().parent
MATERIAL_ROOT = Path.home() / "dev/exp011-throne-visual/cache.noindex"
ROUTE = Path.home() / "dev/exp011-throne-zone-review/final.native-walk.json"
PHYSICS_EXITS = Path.home() / "dev/exp011-tiles-185/runs.noindex/tiles185-physics-exits"
PHYSICS = Path.home() / "dev/exp011-tiles-185/runs.noindex/tiles185-physics"
TILES = Path.home() / "dev/exp011-tiles-185/runs.noindex/tiles185"
DEFAULT = Path.home() / "dev/exp011-throne-export/out/throne.scene.json"


class SceneHandler(BaseHTTPRequestHandler):
    def reply(self, code, body, mime, digest=None):
        self.send_response(code)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("X-Frame-Options", "DENY")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header("Content-Security-Policy", "default-src 'none'; script-src 'self'; style-src 'self'; connect-src 'self'; img-src 'self' data:; frame-ancestors 'none'; base-uri 'none'; form-action 'none'")
        if digest:
            self.send_header("X-Scene-SHA256", digest)
        self.end_headers()
        self.wfile.write(body)

    def error(self, status, message):
        self.reply(status, json.dumps({"error":message}).encode(), "application/json")

    def allowed(self):
        addr = self.headers.get("Host")
        port = self.server.server_port
        valid_host = addr in (f"127.0.0.1:{port}", f"localhost:{port}")
        valid_origin = self.headers.get("Origin") in (None, f"http://{addr}")
        site = self.headers.get("Sec-Fetch-Site")
        if not (valid_host and valid_origin and site not in ("cross-site", "same-site")):
            self.log_message("refused local policy: host_ok=%s origin_ok=%s site=%s", valid_host, valid_origin, site if site in ("same-origin","cross-site","same-site","none") else "other")
            return False
        return True

    def visual_provenance(self, folder):
        for path in (self.server.materials/"tiles185-visual-supplement/tiles185-visual-provenance.json",
                     self.server.materials/"tiles185-visual-provenance.json"):
            try:
                book = json.loads(path.read_bytes())
                if hashlib.sha256((folder/"index.json").read_bytes()).hexdigest() == book["scene_index_sha256"]:
                    return book
            except (OSError, TypeError, KeyError, ValueError):
                pass
        return None

    def do_GET(self):
        if not self.allowed():
            return self.error(403, "local only")
        flat = re.fullmatch(r"/api/2d(?:/([0-9]+))?", self.path)
        if flat:
            try:
                body = json.dumps(grid2d(flat[1]), allow_nan=False, separators=(",",":")).encode()
            except (OSError, ValueError, RuntimeError, KeyError, StopIteration):
                return self.error(404, "actual 2D bank unavailable")
            return self.reply(200, body, "application/json")
        if self.path in ("/api/materials", "/api/materials-tiles"):
            tile_pack = self.server.materials / "tiles-probe-material-overlay.json"
            path = tile_pack if self.path == "/api/materials-tiles" and tile_pack.is_file() else self.server.materials / "material-overlay.json"
            mime = "application/json"
        elif re.fullmatch(r"/api/textures/[0-9]+[a-z0-9_-]{0,64}\.(png|webp|jpe?g)", self.path):
            filename = self.path.rsplit("/",1)[-1]
            path = self.server.materials / "textures" / filename
            mime = {".png":"image/png", ".webp":"image/webp", ".jpg":"image/jpeg", ".jpeg":"image/jpeg"}[path.suffix]
        else:
            path = None
        if path is not None:
            if path.is_symlink() or not path.resolve().is_relative_to(self.server.materials.resolve()):
                return self.error(403, "local only")
            try:
                body = path.read_bytes()
            except OSError:
                return self.error(404, "material unavailable")
            return self.reply(200, body, mime)
        if self.path == "/api/walk":
            try:
                trace = json.loads(self.server.route.read_bytes())
                result = {k:trace[k] for k in ("scene_sha","native_sha","positions","counts","reached","teleport_commands","reset_count","exit_activated","policy")}
                if not isinstance(result["positions"], list) or not result["positions"]:
                    raise ValueError("no positions")
                body = json.dumps(result, allow_nan=False, separators=(",",":")).encode()
            except (FileNotFoundError, OSError, KeyError, ValueError, TypeError):
                return self.error(404, "native trace unavailable")
            return self.reply(200, body, "application/json")
        catalog = re.fullmatch(r"/api/(tiles|physics|physics-exits)(?:/([0-9]+))?", self.path)
        if catalog:
            physics = catalog[1] != "tiles"
            folder = self.server.physics_exits if catalog[1] == "physics-exits" else self.server.physics if physics else self.server.tiles
            complete = (folder/"index.json").is_file()
            try:
                index = json.loads((folder/("index.json" if complete else "partial.json")).read_bytes())
                records = {str(r["id"]): r for r in index["tiles"] if type(r.get("id")) is int
                           and r.get("path") == f"scenes/{r['id']}.scene.json"}
            except FileNotFoundError:
                records = {}
            except (OSError, ValueError, TypeError, KeyError):
                return self.error(503, "tile index unavailable")
            if catalog[2] is None:
                rows = [dict(id=r["id"], name=r.get("name"), category=r.get("category"),
                             sha256=r.get("sha256"), native_walk=r.get("native", {}).get("walk"),
                             visual=r.get("coverage", {}).get("source_visual_segments", 0))
                        for r in records.values()]
                if physics:
                    for row in rows:
                        item = records[str(row["id"])]
                        row["probe"] = {k:item["native"].get(k) for k in ("spawn_xyz","after_walk_xyz","walk_ticks","walk_distance","tp_probe")}
                        row["exit"] = item.get("exit")
                        row["exit_candidate_tier"] = item.get("exit_candidate_tier")
                stats = {k:index.get(k) for k in ("native_counts","tp_probe_counts","exit_provenance_counts","tier_counts")} if physics and records else {}
                if not physics:
                    try:
                        provenance = self.visual_provenance(folder)
                        if not provenance:
                            raise ValueError("index mismatch")
                        by_id = {v["id"]:v for v in provenance["tiles"]}
                        for row in rows:
                            v = by_id.get(row["id"])
                            if v and row["sha256"] == v["sha256"]:
                                row["visual_status"] = v["status"]
                                row["visual_label"] = provenance["labels"][v["status"]]
                        stats = {"visual_summary":provenance["summary"]}
                    except (OSError, TypeError, KeyError, ValueError):
                        pass
                return self.reply(200, json.dumps(dict(complete=complete, tiles=rows, **stats)).encode(), "application/json")
            if catalog[2] not in records:
                return self.error(404, "unknown tile")
            record = records[catalog[2]]
            source = folder / record["path"]
            if source.resolve().parent != (folder/"scenes").resolve() or source.is_symlink():
                return self.error(403, "local only")
            expected = record["sha256"]
            if not physics:
                book = self.visual_provenance(folder)
                supplement = next((v for v in book["tiles"] if str(v["id"]) == catalog[2] and v.get("sha256") == expected), None) if book else None
                relative = f"scenes/{catalog[2]}.scene.json"
                if supplement and supplement.get("supplement_scene") == relative:
                    base = self.server.materials/"tiles185-visual-supplement"
                    candidate = base / relative
                    if candidate.is_file() and not candidate.is_symlink() and candidate.resolve().is_relative_to(base.resolve()):
                        source, expected = candidate, supplement["supplement_sha256"]
        elif self.path == "/api/scene":
            source = self.server.scene
            expected = None
        else:
            source = None
        if source is not None:
            try:
                data = source.read_bytes()
                if not data:
                    return self.error(503, "scene pending")
            except FileNotFoundError:
                return self.error(503, "scene pending")
            except OSError:
                return self.error(503, "scene unavailable")
            digest = hashlib.sha256(data).hexdigest()
            if expected and expected != digest:
                return self.error(409, "tile index digest mismatch")
            return self.reply(200, data, "application/json", digest)
        files = {"/":("scene.html","text/html"),"/2d":("grid2d.html","text/html"),"/grid2d.css":("grid2d.css","text/css"),"/grid2d.js":("grid2d.js","text/javascript"),"/physics":("scene.html","text/html"),"/physics-exits":("scene.html","text/html"),"/visual":("scene.html","text/html"),"/scene.css":("scene.css","text/css"),
                 "/scene.js":("scene.js","text/javascript"),"/scene-mesh.js":("scene-mesh.js","text/javascript")}
        if self.path not in files:
            return self.error(404, "not found")
        name, mime = files[self.path]
        self.reply(200, (ROOT/"ui"/name).read_bytes(), mime+"; charset=utf-8")

    def do_POST(self):
        self.error(405 if self.allowed() else 403, "read only")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--scene", type=Path, default=DEFAULT)
    parser.add_argument("--port", type=int, default=48644)
    args = parser.parse_args()
    if args.port in (48641, 48642, 48643) or not 0 <= args.port <= 65535:
        parser.error("choose an unused Studio inspector port")
    with ThreadingHTTPServer(("127.0.0.1", args.port), SceneHandler) as server:
        server.scene = args.scene
        server.tiles = TILES
        server.physics = PHYSICS
        server.physics_exits = PHYSICS_EXITS
        server.route = ROUTE
        server.materials = MATERIAL_ROOT
        print(f"Studio / Scene Inspector  http://127.0.0.1:{server.server_port}  {args.scene}",flush=True)
        server.serve_forever()


if __name__ == "__main__":
    main()
