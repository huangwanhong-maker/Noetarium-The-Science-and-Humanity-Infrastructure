"""End-to-end HTTP server and API check for applications/aesthesis/serve.py (ADR 0283)."""

from __future__ import annotations

import hashlib
import json
import sys
import threading
import urllib.request
from pathlib import Path

APP_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(APP_DIR))

from serve import make_server


def http_get(url: str) -> tuple[int, bytes]:
    with urllib.request.urlopen(url, timeout=10) as resp:
        return resp.status, resp.read()


def http_post_json(url: str, payload: dict) -> tuple[int, dict]:
    data = json.dumps(payload).encode("utf-8")
    req = urllib.request.Request(url, data=data, headers={"Content-Type": "application/json"}, method="POST")
    with urllib.request.urlopen(req, timeout=10) as resp:
        return resp.status, json.loads(resp.read().decode("utf-8"))


def main() -> int:
    server, engine = make_server(host="127.0.0.1", port=0, rebuild=False)
    port = server.server_address[1]
    base = f"http://127.0.0.1:{port}"
    th = threading.Thread(target=server.serve_forever, daemon=True)
    th.start()
    try:
        # 1. Health & static assets
        code, raw = http_get(f"{base}/health")
        assert code == 200 and json.loads(raw)["ok"] is True
        for asset in ["/", "/styles.css", "/app.js"]:
            code, raw = http_get(f"{base}{asset}")
            assert code == 200 and len(raw) > 500, f"asset {asset} failed"

        # 2. All 6 room endpoints via /api/ask
        ops = [
            {"op": "catalog"},
            {"op": "tonnetz", "word": "LRLRLRLRPL", "root_pc": 0, "mode": "major", "system": "meantone-1/4"},
            {"op": "roughness", "system": "sanfen-sunyi", "ref_hz": 261.6255653, "samples": 121},
            {"op": "rhythm", "cycles": [{"k": 7, "n": 12}, {"k": 4, "n": 9}]},
            {"op": "counterpoint", "cantus_firmus": [62, 65, 64, 62], "counterpoint": [69, 69, 67, 74]},
            {"op": "rosetta", "system_id": "H01", "src": 0, "dst": 3, "hub": 2},
            {"op": "values"},
        ]
        for payload in ops:
            code, resp = http_post_json(f"{base}/api/ask", payload)
            assert code == 200 and resp["ok"] is True, f"op {payload['op']} failed: {resp}"

        # 3. SHA-256 sealed aesthetic alignment session via /api/seal
        seal_req = {
            "works": [
                {"id": "W1", "title": "Bach", "registers": [0.95, 0.7, 0.9], "grade": "A", "human_endorsed": True},
                {"id": "W2", "title": "Coltrane", "registers": [0.85, 0.98, 0.8], "grade": "A", "human_endorsed": True},
                {"id": "W3", "title": "Draft", "registers": [0.6, 0.5, 0.5], "grade": "C", "human_endorsed": False},
            ],
            "judge_a": [[0, 1, 2], [-1, 0, 1], [-2, -1, 0]],
            "judge_b": [[0, -1, 2], [1, 0, 1], [-2, -1, 0]],
            "quotient_tower": {
                "q1": [0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5],
                "q2": [0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1],
                "q3": [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
            },
        }
        code, sealed = http_post_json(f"{base}/api/seal", seal_req)
        assert code == 200 and sealed["ok"] is True
        recomputed = hashlib.sha256(json.dumps(sealed["record"], sort_keys=True, separators=(",", ":")).encode("utf-8")).hexdigest()
        assert sealed["sha256"] == recomputed, "SHA-256 seal mismatch"
        assert sealed["record"]["analysis"]["alignment"]["orthogonal_inner_product_error"] < 1e-13

        print("ALL AESTHESIS SERVER, ENDPOINT & SHA-256 SEAL CHECKS PASSED.")
        return 0
    finally:
        server.shutdown()
        server.server_close()
        engine.close()


if __name__ == "__main__":
    raise SystemExit(main())
