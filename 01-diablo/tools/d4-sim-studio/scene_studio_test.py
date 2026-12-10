import hashlib
import http.client
import json
import os
import unittest
from pathlib import Path


PORT = int(os.environ.get("STUDIO_INSPECTOR_TEST_PORT", "48644"))


def get(path, headers=None, method="GET"):
    client = http.client.HTTPConnection("127.0.0.1", PORT, timeout=15)
    try:
        client.request(method, path, headers=headers or {})
        r = client.getresponse()
        return r.status, dict(r.getheaders()), r.read()
    finally:
        client.close()


class StudioTest(unittest.TestCase):
    def test_origin_and_routing(self):
        for page in ("/", "/physics", "/physics-exits", "/visual", "/2d"):
            code, headers, body = get(page)
            self.assertEqual(code, 200)
            self.assertIn("frame-ancestors 'none'", headers["Content-Security-Policy"])
            self.assertNotIn("Access-Control-Allow-Origin", headers)
        for headers in ({"Origin":"https://example.org"},
                        {"Sec-Fetch-Site":"cross-site"},
                        {"Sec-Fetch-Site":"same-site"},
                        {"Host":"example.org"}):
            self.assertEqual(get("/api/scene", headers)[0], 403)
        self.assertEqual(get("/api/scene", method="POST")[0], 405)
        self.assertEqual(get("/api/tiles/999999999999999")[0], 404)
        self.assertEqual(get("/api/tiles/../scene")[0], 404)
        self.assertEqual(get("/api/textures/../scene")[0], 404)

    def test_throne_terrain_and_route(self):
        code, headers, body = get("/api/scene")
        self.assertEqual(code, 200)
        self.assertEqual(headers["X-Scene-SHA256"], hashlib.sha256(body).hexdigest())
        scene = json.loads(body)
        self.assertEqual(scene["schema"], "exp011.throne.scene.v1")
        self.assertEqual(len(scene["scenes"]), 2)
        terrain = scene["terrain"]
        self.assertEqual(len(terrain["heights"]), (terrain["rows"]+1)*(terrain["cols"]+1))
        self.assertEqual(len(terrain["walkable"]), terrain["rows"]*terrain["cols"])
        self.assertTrue(any(m["kind"] == "triangles" for m in scene["collision"]))
        code, _, walk = get("/api/walk")
        self.assertEqual(code, 200)
        trace = json.loads(walk)
        self.assertEqual(trace["scene_sha"], headers["X-Scene-SHA256"])
        self.assertEqual(len(trace["positions"]), trace["counts"]["walk_commands"]+1)
        self.assertTrue(trace["reached"])
        self.assertEqual(trace["exit_activated"], 0)

    def test_tiles_physics_and_visual(self):
        _, _, body = get("/api/physics")
        physics = json.loads(body)
        self.assertEqual(len(physics["tiles"]), 185)
        self.assertEqual(physics["native_counts"], dict(load=185,spawn=185,reset=185,walk=185))
        self.assertEqual(sum(physics["tp_probe_counts"].values()), 185)
        _, _, body = get("/api/tiles")
        visual = json.loads(body)
        self.assertEqual(len(visual["tiles"]), 185)
        if "visual_summary" in visual:
            v = visual["visual_summary"]
            self.assertEqual(v["source_color_preview_tiles"]+v["estimated_only_tiles"],185)
        for path in ("/api/tiles/242072", "/api/physics/242072"):
            code, headers, body = get(path)
            self.assertEqual(code, 200)
            self.assertEqual(headers["X-Scene-SHA256"],hashlib.sha256(body).hexdigest())

    def test_exit_evidence(self):
        code, _, body = get("/api/physics-exits")
        self.assertEqual(code, 200)
        evidence = json.loads(body)
        self.assertEqual(len(evidence["tiles"]), 185)
        self.assertEqual(sum(evidence["tier_counts"].values()), 185)
        self.assertEqual(evidence["tier_counts"]["preserved_source"], 14)
        code, headers, body = get("/api/physics-exits/232342")
        self.assertEqual(code, 200)
        self.assertEqual(headers["X-Scene-SHA256"],hashlib.sha256(body).hexdigest())
        candidate = json.loads(body)["exits"][0]
        self.assertEqual(candidate["provenance"], "estimated")
        self.assertEqual(candidate["activation"], "unknown")
        self.assertEqual(candidate["runtime_transfer"], "unknown")

    def test_material_and_2d(self):
        code, _, pack = get("/api/materials")
        self.assertEqual(code, 200)
        materials = json.loads(pack)
        self.assertGreater(len(materials["segments"]),0)
        texture = next(iter(materials["textures"].values()))
        code, headers, png = get(texture["url"])
        self.assertEqual(code, 200)
        self.assertEqual(headers["Content-Type"],"image/png")
        self.assertTrue(png.startswith(b"\x89PNG\r\n\x1a\n"))
        _, _, board = get("/api/2d")
        flat = json.loads(board)
        self.assertEqual(flat["count"],185)
        self.assertEqual(flat["totals"],dict(load=185,reset=185,move=185))
        _, _, tile = get("/api/2d/738685")
        twod = json.loads(tile)
        self.assertEqual(len(twod["mask"]),twod["rows"]*twod["cols"])
        self.assertTrue(twod["result"]["move"])


if __name__ == "__main__":
    unittest.main()
