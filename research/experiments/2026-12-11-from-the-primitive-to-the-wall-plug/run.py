"""The study behind the technical note *Towards Simulators of Emerging Computing and Their Energy Profiling from an Integrative Dynamical Systems View* (docs/reports/2026-12-11-from-the-primitive-to-the-wall-plug).

    python3 research/experiments/2026-12-11-from-the-primitive-to-the-wall-plug/run.py

It asks the physical-computing engines, through ``science.physical_computing``, three things, and writes their answers to
``results/`` beside this file:

1. ``accounts.json``: every experiment of every built family run once at its defaults, its claims as the simulator judged
   them, and its eleven-stage account against its matched digital baseline (ADR 0223), with the account's utilisation curve
   and its tornado.
2. ``systems.json``: each example system of ``domains/physical-computing/systems/`` booked on its experiment's run, device by
   device (ADR 0224), beside the account of the same run on the system translated from the experiment's own profile; and
   the ambient temperature swept on the bench and on the incubator.
3. ``meta.json``: when and on what the study ran.

Nothing is computed here but what the engines answer; the paper's values.py reads these files. Engines that are stale are
rebuilt first by ``science.physical_computing.build``.
"""

from __future__ import annotations

import json
import platform
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import physical_computing as pc  # noqa: E402

RESULTS = HERE / "results"
UTILISATIONS = [0.001, 0.002, 0.005, 0.01, 0.02, 0.05, 0.1, 0.2, 0.3, 0.5, 0.7, 0.9, 1.0]
EXAMPLES = {"photonics.bench": "photonics.mesh", "quantum.dilution": "quantum.vqe", "chemical.incubator": "chemical.bz-reservoir"}
SWEEPS = {"photonics.bench": "photonics.mesh", "chemical.incubator": "chemical.bz-reservoir"}
AMBIENT = [round(278.15 + 2.5 * i, 2) for i in range(15)]  # 5 °C to 40 °C


def slim_stage(s: dict) -> dict:
    keep = ("stage", "boundary", "present", "energy", "mid", "floor", "floor_law", "floor_physical", "below_floor", "reason",
            "electrical", "reads")
    return {k: s.get(k) for k in keep}


def slim_account(a: dict) -> dict:
    keep = ("profile", "system", "title", "total", "total_mid", "inner", "exact", "mixed", "cells", "core", "overheads", "floor",
            "repetitions", "rule", "pue", "core_share", "overhead_factor", "dominant", "robustly_dominant", "declared_share",
            "missing", "faults", "device_faults")
    out = {k: a.get(k) for k in keep if k in a}
    out["stages"] = [slim_stage(s) for s in a.get("stages") or []]
    out["tornado"] = [{k: t.get(k) for k in ("key", "low", "high", "log_swing", "grade", "source", "value")}
                      for t in (a.get("tornado") or [])]
    out["grades"] = {}
    for p in a.get("parameters") or []:
        out["grades"][p.get("grade", "?")] = out["grades"].get(p.get("grade", "?"), 0) + 1
    if "devices" in a:
        out["devices"] = [{k: d.get(k) for k in ("id", "kind", "title", "preset", "zone", "fed_by", "role", "cools", "rejects_to",
                                                 "stage", "present", "energy", "waiting", "embodied", "losses", "total", "mid",
                                                 "heat")} for d in a["devices"]]
        out["zones"] = a.get("zones")
    return out


def slim_comparison(c: dict | None) -> dict | None:
    if not c:
        return None
    keep = ("baseline", "ratio", "verdict", "substrate_missing", "baseline_missing", "standing", "core_ratio", "core_verdict")
    out = {k: c.get(k) for k in keep}
    b = c.get("baseline_account") or {}
    out["baseline_total"] = b.get("total")
    out["baseline_core"] = b.get("core")
    out["baseline_dominant"] = b.get("dominant")
    return out


def accounts() -> list[dict]:
    rows = []
    fams = [f for f in pc.families() if pc.engine(f).program.exists()]
    for fam in fams:
        for e in pc.catalogue([fam]):
            t0 = time.time()
            r = pc.run_account(e["id"], utilisations=UTILISATIONS)
            seconds = time.time() - t0
            res = r.get("result") or {}
            en = r.get("energy") or {}
            rows.append({
                "experiment": e["id"], "family": fam, "substrate": e.get("substrate"), "title": e.get("title"),
                "task": e.get("task"), "profile": e.get("profile"), "baseline": e.get("baseline"),
                "sources": e.get("sources"), "seconds": round(seconds, 3),
                "summary": res.get("summary"),
                "values": res.get("values"),
                "claims": [{k: c.get(k) for k in ("id", "text", "source", "verdict", "detail")} for c in res.get("claims") or []],
                "limits": res.get("limits"),
                "workload": res.get("workload"),
                "account": slim_account(en.get("account") or {}),
                "comparison": slim_comparison(en.get("comparison")),
                "utilisation": en.get("utilisation"),
            })
            a = rows[-1]["account"]
            print(f"{e['id']:44s} {seconds:6.2f} s  {(rows[-1]['comparison'] or {}).get('verdict', '-'):10s} {a.get('dominant', '')}",
                  flush=True)
    return rows


def systems() -> dict:
    out = {"examples": {}, "sweeps": {}}
    for sid, exp in EXAMPLES.items():
        hw = pc.run_system(exp, system=sid, utilisations=UTILISATIONS)
        tr = pc.run_system(exp, utilisations=UTILISATIONS)
        prof = pc.run_account(exp, utilisations=UTILISATIONS)
        out["examples"][sid] = {
            "experiment": exp, "system": pc.system(sid),
            "hardware": {"account": slim_account(hw["energy"]["account"]), "comparison": slim_comparison(hw["energy"].get("comparison")),
                         "utilisation": hw["energy"].get("utilisation")},
            "translated": {"account": slim_account(tr["energy"]["account"]), "comparison": slim_comparison(tr["energy"].get("comparison"))},
            "profile": {"account": slim_account(prof["energy"]["account"]), "comparison": slim_comparison(prof["energy"].get("comparison"))},
            "workload": (hw.get("result") or {}).get("workload"),
        }
        print(f"system {sid:22s} on {exp:24s} total {hw['energy']['account']['total']}", flush=True)
    for sid, exp in SWEEPS.items():
        sw = pc.sweep(sid, "environment.ambient_temperature", AMBIENT, experiment=exp)
        # The sweep's points carry totals and stages but not the account's faults; each value is booked again alone, so
        # that a fault the account names at that ambient (a zone left below the room with nothing to cool it) is kept.
        faults = []
        for t in AMBIENT:
            s = pc.system(sid)
            s["environment"]["ambient_temperature"]["value"] = [t, t]
            a = pc.system_account(s, sw["workload"])["account"]
            faults.append({"value": t, "faults": a.get("faults") or [], "device_faults": a.get("device_faults") or []})
        out["sweeps"][sid] = {"experiment": exp, "variable": "environment.ambient_temperature", "values": AMBIENT, "answer": sw,
                              "faults": faults}
        print(f"sweep  {sid:22s} over {len(AMBIENT)} ambients", flush=True)
    return out


def meta(t0: float, n: int) -> dict:
    def git(*args: str) -> str:
        try:
            return subprocess.run(["git", "-c", "safe.directory=*", *args], cwd=ROOT, capture_output=True, text=True,
                                  timeout=30).stdout.strip()
        except Exception:  # noqa: BLE001
            return ""
    return {"ran": datetime.now(timezone.utc).isoformat(timespec="seconds"), "seconds": round(time.time() - t0, 1),
            "experiments": n, "commit": git("rev-parse", "HEAD"), "machine": platform.platform(),
            "python": platform.python_version(), "utilisations": UTILISATIONS, "ambient": AMBIENT,
            "devices": len(pc.devices()), "systems": sorted(pc.systems()), "kinds": [k.get("kind") for k in pc.kinds()],
            "kind_models": pc.kinds(), "keys": pc.keys(), "profiles": len(pc.profiles()),
            "device_grades": dict(__import__("collections").Counter(
                q.get("grade") for d in pc.devices().values() for q in (d.get("parameters") or {}).values()
                if isinstance(q, dict) and "grade" in q))}


def main() -> int:
    t0 = time.time()
    pc.build()
    RESULTS.mkdir(parents=True, exist_ok=True)
    rows = accounts()
    (RESULTS / "accounts.json").write_text(json.dumps(rows, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    sy = systems()
    (RESULTS / "systems.json").write_text(json.dumps(sy, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    (RESULTS / "meta.json").write_text(json.dumps(meta(t0, len(rows)), indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"written: {RESULTS} ({time.time() - t0:.0f} s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
