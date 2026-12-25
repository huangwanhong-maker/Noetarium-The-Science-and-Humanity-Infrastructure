"""Local HTTP server for Aesthesis: The Atelier of Form, Harmony, and Reflective Judgment (ADR 0283).

Serves static assets from applications/aesthesis/ and proxies JSON requests to the compiled native
C++20 aesthesis_engine binary via api/python/science/aesthesis.py.

Usage:
    python3 applications/aesthesis/serve.py [--port 9290] [--host 127.0.0.1] [--open]
"""

from __future__ import annotations

import argparse
import hashlib
import json
import mimetypes
import sys
import webbrowser
from datetime import datetime, timezone
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any

APP_DIR = Path(__file__).resolve().parent
REPO_ROOT = APP_DIR.parents[1]
sys.path.insert(0, str(REPO_ROOT / "api" / "python"))

from science.aesthesis import AesthesisEngine


class AesthesisHandler(BaseHTTPRequestHandler):
    engine: AesthesisEngine

    def log_message(self, format: str, *args: Any) -> None:
        return  # Keep terminal output quiet and clean during interactive/test runs

    def _send_json(self, payload: dict[str, Any], status: int = 200) -> None:
        raw = json.dumps(payload, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(raw)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(raw)

    def _send_file(self, path: Path) -> None:
        if not path.exists() or not path.is_file():
            self.send_error(HTTPStatus.NOT_FOUND, "Not found")
            return
        mime, _ = mimetypes.guess_type(str(path))
        if path.suffix == ".mjs" or path.suffix == ".js":
            mime = "application/javascript; charset=utf-8"
        elif path.suffix == ".css":
            mime = "text/css; charset=utf-8"
        elif path.suffix == ".html":
            mime = "text/html; charset=utf-8"
        elif not mime:
            mime = "application/octet-stream"
        raw = path.read_bytes()
        self.send_response(HTTPStatus.OK)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(len(raw)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(raw)

    def do_GET(self) -> None:
        route = self.path.split("?", 1)[0]
        if route == "/health":
            self._send_json({"ok": True, "service": "aesthesis", "adr": "0283"})
            return
        if route == "/" or route == "/index.html":
            self._send_file(APP_DIR / "index.html")
            return
        rel = route.lstrip("/")
        candidate = (APP_DIR / rel).resolve()
        if APP_DIR not in candidate.parents and candidate != APP_DIR:
            self.send_error(HTTPStatus.FORBIDDEN, "Forbidden")
            return
        self._send_file(candidate)

    def do_POST(self) -> None:
        route = self.path.split("?", 1)[0]
        length = int(self.headers.get("Content-Length", "0"))
        if length <= 0 or length > 2_000_000:
            self._send_json({"ok": False, "error": "Request body missing or too large"}, status=400)
            return
        try:
            body = json.loads(self.rfile.read(length).decode("utf-8"))
        except Exception as exc:
            self._send_json({"ok": False, "error": f"Invalid JSON: {exc}"}, status=400)
            return

        if route == "/api/ask":
            try:
                result = self.engine.ask(body)
                self._send_json({"ok": True, "result": result})
            except Exception as exc:
                self._send_json({"ok": False, "error": str(exc)}, status=400)
            return

        if route == "/api/seal":
            try:
                analysis = self.engine.aesthetics(body)
                record = {
                    "schema": "noetarium.aesthesis.alignment/1",
                    "sealed_utc": datetime.now(timezone.utc).isoformat(),
                    "provenance_note": "Reference AI profile is Grade C provisional; human judgment entries carry Grade A self-attestation.",
                    "input": body,
                    "analysis": analysis,
                }
                canonical = json.dumps(record, sort_keys=True, separators=(",", ":")).encode("utf-8")
                digest = hashlib.sha256(canonical).hexdigest()
                self._send_json({"ok": True, "sha256": digest, "record": record})
            except Exception as exc:
                self._send_json({"ok": False, "error": str(exc)}, status=400)
            return

        self._send_json({"ok": False, "error": f"Unknown endpoint: {route}"}, status=404)


def make_server(host: str = "127.0.0.1", port: int = 9290, rebuild: bool = False) -> tuple[ThreadingHTTPServer, AesthesisEngine]:
    engine = AesthesisEngine(rebuild=rebuild)

    class BoundHandler(AesthesisHandler):
        pass

    BoundHandler.engine = engine
    server = ThreadingHTTPServer((host, port), BoundHandler)
    return server, engine


def main() -> int:
    parser = argparse.ArgumentParser(description="Serve Aesthesis: The Atelier of Form, Harmony, and Reflective Judgment")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=9290)
    parser.add_argument("--rebuild", action="store_true", help="Force recompile of native C++20 engine")
    parser.add_argument("--open", action="store_true", help="Open the page in the default browser")
    args = parser.parse_args()

    server, engine = make_server(host=args.host, port=args.port, rebuild=args.rebuild)
    url = f"http://{args.host}:{args.port}/"
    print(f"Aesthesis Atelier running at {url} (C++20 engine ready, Ctrl-C to stop)")
    if args.open:
        webbrowser.open(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
        engine.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
