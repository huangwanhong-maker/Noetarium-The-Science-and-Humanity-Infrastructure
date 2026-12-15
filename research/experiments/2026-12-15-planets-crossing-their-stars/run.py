"""The trial: every star searched, its signals tested, and the answer held to the archive's; then planets put into real light.

    python3 targets.py --fetch     the light curves, into the data library's cache (about 1 MB a star)
    python3 run.py                 everything (two to three hours on eight threads shared with others)
    python3 run.py first|second|third|long|complete|summary     one part

Writes results/first.json, second.json, third.json, long.json, complete.json and summary.json. Stars already in a file are not
searched again, unless the program has changed since: the file keeps the digest of what it was built from.

The three trials are the exception. Each was run once, with the method as it then stood, and its file is kept as it came. The first
showed a fault in how a swinging star's dips were judged, and so did the second; the third is the program as it is now, on stars not
seen before and, as the class `faults`, on the three that had shown the faults. To search a trial's stars with the program as it is
now, move its file away.
"""

from __future__ import annotations

import json
import math
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(ROOT / "api" / "python")]

from science.engines import Engine  # noqa: E402

CURVES = ROOT / "data" / "cache" / "products" / "light-curves"
TARGETS = json.loads((HERE / "targets.json").read_text(encoding="utf-8"))
THREADS = 8
LAST = TARGETS["range_days"][1]
ENGINE = Engine("experiments/transits", source=HERE / "transits.cpp")


def curve(kic: int) -> str:
    return str(CURVES / f"kic-{kic:09d}.lc")


def held(name: str) -> dict:
    path = HERE / "results" / name
    old = json.loads(path.read_text(encoding="utf-8")) if path.is_file() else {}
    return old if old.get("digest") == ENGINE.digest() else {"digest": ENGINE.digest()}


def keep(name: str, value: dict) -> None:
    (HERE / "results").mkdir(exist_ok=True)
    (HERE / "results" / name).write_text(json.dumps(value, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")


def ask(op: str, kic: int, **request) -> dict:
    t0 = time.time()
    r = ENGINE.ask(op, timeout=7200, path=curve(kic), threads=THREADS, **request)
    r["seconds"] = round(time.time() - t0, 1)
    return r


def relation(signal: dict, known: dict, span: float) -> str | None:
    """How a signal's period stands to a known object's: the same, or a small ratio of it, so nearly that over the record the two
    part by less than half of the longer duration (or an hour)."""
    slack = max(0.5 * max(signal["duration"], (known["duration_h"] or 0) / 24), 1 / 24)
    for m in range(1, 7):
        for n in range(1, 7):
            if math.gcd(m, n) == 1 and abs(signal["period"] - known["period"] * m / n) / signal["period"] * span <= slack:
                return "same" if m == n else f"{m}/{n}"
    return None


def look(file: str, groups: dict) -> None:
    out = held(file)
    stars = out.setdefault("stars", {})
    for name, group in groups.items():
        for s in group:
            key = str(s["kic"])
            if key in stars:
                continue
            if not Path(curve(s["kic"])).is_file():
                print(f"{key}: no light curve held", flush=True)
                continue
            r = ask("search", s["kic"], last=LAST, nulls=10, folds=True)
            for signal in r["signals"]:
                hits = [(k["name"], relation(signal, k, r["span_days"])) for k in s["objects"]]
                signal["known"] = next(([n, how] for n, how in hits if how), None)
            stars[key] = {"class": name, **r}
            keep(file, out)
            print(f"{name:8s} {key:>9s} {r['seconds']:6.1f} s  threshold {r['threshold']:.2f}  " + "; ".join(f"{q['period']:.4f} d S* {q['strength']:.1f} {q['disposition']}" + (f" = {q['known'][0]} {q['known'][1]}" if q["known"] else "") for q in r["signals"]), flush=True)


FAULTS = (2711114, 5450814, 7287391)
TRIALS = {"first": TARGETS["classes"], "second": TARGETS["second"], "third": TARGETS["third"]}


def once(name: str, groups: dict) -> None:
    path = HERE / "results" / f"{name}.json"
    if path.is_file() and json.loads(path.read_text(encoding="utf-8"))["digest"] != ENGINE.digest():
        print(f"results/{name}.json is the {name} trial as it was run, with an earlier program; move it away to search its stars again", flush=True)
        return
    look(path.name, groups)


def first() -> None:
    once("first", {name: group["stars"] for name, group in TRIALS["first"].items()})


def second() -> None:
    once("second", {name: group["stars"] for name, group in TRIALS["second"].items()})


def third() -> None:
    shown = [s for trial in ("first", "second") for s in TRIALS[trial]["pairs"]["stars"] if s["kic"] in FAULTS]
    once("third", {**{name: group["stars"] for name, group in TRIALS["third"].items()}, "faults": shown})


def long() -> None:
    """The development stars whose planets lie farther out, to the ends of their records."""
    out = held("long.json")
    for kic, last in ((11904151, 60), (9002278, 300), (8311864, 400)):
        if str(kic) not in out:
            out[str(kic)] = ask("search", kic, last=last, nulls=10, folds=True)
            keep("long.json", out)
            print(kic, out[str(kic)]["seconds"], [(round(q["period"], 4), round(q["strength"], 1), q["disposition"]) for q in out[str(kic)]["signals"]], flush=True)


PERIODS = [0.5, 1.5, 5, 15, 50]
RADII = [0.5, 0.7, 1.0, 1.4, 2.0, 2.8, 4.0]


def complete() -> None:
    """Planets put into Kepler-10's own light, its two known ones kept out of the way."""
    out = held("complete.json")
    if "11904151" not in out:
        cells = [[a, b, c, d] for a, b in zip(PERIODS, PERIODS[1:]) for c, d in zip(RADII, RADII[1:])]
        out["11904151"] = ask("complete", 11904151, last=LAST, nulls=10, cells=cells, each=50, blind=24)
        keep("complete.json", out)
        r = out["11904151"]
        print(r["seconds"], "s; blind and near agree on", sum(b["near"] == b["blind"] for b in r["blind"]), "of", len(r["blind"]), flush=True)


def count(stars: dict, name: str, group: list, out: dict) -> dict:
    c = {"stars": 0, "objects": 0, "found": 0, "found_at_a_ratio": 0, "passed": 0, "refused": 0, "undecided": 0, "stars_with_other_passes": 0}
    for s in group:
        r = stars.get(str(s["kic"]))
        if not r:
            continue
        c["stars"] += 1
        for k in s["objects"]:
            if not TARGETS["range_days"][0] <= k["period"] <= LAST:
                continue
            c["objects"] += 1
            mine = [q for q in r["signals"] if q["known"] and q["known"][0] == k["name"]]
            same = [q for q in mine if q["known"][1] == "same"]
            if not mine:
                out["missed"].append({"kic": s["kic"], "class": name, **k})
                continue
            met = (same or mine)[0]
            c["found"] += bool(same)
            c["found_at_a_ratio"] += not same
            c[{"candidate": "passed", "false positive": "refused", "undecided": "undecided"}[met["disposition"]]] += 1
        others = [q for q in r["signals"] if not q["known"] and q["disposition"] == "candidate"]
        c["stars_with_other_passes"] += bool(others)
        out["other_passes"] += [{"kic": s["kic"], "class": name, "period": q["period"], "strength": q["strength"], "radius": q["radius"], "events": q["events"], "threshold": r["threshold"]} for q in others]
    return c


def summary() -> None:
    out: dict = {}
    for trial, groups in TRIALS.items():
        held_stars = json.loads((HERE / "results" / f"{trial}.json").read_text(encoding="utf-8"))["stars"]
        o = out[trial] = {"classes": {}, "missed": [], "other_passes": []}
        for name, group in groups.items():
            o["classes"][name] = count(held_stars, name, group["stars"], o)
        o["minutes"] = round(sum(r["seconds"] for r in held_stars.values()) / 60, 1)
    keep("summary.json", out)
    print(json.dumps(out, indent=1))


if __name__ == "__main__":
    if not ENGINE.status()["current"] and not ENGINE.build():
        sys.exit(1)
    parts = {"first": first, "second": second, "third": third, "long": long, "complete": complete, "summary": summary}
    for part in sys.argv[1:] or parts:
        parts[part]()
