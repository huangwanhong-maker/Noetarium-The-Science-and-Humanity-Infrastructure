"""Local HTTP server for the Noetarium Multiscale Earth-Life Workbench (port 9300).

Serves the zero-CDN scholarly instrument UI and exposes JSON POST endpoints backed
directly by the compiled native C++20 engine (`build/biosphere-earth-lab/multiscale_engine`).
"""

from __future__ import annotations

import argparse
import hashlib
import json
import mimetypes
import sys
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

APP_DIR = Path(__file__).resolve().parent
REPO_ROOT = APP_DIR.parents[1]
sys.path.insert(0, str(REPO_ROOT / "api" / "python"))

from science import multiscale_life_earth as mle  # noqa: E402

STATIC_FILES = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/index.html": ("index.html", "text/html; charset=utf-8"),
    "/styles.css": ("styles.css", "text/css; charset=utf-8"),
    "/app.js": ("app.js", "application/javascript; charset=utf-8"),
}

API_OPS = {
    "/api/cell-lab": "cell-lab",
    "/api/microbe-lab": "microbe-lab",
    "/api/physiology-lab": "physiology-lab",
    "/api/air-sea-lab": "air-sea-lab",
    "/api/biosphere-earth": "biosphere-earth",
    "/api/planetary-climate": "planetary-climate",
    "/api/emergence-earth": "emergence-earth",
    "/api/demography-worlds": "demography-worlds",
    "/api/mechanics-precision": "mechanics-precision",
    "/api/earth-tissue-logic": "earth-tissue-logic",
}


class WorkbenchHandler(BaseHTTPRequestHandler):
    def log_message(self, fmt: str, *args: object) -> None:
        return  # quiet by default

    def _send_json(self, payload: dict, status: int = HTTPStatus.OK) -> None:
        body = json.dumps(payload, separators=(",", ":")).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self) -> None:
        path = self.path.split("?", 1)[0]
        if path == "/api/health":
            self._send_json({"ok": True, "service": "biosphere-earth-lab", "engine": str(mle.ENGINE_BIN)})
            return
        if path in STATIC_FILES:
            fname, ctype = STATIC_FILES[path]
            fpath = APP_DIR / fname
            if not fpath.exists():
                self.send_error(HTTPStatus.NOT_FOUND, "File not found")
                return
            data = fpath.read_bytes()
            self.send_response(HTTPStatus.OK)
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(data)
            return
        self.send_error(HTTPStatus.NOT_FOUND, "Not found")

    def do_POST(self) -> None:
        path = self.path.split("?", 1)[0]
        length = int(self.headers.get("Content-Length", "0"))
        raw = self.rfile.read(length) if length > 0 else b"{}"
        try:
            req = json.loads(raw.decode("utf-8") or "{}")
            if path == "/api/seal":
                canon = json.dumps(req, sort_keys=True, separators=(",", ":")).encode("utf-8")
                digest = hashlib.sha256(canon).hexdigest()
                self._send_json({"ok": True, "sha256": digest, "bytes": len(canon)})
                return
            if path in API_OPS:
                payload = {"op": API_OPS[path], **(req if isinstance(req, dict) else {})}
                res = mle.invoke(payload)
                self._send_json({"ok": True, "result": res})
                return
            self._send_json({"ok": False, "error": f"Unknown endpoint: {path}"}, HTTPStatus.NOT_FOUND)
        except Exception as exc:  # noqa: BLE001
            self._send_json({"ok": False, "error": str(exc)}, HTTPStatus.BAD_REQUEST)


def main() -> int:
    parser = argparse.ArgumentParser(description="Noetarium Multiscale Earth-Life Workbench server")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=9300)
    args = parser.parse_args()
    srv = ThreadingHTTPServer((args.host, args.port), WorkbenchHandler)
    print(f"Noetarium Multiscale Earth-Life Workbench listening on http://{args.host}:{args.port}", flush=True)
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        srv.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
