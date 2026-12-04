"""Checks of substructures and influence searched by any algorithm at the API's edge (api/cpp/science/substructure.hpp, its
engine, and api/python/science/substructure.py; kinesis/substructure composed with heuresis, kinesis's decision 0010), run by
api/tests/run-tests.mjs. The engine is the API's own, built where a C++ compiler is found.

A source x of independent normal draws drives a target y two steps later (y_t = x_{t−2} + 0.3 e_t); an independent record z drives
nothing. On a space small enough to enumerate (cells of 2 to 4 bins and ordinal patterns of 2 or 3 values, lags 1 to 3, no
transitions; 108 hypotheses at the finest alphabets), the exhaustive search finds lag 2, and each of heuresis's five algorithms
(random, genetic, NSGA-II, MAP-Elites, annealing), given 150 distinct assessments in a space that also holds every coarsening,
finds its best at lag 2 in each of eight seeds and reaches the exhaustive best in some seed. Every run has the same form whatever
its algorithm; the budget counts distinct assessments, a revisit being free; a seed repeats a run exactly; NSGA-II's
front is ordered by gain and complexity together; MAP-Elites fills more than one cell of its grid. The best hypothesis confirmed
on the rest of the record is influence; the same search from z is not detected, with the power to have seen 0.05 bits a step. The agglomerative path never raises the plug-in
information. An unknown algorithm and records of two lengths are refused. One JSON object a line, as check_client.py reports.

    python api/tests/check_substructure.py
"""

from __future__ import annotations

import json
import random
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import substructure  # noqa: E402
from science.engines import EngineError, toolchain  # noqa: E402


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "substructure: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


if not toolchain():
    emit({"kind": "skip", "name": "substructure: the engine (no C++ compiler here)"})
    sys.exit(0)

substructure.build(log=lambda *_: None)

rng = random.Random(20261204)
T = 900
x = [rng.gauss(0, 1) for _ in range(T)]
y = [0.0, 0.0] + [x[t - 2] + 0.3 * rng.gauss(0, 1) for t in range(2, T)]
z = [rng.gauss(0, 1) for _ in range(T)]
BOUNDS = {"families": ["cells", "ordinal"], "max_bins": 4, "max_order": 3, "transitions": False, "min_lag": 1, "max_lag": 3,
          "min_history": 1, "max_history": 1, "max_blocks": 4, "conditions": False}
drive = substructure.setting(x, y, discovery_end=600, bounds=BOUNDS)
none = substructure.setting(z, y, discovery_end=600, bounds=BOUNDS)

listed = substructure.algorithms()
assert_("six algorithms are offered, each naming what of heuresis it drives",
        [a["name"] for a in listed["algorithms"]] == list(substructure.ALGORITHMS) and all(a["heuresis"] for a in listed["algorithms"]),
        listed)

truth = substructure.hypothesis(substructure.structure("cells", order=3), substructure.structure("cells", order=3), lag=2)
a = substructure.assess(drive, truth)["assessment"]
assert_("the drive's own hypothesis is feasible and gains more than 0.3 bits a sample on the discovery part",
        a["feasible"] and a["gain"] > 0.3, a)

ex = substructure.search(drive, algorithm="exhaustive", evaluations=10000)
ex_best = ex["best"][0] if ex["best"] else None
assert_("the exhaustive search assesses the whole enumerable space (6 × 6 structures × 3 lags) and finds lag 2",
        ex["assessments"] == 108 and ex_best is not None and ex_best["hypothesis"]["lag"] == 2, [ex["assessments"], ex_best])

KEYS = {"algorithm", "ending", "calls", "assessments", "best", "front", "progress"}
SEEDS = range(1, 9)
for name in ("random", "genetic", "nsga2", "map_elites", "annealing"):
    runs = [substructure.search(drive, algorithm=name, evaluations=150, seed=k, population=16) for k in SEEDS]
    bests = [r["best"][0] if r["best"] else None for r in runs]
    assert_(f"{name}: in each of eight seeds, within 150 assessments, the best is at lag 2",
            all(b is not None and b["hypothesis"]["lag"] == 2 for b in bests), [b and b["hypothesis"]["text"] for b in bests])
    top = max((b["assessment"]["gain"] for b in bests if b), default=0)
    assert_(f"{name}: some seed reaches the exhaustive best", top >= 0.999 * ex_best["assessment"]["gain"],
            [top, ex_best["assessment"]["gain"]])
    assert_(f"{name}: every run has the same form; the budget counts distinct assessments, a revisit free",
            all(KEYS <= set(r) and r["calls"] >= r["assessments"] > 0 and r["assessments"] <= 150 + 16 and r["calls"] <= 150 * 20
                for r in runs), [(r["calls"], r["assessments"], r["ending"]) for r in runs])
    if name == "nsga2":
        f = sorted(runs[0]["front"], key=lambda e: e["assessment"]["complexity"])
        ordered = all(f[i]["assessment"]["gain"] < f[i + 1]["assessment"]["gain"] and
                      f[i]["assessment"]["complexity"] < f[i + 1]["assessment"]["complexity"] for i in range(len(f) - 1))
        assert_("nsga2: along its front more complexity always buys more gain", len(f) >= 1 and ordered,
                [(e["assessment"]["complexity"], e["assessment"]["gain"]) for e in f])
    if name == "map_elites":
        assert_("map_elites: more than one cell of its grid is filled, none beyond it",
                all(1 < r["cells_filled"] <= r["cells"] for r in runs), [(r.get("cells_filled"), r.get("cells")) for r in runs])

once = substructure.search(drive, algorithm="genetic", evaluations=120, seed=7, population=12, everything=True)
again = substructure.search(drive, algorithm="genetic", evaluations=120, seed=7, population=12, everything=True)
assert_("a seed repeats a run exactly", [e["hypothesis"]["text"] for e in once["assessed"]] == [e["hypothesis"]["text"] for e in again["assessed"]],
        [once["assessments"], again["assessments"]])

found = substructure.search(drive, algorithm="genetic", evaluations=150, seed=2, population=16, keep=1, confirm={"shifts": 99})
c = found["confirmations"][0] if found.get("confirmations") else None
assert_("the best of the drive, read once on the confirmation part, is influence, with its sentence and contributions",
        c is not None and c["verdict"] == "influence" and c["p_adjusted"] <= 0.05 and c["contributions"] and c["sentence"].startswith("Influence"),
        c)
nothing = substructure.search(none, algorithm="genetic", evaluations=150, seed=2, population=16, keep=1, confirm={"shifts": 99})
cn = nothing["confirmations"][0] if nothing.get("confirmations") else None
assert_("the best a search finds from an independent source, confirmed, is not detected, the test powered against 0.05 bits a step",
        (cn is None and not nothing["best"]) or (cn is not None and cn["verdict"] == "not detected" and cn["power"] >= 0.8),
        [nothing["best"][:1], cn and cn["sentence"]])

fine = substructure.hypothesis(substructure.structure("cells", order=4), substructure.structure("cells", order=3), lag=2)
path = substructure.agglomerate(drive, fine)["path"]
assert_("the agglomerative path from four cells to two never raises the plug-in information",
        len(path) == 3 and all(path[i]["in_sample"] >= path[i + 1]["in_sample"] - 1e-12 for i in range(len(path) - 1)),
        [(p["count"], p["in_sample"]) for p in path])

try:
    substructure.ask("substructure.search", setting=drive, algorithm={"name": "tabu"})
    refused = False
except EngineError as e:
    refused = "no algorithm tabu" in str(e)
assert_("an algorithm not offered is refused, naming those that are", refused)
try:
    substructure.assess(substructure.setting(x, y[:-1], discovery_end=600), truth)
    refused = False
except EngineError as e:
    refused = "one length" in str(e)
assert_("records of two lengths are refused", refused)
