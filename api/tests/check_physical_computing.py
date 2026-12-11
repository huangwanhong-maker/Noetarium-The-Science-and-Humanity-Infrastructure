"""Checks of the physical-computing domain at the API's edge (api/cpp/science/physical_computing.hpp, its engines, and
api/python/science/physical_computing.py; ADR 0223), run by api/tests/run-tests.mjs. The engines are the API's own, built where a
C++ compiler is found: the ledger always, and the photonics family, the reference adapter, for a run.

An account worked by hand: a core of 10⁶ operations at 1 pJ in a millisecond, a controller of 0.1 W, idle power of 0.5 W at a
utilisation of a half (or a quarter), a PUE of 1.5. The ledger books 1.5 µJ at the core, 150 µJ at control and 750 µJ (2.25 mJ)
idle, and nothing else, every other stage missing; four runs averaged to halve an error multiply every per-run stage by four. The
keys name every parameter with its unit and direction; Landauer's floor is k_B T ln 2. A profile naming an unknown parameter, one
in the wrong unit, and one outside its admissible range are refused. A run of the interferometer mesh carries its account and its
comparison with the digital baseline, the whole the sum of its stages at both ends. One JSON object a line, as check_client.py
reports.

    python api/tests/check_physical_computing.py
"""

from __future__ import annotations

import json
import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import physical_computing as pc  # noqa: E402
from science.engines import EngineError, toolchain  # noqa: E402


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "physical computing: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


def close(a, b, rel=1e-12):
    return abs(a - b) <= rel * max(abs(a), abs(b))


if not toolchain():
    emit({"kind": "skip", "name": "physical computing: the engines (no C++ compiler here)"})
    sys.exit(0)

pc.build(["photonics"], log=lambda *_: None)

PROFILE = {"id": "hand", "title": "worked by hand", "parameters": {
    "core_energy_per_operation": {"value": 1e-12, "grade": "B", "source": "by hand"},
    "control_power": {"value": 0.1, "grade": "C", "source": "by hand"},
    "idle_power": {"value": 0.5, "grade": "C", "source": "by hand"},
    "utilisation": {"value": [0.25, 0.5], "grade": "C", "source": "by hand"},
    "pue": {"value": 1.5, "grade": "C", "source": "by hand"},
    "target_error": {"value": 0.05, "grade": "C", "source": "by hand"},
}}
WORK = {"operations": 1e6, "duration": 1e-3, "run_error": 0.1, "source": "by hand"}

a = pc.account(PROFILE, WORK)["account"]
by = {s["stage"]: s for s in a["stages"]}
assert_("the core is booked from the operations, times the PUE", close(by["core"]["energy"][0], 1.5e-6) and close(by["core"]["energy"][1], 1.5e-6), by["core"]["energy"])
assert_("the controller's power over the run, times the PUE", close(by["control"]["energy"][0], 1.5e-4), by["control"]["energy"])
assert_("idle power over the waiting time: (1 − u)/u of the run, exact at the two ends of u",
        close(by["idle"]["energy"][0], 7.5e-4) and close(by["idle"]["energy"][1], 2.25e-3), by["idle"]["energy"])
assert_("the whole is the sum of its stages at both ends", close(a["total"][0], 1.5e-6 + 1.5e-4 + 7.5e-4) and close(a["total"][1], 1.5e-6 + 1.5e-4 + 2.25e-3), a["total"])
assert_("every stage with nothing declared is missing, and booked as nought", set(a["missing"]) == {"encoding", "readout", "memory_io", "drive", "cooling", "consumables", "verification", "embodied"}
        and all(by[s]["energy"] == [0, 0] for s in a["missing"]), a["missing"])
assert_("the largest stage is idle, though not at every point of the figures", a["dominant"] == "idle", a["dominant"])
r = pc.account(PROFILE, WORK, rule="averaging")["account"]
assert_("four runs averaged to halve an error multiply every per-run stage by four", r["repetitions"] == [4, 4] and close(r["total"][0], 4 * a["total"][0]) and close(r["total"][1], 4 * a["total"][1]), (r["repetitions"], r["total"]))
un = pc.account(PROFILE, {"operations": 1e6, "duration": 1e-3}, rule="averaging")
assert_("repetitions are not booked where the run gives no error, and the reason is said", "repetitions_unbooked" in un and un["account"]["repetitions"] == [1, 1], un.get("repetitions_unbooked"))

keys = pc.keys()
assert_("the keys name every parameter with its unit, direction and stage", len(keys) == 38 and {k["key"] for k in keys} >= {"pue", "core_efficiency", "heat_leak", "lifetime"}
        and next(k for k in keys if k["key"] == "utilisation")["direction"] == -1, len(keys))
f = pc.floors(temperature=300)
assert_("Landauer's floor at 300 K", close(f["landauer"], 1.380649e-23 * 300 * math.log(2), 1e-9), f["landauer"])
for bad, why in [({"nothing_known": 1}, "unknown"), ({"pue": {"value": 1.2, "unit": "J"}}, "unit"), ({"pue": 0.5}, "range")]:
    try:
        pc.account({"id": "bad", "parameters": bad}, WORK)
        assert_(f"a profile with a parameter {why} is refused", False, bad)
    except EngineError as e:
        assert_(f"a profile with a parameter {why} is refused", True)

run = pc.run_account("photonics.mesh", {"modes": 8})
en = run["energy"]
stages = [s for s in en["account"]["stages"] if s["present"]]
assert_("a run of the mesh carries its account, the whole the sum of its stages",
        close(en["account"]["total"][0], sum(s["energy"][0] for s in stages), 1e-9) and close(en["account"]["total"][1], sum(s["energy"][1] for s in stages), 1e-9), en["account"]["total"])
c = en["comparison"]
assert_("and its comparison with the digital baseline, at the core alone and at the plug, with its standing",
        c["baseline"] == "digital.fp32-45nm" and "core_verdict" in c and c["verdict"] in ("superior", "inferior", "undecided", "tie") and c["standing"] in ("complete", "on what is declared"), c)
