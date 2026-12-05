"""End-to-end verification tests for science.urban_history_corpus C++20 engine (ADR 0214)."""

from __future__ import annotations

import hashlib
import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import urban_history_corpus as uhc  # noqa: E402


def sha(s: str) -> str:
    return hashlib.sha256(s.encode("utf-8")).hexdigest()


def main() -> int:
    uhc.ensure_built(force=False)

    d_img = sha("civic-sculpture-scan-bytes")
    d_aud = sha("oral-history-recording-bytes")
    d_rdf = sha("@prefix crm: <http://www.cidoc-crm.org/cidoc-crm/> .")

    corpus = {
        "id": "civic-art-test",
        "title": "Civic Sculpture and Urban Commons",
        "default_metric": "wgs84_3d",
        "entities": [
            {"id": "guild", "kind": "collective", "label": "Artisans Guild"},
            {"id": "sculpture", "kind": "artwork", "label": "Bronze Fountain"},
            {"id": "square", "kind": "place", "label": "Market Square"},
            {"id": "gallery", "kind": "building", "label": "Upper Civic Gallery"},
        ],
        "conventions": [
            {"id": "crm7", "scheme": "CIDOC-CRM", "version": "7.1.3", "holding_digest": d_rdf, "description": "Standard coding"},
        ],
        "events": [
            {
                "id": "ev1",
                "title": "Installation on Market Square",
                "kind": "creation",
                "stamp": {"frame": "WGS84", "x": 144.9631, "y": -37.8136, "z": 0.0, "z_datum": "agl_m", "t_start": 1950.0, "t_end": 1950.2, "beta_imag": 0.2},
                "participants": [{"entity_id": "guild", "role": "creator"}, {"entity_id": "sculpture", "role": "artwork"}, {"entity_id": "square", "role": "site"}],
                "relations": [
                    {"id": "r1", "source_entity": "guild", "target_entity": "sculpture", "predicate": "creates", "colour": "art", "valence": 1, "weight": 1.0, "phase_rad": 0.4, "grade": "A", "standing": "established", "attributed_to": "city_register", "holding_digest": d_img, "convention_id": "crm7"},
                    {"id": "r2", "source_entity": "sculpture", "target_entity": "square", "predicate": "installed_at", "colour": "urban", "valence": 1, "weight": 1.0, "phase_rad": 0.3, "grade": "A", "standing": "established", "attributed_to": "city_register", "holding_digest": d_img, "convention_id": "crm7"},
                    {"id": "r3", "source_entity": "square", "target_entity": "guild", "predicate": "hosts", "colour": "civic", "valence": 1, "weight": 1.0, "phase_rad": 0.5, "grade": "B", "standing": "attested", "attributed_to": "press_1950", "holding_digest": d_aud, "convention_id": "crm7"},
                ],
                "states": [{"entity_id": "sculpture", "attribute": "location", "before_value": "foundry", "after_value": "square", "unit": "place", "grade": "A", "attributed_to": "city_register"}],
                "materials": [
                    {"holding_digest": d_img, "name": "fountain.png", "media_type": "image/png", "role": "photograph", "convention_id": "crm7"},
                    {"holding_digest": d_rdf, "name": "desc.ttl", "media_type": "text/turtle", "role": "rdf_description", "convention_id": "crm7"},
                ],
            },
            {
                "id": "ev2",
                "title": "Upper Gallery Conservation Exhibition",
                "kind": "transmission",
                "stamp": {"frame": "WGS84", "x": 144.9631, "y": -37.8136, "z": 6.0, "z_datum": "floor_level", "t_start": 1995.0, "t_end": 1995.5, "beta_imag": 1.0},
                "participants": [{"entity_id": "guild", "role": "steward"}, {"entity_id": "sculpture", "role": "artwork"}, {"entity_id": "square", "role": "site"}, {"entity_id": "gallery", "role": "site"}],
                "relations": [
                    {"id": "r4", "source_entity": "guild", "target_entity": "sculpture", "predicate": "transmits_skill_for", "colour": "art", "valence": 1, "weight": 1.0, "phase_rad": 0.5, "grade": "A", "standing": "established", "attributed_to": "conservator", "holding_digest": d_aud, "convention_id": "crm7"},
                    {"id": "r5", "source_entity": "sculpture", "target_entity": "square", "predicate": "installed_at", "colour": "urban", "valence": 1, "weight": 1.0, "phase_rad": 0.3, "grade": "A", "standing": "established", "attributed_to": "conservator", "holding_digest": d_img, "convention_id": "crm7"},
                    {"id": "r6", "source_entity": "square", "target_entity": "guild", "predicate": "hosts", "colour": "civic", "valence": 1, "weight": 1.0, "phase_rad": 0.5, "grade": "B", "standing": "attested", "attributed_to": "oral_1995", "holding_digest": d_aud, "convention_id": "crm7"},
                    {"id": "r7", "source_entity": "guild", "target_entity": "gallery", "predicate": "exhibits_at", "colour": "art", "valence": 1, "weight": 0.8, "phase_rad": 0.2, "grade": "B", "standing": "attested", "attributed_to": "catalog", "holding_digest": d_aud, "convention_id": "crm7"},
                ],
                "states": [],
                "materials": [
                    {"holding_digest": d_aud, "name": "oral_1995.wav", "media_type": "audio/wav", "role": "oral_testimony", "locator": "t=00:00..05:30", "convention_id": "crm7"},
                ],
            },
        ],
    }

    res = uhc.analyze_all(
        corpus,
        observed_digests={d_img: d_img, d_aud: d_aud, d_rdf: d_rdf},
        restrictions=[{
            "id": "res_fragile",
            "ground": "hazard",
            "trigger_condition": "uv_pigment_sensitivity",
            "restricted_object": "direct_flash_photography",
            "mandatory_residue": "high_resolution_open_digital_scans",
            "declared_by": "steward_board",
            "when": "2026-01-01",
        }],
        corrective_routes=[{
            "id": "cr1",
            "recipient_authority": "civic_archive_council",
            "contestable_scope": "all_descriptions",
            "accepts_new_evidence": True,
            "requires_reasoned_reply": True,
            "open": True,
        }],
        metric="wgs84_3d",
        c_eff=10.0,
        t_evol=1.5,
        beta_evol=0.4,
    )

    assert res["audit"]["verdict"]["status"] == "holds", res["audit"]
    axes = {a["name"]: a for a in res["audit"]["plural_preservation_profile"]["axes"]}
    assert len(axes) == 7
    assert axes["trace_integrity"]["value"] == 1.0
    assert axes["interpretive_continuity"]["value"] == 1.0
    assert axes["successor_forming_capacity"]["value"] > 0.0
    assert axes["governance_correctability"]["value"] == 1.0

    # Complex homology: 2 events, 3 lenses between guild-sculpture-square -> chi = 2, beta_2 = 1
    assert res["complex"]["vertices"] == 2
    assert res["complex"]["faces"] == 3
    assert res["complex"]["betti"][2] == 1

    # Metrics: same lat/lon, z = 6 floors = 19.2 m separation!
    assert abs(res["metrics"]["mean_distance"] - 19.2) < 1e-6, res["metrics"]
    assert res["metrics"]["causal_edges_count"] == 1

    # Dynamics: guild -> sculpture -> square -> guild is a PURE rotational cycle => eta_circ = 1.0 on triangle!
    assert res["dynamics"]["eta_circ"] > 0.85, res["dynamics"]
    assert res["dynamics"]["u1_triangles"] == 1
    assert abs(res["dynamics"]["u1_mean_abs_phase_rad"] - 1.25) < 1e-6, res["dynamics"]
    assert res["dynamics"]["complex_spacetime"]["survival_norm"] > 0.0
    assert math.isfinite(res["dynamics"]["complex_spacetime"]["commutator_norm"])

    # RDF export contains WKT 3D POINT Z and CIDOC-CRM E5_Event
    assert "POINT Z(144.963100 -37.813600 6.000000)" in res["rdf"]["turtle"]
    assert "crm:E5_Event" in res["rdf"]["turtle"]

    # BagIt RFC 8493 packaging
    bag = uhc.package_bagit(
        payload_text={"corpus.json": "{}", "rdf.ttl": res["rdf"]["turtle"]},
        info=[["Source-Organization", "Noetarium"]],
    )
    assert bag["valid"] is True and bag["complete"] is True
    assert "manifest-sha256.txt" in bag["tags"]

    print("ALL science.urban_history_corpus C++20 ENGINE CHECKS PASSED (audit, 7-axis profile, 2-complex, plurimetric 3D, Hodge curl, U(1) holonomy, complex spacetime U(t,beta), RDF, BagIt).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
