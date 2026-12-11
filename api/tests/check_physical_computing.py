"""Checks of the physical-computing domain at the API's edge (api/cpp/science/physical_computing.hpp, its engines, and
api/python/science/physical_computing.py; ADR 0223), run by api/tests/run-tests.mjs. The engines are the API's own, built where a
C++ compiler is found: the ledger always, and the photonics family, the reference adapter, for a run.

An account worked by hand: a core of 10⁶ operations at 1 pJ in a millisecond, a controller of 0.1 W, idle power of 0.5 W at a
utilisation of a half (or a quarter), a PUE of 1.5. The ledger books 1.5 µJ at the core, 150 µJ at control and 750 µJ (2.25 mJ)
idle, and nothing else, every other stage missing; four runs averaged to halve an error multiply every per-run stage by four. The
keys name every parameter with its unit and direction; Landauer's floor is k_B T ln 2. A profile naming an unknown parameter, one
in the wrong unit, and one outside its admissible range are refused. A run of the interferometer mesh carries its account and its
comparison with the digital baseline, the whole the sum of its stages at both ends.

Systems of devices (ADR 0224), worked by hand: the same core held at 4 K, its heat lifted to the room by a refrigerator at a tenth
of Carnot's efficiency, a controller behind a supply of 80% efficiency, the supply's no-load loss drawn while the system waits.
The ledger books 1.11 mJ of cooling, (T/4 − 1) × 1.5 µJ at each ambient T it is swept to, 187.5 µJ at control and the no-load
loss idle. A thermostat against the ambient beside a refrigerator rejecting to it reads the ambient both ways: the account says
it is an enclosure and names the ambient. Every profile, translated into a system, books what it books; so does a run of the mesh
on its translation, and a baseline given as a system. An unknown kind, a key a kind does not read, refrigerators rejecting into
one another and a device fed by no declared supply are refused. Every preset of the domain's catalogues is read by the engine,
and every example system books with no fault. One JSON object a line, as check_client.py reports.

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


# ---- systems of devices (ADR 0224) --------------------------------------------------------------------------------------

def q(v, unit, source="by hand"):
    return {"value": v, "unit": unit, "grade": "B", "source": source}


CRYO = {"format": "noetarium.hardware/1", "id": "hand.cryo", "title": "worked by hand",
        "environment": {"ambient_temperature": q(300, "K"), "pue": q(1.5, "1")},
        "operation": {"utilisation": q([0.25, 0.5], "1"), "target_error": q(0.05, "1")},
        "zones": [{"id": "cold", "title": "the cold stage", "temperature": q(4, "K")}],
        "devices": [
            {"id": "core", "kind": "core", "zone": "cold", "parameters": {"energy_per_operation": q(1e-12, "J/op")}},
            {"id": "fridge", "kind": "refrigerator", "cools": "cold", "rejects_to": "room", "parameters": {"carnot_fraction": q(0.1, "1")}},
            {"id": "psu", "kind": "supply", "parameters": {"efficiency": q(0.8, "1"), "standby_power": q(0.2, "W")}},
            {"id": "ctrl", "kind": "controller", "fed_by": "psu", "parameters": {"power": q(0.1, "W")}}]}

sa = pc.system_account(CRYO, WORK)["account"]
sb = {s["stage"]: s for s in sa["stages"]}
assert_("a system: the core at 4 K booked from its operations, times the PUE", close(sb["core"]["energy"][0], 1.5e-6) and close(sb["core"]["energy"][1], 1.5e-6), sb["core"]["energy"])
assert_("its heat lifted to the room at a tenth of Carnot: Q (300/4 − 1)/0.1, times the PUE",
        close(sb["cooling"]["energy"][0], 1e-6 * 74 / 0.1 * 1.5, 1e-9) and close(sb["cooling"]["energy"][1], 1e-6 * 74 / 0.1 * 1.5, 1e-9), sb["cooling"]["energy"])
assert_("and Carnot's work is the cooling's floor", close(sb["cooling"]["floor"][0], 1e-6 * 74 * 1.5, 1e-9), sb["cooling"]["floor"])
assert_("the controller with its supply's loss, 0.1 W × 1 ms / 0.8, times the PUE", close(sb["control"]["energy"][0], 1e-4 / 0.8 * 1.5, 1e-9), sb["control"]["energy"])
assert_("the supply's no-load loss over the waiting time, idle, exact at the ends of u",
        close(sb["idle"]["energy"][0], 0.2 * 1e-3 * 1.5, 1e-9) and close(sb["idle"]["energy"][1], 0.2 * 3e-3 * 1.5, 1e-9), sb["idle"]["energy"])
assert_("the system's account says it is exact and names its devices and zones", sa["exact"] is True and {d["id"] for d in sa["devices"]} == {"core", "fridge", "psu", "ctrl"}
        and {z["id"] for z in sa["zones"]} >= {"cold", "room"}, (sa["exact"], sa.get("mixed")))
assert_("the whole is the sum of its stages at both ends", close(sa["total"][0], sum(s["energy"][0] for s in sa["stages"]), 1e-9) and close(sa["total"][1], sum(s["energy"][1] for s in sa["stages"]), 1e-9), sa["total"])

sw = pc.sweep(CRYO, "environment.ambient_temperature", [280, 300, 320], workload=WORK)
ok = all(close(p["stages"]["cooling"], 1e-6 * (p["value"] / 4 - 1) / 0.1 * 1.5, 1e-9) for p in sw["points"])
assert_("the ambient swept: the cooling at each ambient T is Q (T/4 − 1)/0.1, times the PUE", ok and len(sw["points"]) == 3, [(p["value"], p["stages"]["cooling"]) for p in sw["points"]])

MIXED = json.loads(json.dumps(CRYO))
MIXED["id"] = "hand.mixed"
MIXED["environment"]["ambient_temperature"] = q([280, 320], "K")
MIXED["zones"].append({"id": "bench", "title": "a thermostatted bench", "temperature": q(310, "K")})
MIXED["devices"].append({"id": "thermostat", "kind": "heater", "zone": "bench", "always_on": True,
                         "parameters": {"conductance": q(0.5, "W/K"), "setpoint": q(310, "K"), "efficiency": q(1, "1")}})
ma = pc.system_account(MIXED, WORK, cells=1024)["account"]
assert_("a thermostat against the ambient beside a refrigerator rejecting to it: an enclosure, the ambient named",
        ma["exact"] is False and "environment.ambient_temperature" in ma["mixed"] and ma["inner"][0] >= ma["total"][0] * (1 - 1e-12) and ma["inner"][1] <= ma["total"][1] * (1 + 1e-12),
        (ma["exact"], ma.get("mixed"), ma["total"], ma.get("inner")))

def compare_accounts(A, B):
    diffs = []
    for k in ["total", "core", "overheads", "floor", "repetitions", "pue", "missing", "dominant"]:
        x, y = A.get(k), B.get(k)
        if isinstance(x, list) and isinstance(y, list) and all(isinstance(t, (int, float)) for t in x + y):
            if len(x) != len(y) or not all(close(u, v, 1e-9) or u == v for u, v in zip(x, y)):
                diffs.append((k, x, y))
        elif x != y:
            diffs.append((k, x, y))
    ya = {s["stage"]: s for s in B["stages"]}
    for s in A["stages"]:
        t = ya.get(s["stage"], {})
        if s["present"] != t.get("present") or not all(close(u, v, 1e-9) or u == v for u, v in zip(s["energy"], t.get("energy", [None, None]))):
            diffs.append((s["stage"], s["energy"], t.get("energy")))
    return diffs

# 64 bits read in 8 samples: 8 bits a reading, as the precision says (a reading of 64 bits would lie far below its k_B T / C floor)
W2 = {"operations": 1e6, "duration": 1e-3, "bits_in": 4096, "bits_out": 64, "memory_bits": 1e5, "samples_in": 64, "samples_out": 8,
      "erased_bits": 2048, "precision": 8, "delivered_power": 1e-3, "digital_operations": 1e8, "run_error": 0.05, "source": "by hand"}
bad = []
for pid, prof in pc.profiles().items():
    prof = {k: v for k, v in prof.items() if k not in ("family", "file")}
    tr = pc.translate(prof)
    for rule in ("none", "averaging"):
        d = compare_accounts(pc.account(prof, W2, rule=rule)["account"], pc.system_account(tr, W2, rule=rule)["account"])
        if d:
            bad.append((pid, rule, d[:3]))
assert_(f"every profile ({len(pc.profiles())}), translated into a system, books what it books, stage by stage, with repetitions or without", not bad, bad[:3])

rs = pc.run_system("photonics.mesh", {"modes": 8})
assert_("a run of the mesh on its profile's translation books what the profile books, and compares alike",
        not compare_accounts(en["account"], rs["energy"]["account"]) and rs["energy"]["comparison"]["verdict"] == c["verdict"]
        and rs["energy"]["comparison"]["ratio"] == c["ratio"], compare_accounts(en["account"], rs["energy"]["account"]))
base_sys = pc.translate("digital.fp32-45nm")
rb = pc.run_account("photonics.mesh", {"modes": 8}, baseline=base_sys)
assert_("a baseline given as a system compares as its profile does", rb["energy"]["comparison"]["ratio"] == c["ratio"] and rb["energy"]["comparison"]["baseline"] == c["baseline"],
        (rb["energy"]["comparison"].get("ratio"), c["ratio"]))

for name, broken, why in [
        ("an unknown kind", {"devices": [{"id": "x", "kind": "flux-capacitor", "parameters": {}}]}, "flux-capacitor"),
        ("a key its kind does not read", {"devices": [{"id": "x", "kind": "controller", "parameters": {"capacity": q(1, "W")}}]}, "capacity"),
        ("refrigerators rejecting into one another", {"zones": [{"id": "a", "temperature": q(4, "K")}, {"id": "b", "temperature": q(40, "K")}],
         "devices": [{"id": "f1", "kind": "refrigerator", "cools": "a", "rejects_to": "b", "parameters": {"carnot_fraction": q(0.1, "1")}},
                     {"id": "f2", "kind": "refrigerator", "cools": "b", "rejects_to": "a", "parameters": {"carnot_fraction": q(0.1, "1")}}]}, "cycle"),
        ("a device fed by no declared supply", {"devices": [{"id": "x", "kind": "controller", "fed_by": "nowhere", "parameters": {"power": q(1, "W")}}]}, "nowhere")]:
    try:
        pc.system_account({"format": "noetarium.hardware/1", "id": "bad", **broken}, WORK)
        assert_(f"a system with {name} is refused", False, broken)
    except EngineError as e:
        assert_(f"a system with {name} is refused, the refusal naming it", why in str(e), str(e))

kinds = {k["kind"]: k for k in pc.kinds()}
assert_("the kinds a system may use, each with its inputs, a converter's stage by its role",
        len(kinds) == 18 and kinds["converter"].get("stage_by_role") == {"input": "encoding", "output": "readout"} and any(i["key"] == "carnot_fraction" for i in kinds["refrigerator"]["inputs"]), sorted(kinds))

presets = pc.devices()
if presets:
    refused = []
    for pid, pre in presets.items():
        dev = {"id": "d", "preset": pid}
        if pre["kind"] == "refrigerator":
            sysj = {"format": "noetarium.hardware/1", "id": "probe", "zones": [{"id": "cold", "temperature": q(4, "K")}],
                    "devices": [{"id": "core", "kind": "core", "zone": "cold", "parameters": {"power": q(1e-3, "W")}}, {**dev, "cools": "cold"}]}
        elif pre["kind"] == "supply":
            sysj = {"format": "noetarium.hardware/1", "id": "probe", "devices": [dev, {"id": "c", "kind": "controller", "fed_by": "d", "parameters": {"power": q(1, "W")}}]}
        else:
            sysj = {"format": "noetarium.hardware/1", "id": "probe", "devices": [dev]}
        try:
            pc.system_account(pc.resolve(sysj), WORK)
        except (EngineError, ValueError) as e:
            refused.append((pid, str(e)[:200]))
    assert_(f"every preset of the domain's catalogues ({len(presets)}) is read by the engine", not refused, refused[:5])
for sid in pc.systems():
    try:
        acc = pc.system_account(pc.system(sid), W2)["account"]
        assert_(f"the example system {sid} books with no fault", not acc["faults"] and not any(d.get("fault") for d in acc["devices"]), (acc["faults"], [d.get("fault") for d in acc["devices"] if d.get("fault")]))
    except (EngineError, ValueError) as e:
        assert_(f"the example system {sid} books with no fault", False, str(e))
