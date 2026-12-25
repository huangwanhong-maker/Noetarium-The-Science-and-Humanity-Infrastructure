"""End-to-end HTTP verification test for applications/biosphere-earth-lab/serve.py."""

from __future__ import annotations

import json
import threading
import urllib.request
from http.server import ThreadingHTTPServer
from pathlib import Path
import sys

APP_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(APP_DIR))
import serve  # noqa: E402


def get_json(url: str) -> dict:
    with urllib.request.urlopen(url, timeout=15) as r:
        assert r.status == 200
        return json.loads(r.read().decode("utf-8"))


def post_json(url: str, body: dict) -> dict:
    req = urllib.request.Request(
        url,
        data=json.dumps(body).encode("utf-8"),
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    with urllib.request.urlopen(req, timeout=15) as r:
        assert r.status == 200
        return json.loads(r.read().decode("utf-8"))


def main() -> int:
    srv = ThreadingHTTPServer(("127.0.0.1", 0), serve.WorkbenchHandler)
    port = srv.server_address[1]
    t = threading.Thread(target=srv.serve_forever, daemon=True)
    t.start()
    base = f"http://127.0.0.1:{port}"
    try:
        h = get_json(f"{base}/api/health")
        assert h["ok"] is True

        for static_path in ("/", "/styles.css", "/app.js"):
            with urllib.request.urlopen(f"{base}{static_path}", timeout=10) as r:
                assert r.status == 200 and len(r.read()) > 100

        c = post_json(f"{base}/api/cell-lab", {"o2_cap": 6.0, "dhodh_activity": 0.1})
        assert c["ok"] and abs(c["result"]["metabolism_fba"]["atp_yield"] - 32.0) < 1e-6

        m = post_json(f"{base}/api/microbe-lab", {"dilution_D": 0.4})
        assert m["ok"] and m["result"]["luria_delbruck"]["fano_factor"] > 5.0

        p = post_json(f"{base}/api/physiology-lab", {"murray_gamma": 3.0})
        assert p["ok"] and p["result"]["vascular_tree"]["shear_stress_cv"] < 1e-10

        s = post_json(f"{base}/api/air-sea-lab", {"u10_m_s": 10.0})
        assert s["ok"] and s["result"]["waves_spectrum"]["Hs_jonswap_m"] > 1.0

        b = post_json(f"{base}/api/biosphere-earth", {"warming_dT_C": 2.0})
        assert b["ok"] and len(b["result"]["rosetta_life_earth"]) == 10

        pc = post_json(f"{base}/api/planetary-climate", {"mu_bjerknes": 0.72, "emission_PgC_yr": 10.0})
        assert pc["ok"] and pc["result"]["enso"]["supercritical"] is True and pc["result"]["moist_sounding"]["cape_J_kg"] > 1000.0

        em = post_json(f"{base}/api/emergence-earth", {"turing_Dv": 0.50, "ta_umol_kg": 2300.0, "mountain_elev_m": 5000.0})
        assert em["ok"] and em["result"]["turing"]["turing_unstable"] is True and em["result"]["turing"]["peak_count"] >= 6
        assert abs(em["result"]["sofar_and_isostasy"]["himalaya_root_m"] - 28000.0) < 1e-6

        dw = post_json(f"{base}/api/demography-worlds", {"gompertz_gamma": 0.09, "ir_optical_depth": 0.85})
        assert dw["ok"] and dw["result"]["kitagawa_migration"]["simpsons_paradox"] is True
        assert dw["result"]["planetary_interiors"]["moif"] < 0.35 and dw["result"]["planetary_atmospheres"]["T_sfc_K"] > 285.0

        mp = post_json(f"{base}/api/mechanics-precision", {"truss_load_kN": 10.0, "recycling_yield_r": 0.80})
        assert mp["ok"] and mp["result"]["structures_and_precision"]["clapeyron_residual_J"] < 1e-11
        assert mp["result"]["exergy_circularity"]["heat_pump_psi"] > 3.5 * mp["result"]["exergy_circularity"]["furnace_psi"]

        w7 = post_json(f"{base}/api/earth-tissue-logic", {"love_k2": 0.301, "plate_thickness_km": 125.0, "undercut_active": 1, "undermine_active": 0})
        assert w7["ok"] and w7["result"]["rotation"]["chandler_period_days"] > w7["result"]["rotation"]["euler_period_days"]
        assert abs(w7["result"]["histology"]["grad_outer_mmHg_um"]) < 1e-15
        assert sorted(int(x) for x in w7["result"]["logic"]["grounded_in"]) == [0, 2, 3]

        seal = post_json(f"{base}/api/seal", {"cell": c["result"]["metabolism_fba"]["atp_yield"]})
        assert seal["ok"] and len(seal["sha256"]) == 64

        print("BIOSPHERE_EARTH_LAB_SERVER_ALL_CHECKS_PASSED")
        return 0
    finally:
        srv.shutdown()
        srv.server_close()


if __name__ == "__main__":
    raise SystemExit(main())
