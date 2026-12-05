"""End-to-end integration tests for Chronotope Studio (HTTP server, SQLite/vault store, C++20 engine, tampering, RDF, BagIt)."""

from __future__ import annotations

import base64
import io
import json
import sys
import tempfile
import threading
import urllib.request
import zipfile
from http.server import ThreadingHTTPServer
from pathlib import Path

APP_DIR = Path(__file__).resolve().parents[1]
ROOT = APP_DIR.parents[1]
sys.path.insert(0, str(APP_DIR))
sys.path.insert(0, str(ROOT / "api" / "python"))

from serve import make_handler  # noqa: E402
from store import ProjectStore  # noqa: E402


def req_json(base: str, path: str, body: dict | None = None, method: str | None = None) -> dict:
    data = json.dumps(body).encode("utf-8") if body is not None else None
    req = urllib.request.Request(
        base + path,
        data=data,
        method=method or ("POST" if data is not None else "GET"),
        headers={"Content-Type": "application/json"},
    )
    with urllib.request.urlopen(req) as resp:
        return json.loads(resp.read().decode("utf-8"))


def req_bytes(base: str, path: str) -> bytes:
    with urllib.request.urlopen(base + path) as resp:
        return resp.read()


def main() -> int:
    with tempfile.TemporaryDirectory(prefix="chronotope_test_") as td:
        store = ProjectStore(Path(td))
        server = ThreadingHTTPServer(("127.0.0.1", 0), make_handler(store))
        port = server.server_address[1]
        base = f"http://127.0.0.1:{port}"
        th = threading.Thread(target=server.serve_forever, daemon=True)
        th.start()
        try:
            # 1. Static UI loads cleanly
            html = req_bytes(base, "/").decode("utf-8")
            assert "Chronotope Studio" in html and "gis-canvas" in html and "spacetime-canvas" in html

            # 2. Create real Melbourne starter corpus via POST /api/projects
            proj = req_json(base, "/api/projects", {"starter": "melbourne-hoddle-heritage"})
            slug = proj["slug"]
            assert proj["sites"] > 0

            # 3. Upload multimodal holdings (PNG-stub, WAV, MP4-stub, Turtle RDF)
            h_vid = req_json(base, f"/api/projects/{slug}/holdings", {
                "name": "street_performance.mp4",
                "media_type": "video/mp4",
                "content_base64": base64.b64encode(b"ISO-MP4-TEST-VIDEO-STREAM").decode("ascii"),
            })
            h_rdf = req_json(base, f"/api/projects/{slug}/holdings", {
                "name": "art_encounter.ttl",
                "media_type": "text/turtle",
                "content_text": "@prefix crm: <http://www.cidoc-crm.org/cidoc-crm/> .\n",
            })
            assert len(h_vid["digest"]) == 64 and len(h_rdf["digest"]) == 64
            assert req_bytes(base, f"/api/projects/{slug}/holdings/{h_vid['digest']}") == b"ISO-MP4-TEST-VIDEO-STREAM"

            # 4. Add a new artwork entity and an event with explicit 3D height z (floor_level) & complex beta
            req_json(base, f"/api/projects/{slug}/entities", {"id": "art_mural_01", "kind": "artwork", "label": "Laneway Ceramic Mural"})
            req_json(base, f"/api/projects/{slug}/events", {
                "id": "ev_art_encounter_2025",
                "title": "Public Encounter with Laneway Mural (Level 4 Gallery)",
                "kind": "encounter",
                "stamp": {"frame": "WGS84", "x": 144.9631, "y": -37.8136, "z": 4.0, "z_datum": "floor_level", "t_start": 2025.2, "t_end": 2025.3, "beta_imag": 0.85},
                "participants": [{"entity_id": "city_melbourne_civic", "role": "subject"}, {"entity_id": "art_mural_01", "role": "artwork"}],
                "relations": [{
                    "id": "rel_subj_art",
                    "source_entity": "city_melbourne_civic",
                    "target_entity": "art_mural_01",
                    "predicate": "encounters",
                    "colour": "art",
                    "valence": 1,
                    "weight": 1.2,
                    "phase_rad": 0.42,
                    "grade": "B",
                    "standing": "attested",
                    "attributed_to": "Civic Arts Archive",
                    "holding_digest": h_vid["digest"],
                    "convention_id": "cidoc-crm-geosparql",
                }],
                "states": [{"entity_id": "art_mural_01", "attribute": "accessibility", "before_value": "closed", "after_value": "open_gallery", "unit": "class", "grade": "B", "attributed_to": "Civic Arts Archive"}],
                "materials": [
                    {"holding_digest": h_vid["digest"], "name": h_vid["name"], "media_type": "video/mp4", "role": "primary_recording", "locator": "t=00:00..00:15", "convention_id": "cidoc-crm-geosparql"},
                    {"holding_digest": h_rdf["digest"], "name": h_rdf["name"], "media_type": "text/turtle", "role": "rdf_description", "convention_id": "cidoc-crm-geosparql"},
                ],
            })

            # 5. Live C++20 full analysis (audit, journal seal, 7-axis profile, 2-complex, plurimetric 3D, Hodge + complex spacetime)
            an = req_json(base, f"/api/projects/{slug}/analyze", {"metric": "wgs84_3d", "vertical_weight": 1.0, "c_eff": 500.0, "t_evol": 1.2, "beta_evol": 0.5})
            assert an["audit"]["verdict"]["status"] == "holds", an["audit"]
            assert an["audit"]["journal"]["verdict"]["status"] == "holds", an["audit"]["journal"]
            assert len(an["audit"]["plural_preservation_profile"]["axes"]) == 7
            assert an["complex"]["vertices"] >= 15 and an["complex"]["faces"] >= 10
            assert an["dynamics"]["eta_circ"] > 0.0
            assert an["dynamics"]["complex_spacetime"]["survival_norm"] > 0.0

            # 6. Export CIDOC-CRM / GeoSPARQL 3D RDF & BagIt RFC 8493 zip
            ttl = req_bytes(base, f"/api/projects/{slug}/export/rdf?format=turtle").decode("utf-8")
            assert "POINT Z(144.963100 -37.813600 4.000000)" in ttl and "crm:E5_Event" in ttl
            bag_zip = req_bytes(base, f"/api/projects/{slug}/export/bagit")
            with zipfile.ZipFile(io.BytesIO(bag_zip)) as zf:
                names = set(zf.namelist())
                assert f"{slug}-bag/bagit.txt" in names
                assert f"{slug}-bag/manifest-sha256.txt" in names
                assert f"{slug}-bag/tagmanifest-sha256.txt" in names
                assert f"{slug}-bag/data/corpus.ttl" in names

            # 7. Adversarial tampering test: alter a holding on disk and verify archeion catches it immediately!
            tampered_path = store.project_dir(slug) / "holdings" / h_vid["digest"]
            tampered_path.write_bytes(b"TAMPERED-VIDEO-BYTES")
            an_bad = req_json(base, f"/api/projects/{slug}/analyze", {"metric": "wgs84_3d"})
            assert an_bad["audit"]["verdict"]["status"] == "fails"
            assert any(f["code"] == "altered_holding" for f in an_bad["audit"]["faults"])

            # 8. Also test NYC FiDi & Freetown starter projects compile & audit cleanly
            p_nyc = req_json(base, "/api/projects", {"starter": "nyc-fidi-cultural-landmarks"})
            an_nyc = req_json(base, f"/api/projects/{p_nyc['slug']}/analyze", {"metric": "manhattan_3d"})
            assert an_nyc["audit"]["verdict"]["status"] == "holds" and an_nyc["complex"]["vertices"] >= 15

            p_ft = req_json(base, "/api/projects", {"starter": "freetown-coastal-resilience"})
            an_ft = req_json(base, f"/api/projects/{p_ft['slug']}/analyze", {"metric": "complex_spacetime"})
            assert an_ft["audit"]["verdict"]["status"] == "holds" and an_ft["complex"]["vertices"] >= 6

            print("ALL CHRONOTOPE STUDIO END-TO-END INTEGRATION TESTS PASSED (UI, Melbourne/NYC/Freetown starters, multimodal vault, 3D z-height, C++20 dynamics, journal seal, RDF, BagIt, tampering detection).")
            return 0
        finally:
            server.shutdown()
            server.server_close()


if __name__ == "__main__":
    raise SystemExit(main())
