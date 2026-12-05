"""HTTP server for Chronotope Studio — GIS-Integrated Urban Generative-Relational History Material Database (ADR 0214).

Usage:
    python3 applications/chronotope-studio/serve.py [--host 127.0.0.1] [--port 9160] [--store DIR]
"""

from __future__ import annotations

import argparse
import base64
import json
import mimetypes
import sys
import urllib.parse
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any

APP_DIR = Path(__file__).resolve().parent
ROOT = APP_DIR.parents[1]
sys.path.insert(0, str(APP_DIR))
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import urban_history_corpus as uhc  # noqa: E402
from starters import STARTERS  # noqa: E402
from store import ProjectStore  # noqa: E402


def make_handler(store: ProjectStore):
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, fmt: str, *args: Any) -> None:
            pass

        def _send_bytes(self, data: bytes, content_type: str, status: int = 200, extra_headers: dict[str, str] | None = None) -> None:
            self.send_response(status)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            if extra_headers:
                for k, v in extra_headers.items():
                    self.send_header(k, v)
            self.end_headers()
            self.wfile.write(data)

        def _send_json(self, obj: Any, status: int = 200) -> None:
            self._send_bytes(json.dumps(obj, ensure_ascii=False).encode("utf-8"), "application/json; charset=utf-8", status)

        def _read_json(self) -> dict[str, Any]:
            n = int(self.headers.get("Content-Length", "0"))
            raw = self.rfile.read(n) if n > 0 else b"{}"
            return json.loads(raw.decode("utf-8"))

        def do_GET(self) -> None:
            parsed = urllib.parse.urlparse(self.path)
            path = parsed.path
            qs = urllib.parse.parse_qs(parsed.query)
            try:
                if path == "/" or path == "/index.html":
                    return self._send_bytes((APP_DIR / "index.html").read_bytes(), "text/html; charset=utf-8")
                if path in ("/styles.css", "/app.js"):
                    fpath = APP_DIR / path.lstrip("/")
                    ct = "text/css; charset=utf-8" if path.endswith(".css") else "application/javascript; charset=utf-8"
                    return self._send_bytes(fpath.read_bytes(), ct)
                if path == "/api/starters":
                    return self._send_json(
                        [{"id": k, "title": v[0], "description": v[1]} for k, v in STARTERS.items()]
                    )
                if path == "/api/projects":
                    return self._send_json({"projects": store.list_projects()})

                parts = [p for p in path.split("/") if p]
                # /api/projects/<slug>/corpus
                if len(parts) == 4 and parts[:2] == ["api", "projects"] and parts[3] == "corpus":
                    return self._send_json(store.load_project_bundle(parts[2]))
                # /api/projects/<slug>/holdings/<sha256>
                if len(parts) == 5 and parts[:2] == ["api", "projects"] and parts[3] == "holdings":
                    raw, media, name = store.read_holding_bytes(parts[2], parts[4])
                    return self._send_bytes(raw, media, 200, {"Content-Disposition": f'inline; filename="{name}"'})
                # /api/projects/<slug>/export/rdf
                if len(parts) == 5 and parts[:2] == ["api", "projects"] and parts[3:] == ["export", "rdf"]:
                    bundle = store.load_project_bundle(parts[2])
                    rdf = uhc.export_rdf(bundle["corpus"])
                    fmt = (qs.get("format") or ["turtle"])[0]
                    if fmt == "jsonld":
                        return self._send_bytes(
                            json.dumps(rdf["jsonld"], indent=2, ensure_ascii=False).encode("utf-8"),
                            "application/ld+json; charset=utf-8",
                            200,
                            {"Content-Disposition": f'attachment; filename="{parts[2]}.jsonld"'},
                        )
                    return self._send_bytes(
                        rdf["turtle"].encode("utf-8"),
                        "text/turtle; charset=utf-8",
                        200,
                        {"Content-Disposition": f'attachment; filename="{parts[2]}.ttl"'},
                    )
                # /api/projects/<slug>/export/bagit
                if len(parts) == 5 and parts[:2] == ["api", "projects"] and parts[3:] == ["export", "bagit"]:
                    bundle = store.load_project_bundle(parts[2])
                    rdf = uhc.export_rdf(bundle["corpus"])
                    payload_text = {
                        "corpus.json": json.dumps(bundle["corpus"], indent=2, ensure_ascii=False),
                        "corpus.ttl": rdf["turtle"],
                    }
                    payload_files = {}
                    pdir = store.project_dir(parts[2])
                    jpath = pdir / "journal.jsonl"
                    if jpath.exists():
                        payload_files["journal.jsonl"] = str(jpath)
                    for h in bundle["holdings"]:
                        hp = pdir / "holdings" / h["digest"]
                        if hp.exists():
                            payload_files[f"holdings/{h['digest']}_{h['name']}"] = str(hp)
                    bag = uhc.package_bagit(
                        payload_text=payload_text,
                        payload_files=payload_files,
                        info=[["Source-Organization", "Noetarium Chronotope Studio"], ["External-Identifier", parts[2]]],
                    )
                    zbytes = store.build_bagit_zip(parts[2], bag["tags"], rdf["turtle"])
                    return self._send_bytes(
                        zbytes,
                        "application/zip",
                        200,
                        {"Content-Disposition": f'attachment; filename="{parts[2]}-bagit.zip"'},
                    )
                return self._send_json({"error": f"not found: {path}"}, HTTPStatus.NOT_FOUND)
            except FileNotFoundError as exc:
                return self._send_json({"error": str(exc)}, HTTPStatus.NOT_FOUND)
            except Exception as exc:
                return self._send_json({"error": str(exc)}, HTTPStatus.BAD_REQUEST)

        def do_POST(self) -> None:
            parsed = urllib.parse.urlparse(self.path)
            parts = [p for p in parsed.path.split("/") if p]
            try:
                body = self._read_json()
                # POST /api/projects
                if parts == ["api", "projects"]:
                    starter_id = str(body.get("starter", "")).strip()
                    title = str(body.get("title", "")).strip()
                    desc = str(body.get("description", "")).strip()
                    metric = str(body.get("default_metric", "wgs84_3d")).strip()
                    if starter_id and starter_id in STARTERS:
                        st_title, st_desc, fn = STARTERS[starter_id]
                        proj = store.create_project(title or st_title, body.get("slug"), desc or st_desc, metric)
                        extra = fn(store, proj["slug"])
                        return self._send_json({**proj, **extra}, HTTPStatus.CREATED)
                    proj = store.create_project(title or "New Urban History Project", body.get("slug"), desc, metric)
                    return self._send_json(proj, HTTPStatus.CREATED)

                if len(parts) == 4 and parts[:2] == ["api", "projects"]:
                    slug, action = parts[2], parts[3]
                    if action == "entities":
                        return self._send_json(store.upsert_entity(slug, body), HTTPStatus.CREATED)
                    if action == "conventions":
                        return self._send_json(store.upsert_convention(slug, body), HTTPStatus.CREATED)
                    if action == "events":
                        return self._send_json(store.upsert_event(slug, body), HTTPStatus.CREATED)
                    if action == "restrictions":
                        return self._send_json(store.upsert_restriction(slug, body), HTTPStatus.CREATED)
                    if action == "holdings":
                        name = str(body.get("name", "holding.bin"))
                        media = str(body.get("media_type", ""))
                        if "content_base64" in body:
                            raw = base64.b64decode(body["content_base64"])
                        else:
                            raw = str(body.get("content_text", "")).encode("utf-8")
                        return self._send_json(
                            store.add_holding(slug, name, raw, media, str(body.get("custodian", "steward")), str(body.get("convention_id", "cidoc-crm-geosparql"))),
                            HTTPStatus.CREATED,
                        )
                    if action == "custody":
                        return self._send_json(
                            store.add_custody_transfer(
                                slug,
                                str(body["digest"]),
                                str(body["from"]),
                                str(body["to"]),
                                str(body.get("note", "")),
                            ),
                            HTTPStatus.CREATED,
                        )
                    if action == "analyze":
                        bundle = store.load_project_bundle(slug)
                        result = uhc.analyze_all(
                            bundle["corpus"],
                            observed_digests=bundle["observed_digests"],
                            custody_chains=bundle["custody_chains"],
                            restrictions=bundle["restrictions"],
                            corrective_routes=bundle["corrective_routes"],
                            journal=bundle["journal"],
                            journal_head=bundle["journal_head"],
                            metric=str(body.get("metric", bundle["corpus"]["default_metric"])),
                            vertical_weight=float(body.get("vertical_weight", 1.0)),
                            c_eff=float(body.get("c_eff", 500.0)),
                            t_evol=float(body.get("t_evol", 1.2)),
                            beta_evol=float(body.get("beta_evol", 0.5)),
                            min_standing=str(body.get("min_standing", "proposed")),
                        )
                        return self._send_json(result)
                return self._send_json({"error": f"not found: {parsed.path}"}, HTTPStatus.NOT_FOUND)
            except FileNotFoundError as exc:
                return self._send_json({"error": str(exc)}, HTTPStatus.NOT_FOUND)
            except Exception as exc:
                return self._send_json({"error": str(exc)}, HTTPStatus.BAD_REQUEST)

        def do_DELETE(self) -> None:
            parts = [p for p in urllib.parse.urlparse(self.path).path.split("/") if p]
            try:
                if len(parts) == 3 and parts[:2] == ["api", "projects"]:
                    store.delete_project(parts[2])
                    return self._send_json({"deleted": parts[2]})
                return self._send_json({"error": "not found"}, HTTPStatus.NOT_FOUND)
            except FileNotFoundError as exc:
                return self._send_json({"error": str(exc)}, HTTPStatus.NOT_FOUND)

    return Handler


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="Chronotope Studio HTTP Server")
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=9160)
    ap.add_argument("--store", default=None)
    args = ap.parse_args(argv)
    uhc.ensure_built()
    store = ProjectStore(Path(args.store) if args.store else None)
    # Seed default starter project on first boot if store is empty
    if not store.list_projects():
        proj = store.create_project("Melbourne Hoddle Grid Heritage & Civic Corpus", "melbourne-hoddle-heritage", "Starter real urban heritage corpus.", "wgs84_3d")
        STARTERS["melbourne-hoddle-heritage"][2](store, proj["slug"])
    server = ThreadingHTTPServer((args.host, args.port), make_handler(store))
    print(f"Chronotope Studio serving at http://{args.host}:{args.port}/ (store: {store.base_dir})", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
