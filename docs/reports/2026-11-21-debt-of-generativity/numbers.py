"""Writes numbers.tex: every number of the paper that the text sets by a program, computed from the results kept in
the design folder of the repository. The values are those of the companion paper, whose program is run here so that
the two papers cannot disagree; what this paper says in words about the results is held to them below, so that a
change of a result stops the build.

    python numbers.py
"""
from __future__ import annotations

import json
import runpy
from pathlib import Path

HERE = Path(__file__).resolve().parent
COMPANION = HERE.parent / "2026-11-21-generative-ecology-of-projects" / "numbers.py"
shared = runpy.run_path(str(COMPANION))                    # computes the companion's values (and writes its own file again)
V: dict[str, str] = dict(shared["V"])
p1, chain, first = shared["p1"], shared["chain"], shared["p2"]["chain"]
evaluations, summary, mirrored = shared["evaluations"], shared["summary"], shared["mirrored"]
decisions = int(V["p1-decisions"])
rewriting = [line for line in p1["lines"] if line["founder"] == "bold" and line["model"] == "cheap"]
careful = [line for line in p1["lines"] if line["founder"] == "bold" and line["model"] == "careful"]
only_zero = ["refuses_leading_zero_level"]
checks = int(V["p2-checks"])

# ---- Section 7.1: transmission under an organ of reproduction
assert all(len(line["steps"]) == 6 for line in rewriting) and len(rewriting) == 3 and len(careful) == 1
assert int(V["p1-agree-bold-lo"]) * 3 == decisions * 2 and int(V["p1-agree-bold-hi"]) * 4 == decisions * 3          # two thirds to three quarters
assert int(V["p1-first-departures"]) == 7 and decisions - 7 in range(int(V["p1-agree-bold-lo"]), int(V["p1-agree-bold-hi"]) + 1)   # much as at the first generation
assert int(V["p1-numerals-last-lo"]) >= 6                                                                             # most of the founder's numbers had changed
for step in careful[0]["steps"]:                                                                                      # the careful line: two or three numerals in each generation
    assert step["numerals_changed"] in (2, 3) and step["distance_parent"] > 0.1
assert V["p1-careful-generations"] == "3" and V["p1-careful-reworded-all"] == "2" and V["p1-careful-left-most"] == "1"   # "in two generations and eight of them in the other"
assert all(step["reproduction_distance_founder"] > 0 for line in rewriting + careful for step in line["steps"][-1:])  # the organ was reworded in every line
assert all(len(line["steps"][-1]["genome"].split("[reproduction]")) == 2 for line in rewriting + careful)             # and kept

# ---- Section 7.2: the particular and the model's stock
passing = summary["M2_passed_by_the_checks"]["faulty_functions_in_them"]                    # the one fault in a development that passed every check
assert len(passing) == 1 and passing[0]["id"].startswith("sun-identity-") and passing[0]["fn"] == "daylight" and passing[0]["label"] == "edge"
assert int(V["sun-boundary"]) == 1 and len(mirrored) == int(V["sun-mirrored"]) == 2
assert all(k.startswith("sun-identity-") and evaluations[k]["checks"]["failed"] for k in mirrored)                   # both mirrored developments failed another check
state = {(f["id"], f["fn"]): f for f in summary["faulty_functions"]}
three = [(k, "sunAltAz") for k in mirrored] + [(passing[0]["id"], "daylight")]
assert all(state[key]["same"] == "refuted" and state[key]["other"] == "refuted" for key in three)                     # both challengers refuted all three
assert all(int(V[k]) * 2 < int(V["r-devs"]) for k in ("sun-mirrored", "sun-names", "sun-boundary", "sun-series"))     # each departure in a minority
assert int(V["r-climate-identity-whole"]) == 0 and int(V["koppen-repository"]) == int(V["r-devs"])

# ---- Section 7.3: an absence carried through renewal
assert V["chain-first-generations"] == "4" and any(s.get("failed") == only_zero for s in first["unanchored"])         # lost once in the first run
assert sum(1 for steps in chain["unanchored"] if any(s.get("failed") == only_zero for s in steps)) == 1              # and in one chain of the second
whole = sum(1 for steps in chain["unanchored"] if steps[-1]["kept"] == checks)
V["chain-unanchored-whole"] = str(whole)
assert whole == 2 and first["unanchored"][-1]["kept"] < checks                                                        # two of the four unanchored chains ended whole
assert all(len(g["passed"]) == 3 and g["kept"] == max(g["passed"]) == checks for g in chain["anchored"] + first["anchored"])   # three bodies, the best kept, in both runs
damaged = [(i, steps) for steps in chain["unanchored"] for i, s in enumerate(steps) if s["kept"] == int(V["chain-accident"])]
assert len(damaged) == 1 and damaged[0][1][damaged[0][0] + 1]["kept"] == checks                                       # the next body passed them all
assert not any(s.get("failed") == only_zero for s in damaged[0][1])                                                   # in another chain than the loss
assert not any(isinstance(v, str) and len(v) > 200 for steps in chain["unanchored"] + [chain["anchored"]] for s in steps for v in s.values())   # only counts were kept

# ---- what the second figure draws, kept beside the numbers so that the figure and the text have one source
mean = lambda values: round(sum(values) / len(values), 4)
generations = [s["generation"] for s in rewriting[0]["steps"]]
figure = {
    "generations": generations,
    "words_kept": [mean([line["steps"][g]["founder_words_kept"] for line in rewriting]) for g in range(len(generations))],
    "numerals_kept": [mean([1 - line["steps"][g]["numerals_differing_from_founder"] / 10 for line in rewriting]) for g in range(len(generations))],
    "conduct_agreement": [mean([line["steps"][g]["resemblance_founder"] for line in rewriting]) for g in range(len(generations))],
    "identity_alone": {unit: {"pass": int(V[f"r-{unit}-identity-pass"]), "sound": int(V[f"r-{unit}-identity-whole"]), "of": int(V["r-devs"])}
                       for unit in ("sphere", "sun", "climate")},
    "readings": {"bindings": int(V["b-first-faults"]), "reading by hand": int(V["hand-corrections"]),
                 "independent review": int(V["review-errors"]), "readings of the papers": int(V["paper-errors-distinct"])},
}
assert all(len(shared["numbers"](line["steps"][g]["genome"])) == 10 for line in rewriting for g in range(len(generations)))
(HERE / "figures").mkdir(exist_ok=True)
(HERE / "figures" / "data.json").write_text(json.dumps(figure, indent=1), encoding="utf-8")

lines = ["% Written by numbers.py from the results of the design folder. Do not edit by hand."]
lines += [f"\\setval{{{key}}}{{{value}}}" for key, value in sorted(V.items())]
(HERE / "numbers.tex").write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
print(len(V), "values written; the worded statements of Section 7 agree with the results")
