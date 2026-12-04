"""Scrutiny of an invented act (the legislation domain's `scrutiny`, ADR 0211, proposed), through the API's engine.

    python research/experiments/2026-12-04-scrutiny-of-a-law/run.py

writes scrutiny.json beside this file:

- `example`: the invented Gratuities Relief Act's declaration and its report as the domain's example gives it (seven variants, two
  open terms, two histories, seven criteria in five kinds of space);
- `variations`: the same declaration under other declared choices (the equity analyst's criterion judged by the Smyth order alone;
  readings argued with text ranked below purpose and system; readings as conventions among interpreters; conduct as pure equilibria),
  each with what it changes;
- `sweep`: the variant with both terms fixed and a taper, under every capacity of enforcement from 0.1 to 1.0 and every penalty from 1
  to 6 for relief not due, each cell with the standing of breach, whether it turns on history, and the unlawful mass of the regime that
  the history of relabelling settles to.

THE ACT IS INVENTED. Nothing here describes a real law or its effects. Every run is deterministic (nomos's draws are keyed), so a
second run writes the same scrutiny.json.
"""

from __future__ import annotations

import copy
import json
import pathlib
import sys
import time

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import legislation  # noqa: E402


def summary(report: dict) -> dict:
    """What a variation is compared by: standings, pivots and history per (variant, criterion), the frontier and the covers."""
    cells = {}
    for s in report["summaries"]:
        cells.setdefault(s["variant"], {})[s["criterion"]] = {
            "standing": s["standing"],
            "pivots": s["pivots"],
            "turns_on_history": s["turns_on_history"],
            "envelope": [v["text"] for v in s["envelope"]["values"]],
        }
    readings = {}
    for o in report["outcomes"]:
        readings.setdefault(o["variant"], []).append({"reading": o["reading"], "how": o["how"], "share": o["share"],
                                                      "regimes": len(o["regimes"])})
    pairs = [{"a": p["a"], "b": p["b"], "relation": p["relation"], "a_better": p["a_better"], "b_better": p["b_better"],
              "incomparable": p["incomparable"]} for p in report["pairs"]]
    return {"digest": report["digest"], "interpretation": report["interpretation"], "conduct": report["conduct"],
            "frontier": report["frontier"], "covers": report["covers"], "cells": cells, "readings": readings, "pairs": pairs,
            "loopholes": len(report["loopholes"])}


def unlawful_mass(world: dict, regime: dict, unlawful: list[tuple[str, str]]) -> float:
    """The mass of conduct in a regime that the closed variant makes unlawful (restaurants' service charges, others' pay as tips)."""
    m = 0.0
    for k, kind in enumerate(world["kinds"]):
        for a, action in enumerate(kind["actions"]):
            if (kind["id"], action) in unlawful:
                m += kind["mass"] * regime["state"][k][a]
    return m


def main() -> None:
    legislation.build(log=lambda *words: print(*words, flush=True))  # the engine current with the domain's headers
    t0 = time.time()
    example = legislation.scrutiny_example(run=True)
    declaration, report = example["declaration"], example["report"]
    out = {"notice": example["notice"], "example": {"declaration": declaration, "report": report}, "variations": [], "sweep": None}
    print(f"example: {len(report['outcomes'])} outcomes, digest {report['digest'][:16]}..., {time.time() - t0:.1f} s", flush=True)

    def vary(name: str, words: str, change) -> None:
        d = copy.deepcopy(declaration)
        change(d)
        t = time.time()
        r = legislation.scrutinise(d)
        out["variations"].append({"name": name, "words": words, **summary(r)})
        print(f"{name}: frontier {r['frontier']}, {time.time() - t:.1f} s", flush=True)

    def alike_worst(d: dict) -> None:
        for c in d["criteria"]:
            if c["id"] == "alike":
                c["order"] = "worst"

    def argued_ranked(d: dict) -> None:
        d["interpretation"] = {"strategy": "argued"}
        d["law"]["canon_order"] = [["text", "purpose"], ["text", "system"]]

    vary("alike by its worst", "the equity analyst judges a set of outcomes by its worst (Smyth's order) instead of by both ends (Egli-Milner)",
         alike_worst)
    vary("argued, unranked", "readings admissible by the grounded semantics of the arguments, the kinds of argument unranked",
         lambda d: d.__setitem__("interpretation", {"strategy": "argued"}))
    vary("argued, text below purpose and system", "readings admissible by the grounded semantics, an argument from the text yielding to "
         "one from purpose or from the system", argued_ranked)
    vary("conventional", "readings as the conventions interpreters settle on when each conforms to the others (nomos's dynamics)",
         lambda d: d.__setitem__("interpretation", {"strategy": "conventional"}))
    vary("equilibria", "conduct as the pure Nash equilibria of each reading's game instead of the regimes revision settles to",
         lambda d: d.__setitem__("conduct", {"strategy": "equilibria"}))

    # The sweep: the closed variant under each capacity of enforcement and each penalty.
    capacities = [round(0.1 * i, 1) for i in range(1, 11)]
    sanctions = [1, 2, 3, 4, 5, 6]
    closed = next(v for v in declaration["variants"] if v["id"] == "closed")
    unlawful = [("restaurants", "service charge"), ("others", "pay as tips")]
    grid = []
    for cap in capacities:
        d = copy.deepcopy(declaration)
        d["world"]["enforcement"]["capacity"] = cap
        d["variants"] = []
        for s in sanctions:
            v = copy.deepcopy(closed)
            v["id"] = f"closed, penalty {s}"
            v["amendments"] = v["amendments"] + [{"op": "set", "target": "R2b", "value": "sanction", "number": s},
                                                 {"op": "set", "target": "R3b", "value": "sanction", "number": s}]
            d["variants"].append(v)
        d["criteria"] = [c for c in d["criteria"] if c["id"] in ("breach", "unintended")]
        d["loopholes"] = False
        t = time.time()
        r = legislation.scrutinise(d)
        by = {(x["variant"], x["criterion"]): x for x in r["summaries"]}
        for s in sanctions:
            vid = f"closed, penalty {s}"
            o = next(x for x in r["outcomes"] if x["variant"] == vid)
            relabelled = [g for g in o["regimes"] if "relabelled" in g["histories"]]
            in_place = [g for g in o["regimes"] if "in place" in g["histories"]]
            grid.append({
                "capacity": cap, "sanction": s,
                "breach": by[(vid, "breach")]["standing"], "breach_turns_on_history": by[(vid, "breach")]["turns_on_history"],
                "breach_levels": [v["text"] for v in by[(vid, "breach")]["envelope"]["values"]],
                "unintended": by[(vid, "unintended")]["standing"],
                "regimes": len(o["regimes"]),
                "mass_relabelled": unlawful_mass(d["world"], relabelled[0], unlawful) if relabelled else None,
                "mass_in_place": unlawful_mass(d["world"], in_place[0], unlawful) if in_place else None,
            })
        print(f"sweep capacity {cap}: {time.time() - t:.1f} s", flush=True)
    out["sweep"] = {"capacities": capacities, "sanctions": sanctions, "cells": grid,
                    "words": "the variant 'closed' (both terms fixed, a taper) with the penalty for relief not due set to each value, under "
                             "each capacity of enforcement; histories and draws as in the example"}

    (HERE / "scrutiny.json").write_text(json.dumps(out, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
    print(f"wrote scrutiny.json in {time.time() - t0:.1f} s")


if __name__ == "__main__":
    main()
