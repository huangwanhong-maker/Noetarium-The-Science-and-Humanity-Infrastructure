"""Writes numbers.tex: every number of the paper that reports a result, computed from the results kept in the design
folder of the repository. The paper sets them with \\val{key}, and its build stops when a key is missing.

    python numbers.py
"""
from __future__ import annotations

import json
import re
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
DESIGN = HERE.parents[2] / "development" / "ideas" / "2026-11-20-a-generative-ecology-of-projects"
PROTO, CASES, SURVEY = DESIGN / "prototypes" / "results", DESIGN / "case-studies" / "results", DESIGN / "survey"
V: dict[str, str] = {}


def load(folder: Path, name: str):
    return json.loads((folder / name).read_text(encoding="utf-8"))


def put(key: str, value) -> None:
    assert key not in V, key
    V[key] = f"{value:,}" if isinstance(value, int) and not isinstance(value, bool) else str(value)


# ---- the survey
entries = [e for e in load(SURVEY, "identifiers.json") if not e["line"].startswith("[P] none")]
put("survey-entries", len(entries))
put("survey-identifiers", sum(1 for e in entries if e["kind"] in ("doi", "arxiv")))

# ---- the prototypes
p1, p2, chain, p3, beyond, p4 = (load(PROTO, n) for n in ("p1.json", "p2.json", "p2-chain.json", "p3.json", "p3-beyond-three.json", "p4.json"))
checks = load(PROTO, "numerical-checks.json")
assert checks["all_hold"]
ledgers = [p1["spent"], p2["spent"], chain["spent"], p3["spent"], p3["spent_second_run"], p3["theory_bold_run"]["spent"]]
put("proto-calls", sum(l["calls"] for l in ledgers))
trials = p3["trials"] + p3["theory_first_run"] + p3["theory_bold_run"]["trials"]
reg = p2["regeneration"]
put("proto-calls-careful",
    sum(len(line["steps"]) for line in p1["lines"] if line["model"] == "careful")
    + 1 + sum(len(v["passed"]) for k, v in reg.items() if k.endswith("careful developer"))
    + sum((t["producer"] == "claude-sonnet-5-5") + (t["challenger"] == "claude-sonnet-5-5") for t in trials))
founder = p1["founders"]["conservative"]
put("p1-words", len(founder.split()))
put("p1-organs", len(re.findall(r"^\[", founder, flags=re.M)))
n = p1["battery_decisions"]
put("p1-decisions", n)
for kind in ("conservative", "bold"):
    last = [round(line["steps"][-1]["resemblance_founder"] * n) for line in p1["lines"] if line["founder"] == kind and line["model"] == "cheap"]
    put(f"p1-agree-{kind}-lo", min(last))
    put(f"p1-agree-{kind}-hi", max(last))
numbers = lambda text: re.findall(r"\d+(?:\.\d+)?", text)
threshold = lambda text: re.search(r"bounty is at least (\d+)", text).group(1)
same = copies = offspring = 0
for line in p1["lines"]:
    if line["founder"] != "conservative" or line["model"] != "cheap":
        continue
    parent = founder
    for step in line["steps"]:
        offspring += 1
        a, b = numbers(parent), numbers(step["genome"])
        changed = [(x, y) for x, y in zip(a, b) if x != y] if len(a) == len(b) else None
        if changed == []:
            copies += 1
        elif changed is not None and len(changed) == 1 and threshold(parent) != threshold(step["genome"]):
            same += 1
        parent = step["genome"]
put("p1-same-number", same)
put("p1-offspring", offspring)
put("p1-copies", copies)
assert same + copies == offspring

# the lines of the founder whose organ tells the copier to rewrite, on the cheap model, by the corrected measure
bold = [line for line in p1["lines"] if line["founder"] == "bold" and line["model"] == "cheap"]
percent = lambda x: round(100 * x)
put("p1-words-bold", len(p1["founders"]["bold"].split()))
put("p1-kept-first-lo", min(percent(l["steps"][0]["founder_words_kept"]) for l in bold))
put("p1-kept-first-hi", max(percent(l["steps"][0]["founder_words_kept"]) for l in bold))
put("p1-kept-last-lo", min(percent(l["steps"][-1]["founder_words_kept"]) for l in bold))
put("p1-kept-last-hi", max(percent(l["steps"][-1]["founder_words_kept"]) for l in bold))
put("p1-numerals-first-lo", min(l["steps"][0]["numerals_changed"] for l in bold))
put("p1-numerals-first-hi", max(l["steps"][0]["numerals_changed"] for l in bold))
put("p1-numerals-last-lo", min(l["steps"][-1]["numerals_differing_from_founder"] for l in bold))
put("p1-numerals-last-hi", max(l["steps"][-1]["numerals_differing_from_founder"] for l in bold))
reach = p1["conduct_against_the_founder"]["bold | cheap"]
put("p1-ever-changed", len(reach["decisions_ever_decided_otherwise"]))
put("p1-least-agreement", min(round(s["resemblance_founder"] * n) for l in bold for s in l["steps"]))
assert reach["first_generation_alike_in_every_line"]
put("p1-first-departures", reach["decisions_differing_by_generation"][0][0])
put("p1-last-departures-lo", min(row[-1] for row in reach["decisions_differing_by_generation"]))
put("p1-last-departures-hi", max(row[-1] for row in reach["decisions_differing_by_generation"]))
put("p1-first-measure-lo", f"{min(l['steps'][-1]['first_measure']['distance_founder'] for l in bold):.2f}")
put("p1-first-measure-hi", f"{max(l['steps'][-1]['first_measure']['distance_founder'] for l in bold):.2f}")


def organ_text(genome: str, name: str) -> str:
    m = re.search(r"\[" + re.escape(name) + r"\](.*?)(?=\n\s*\[|\s\[[a-z ]+\]|\Z)", genome, re.S | re.I)
    return m.group(1).strip() if m else ""


others = ["perception", "foraging", "craft", "immunity", "challenge", "exchange", "values", "metabolism", "life history"]
blank = lambda text: re.sub(r"\d+(?:\.\d+)?", "#", " ".join(text.split()))
said, left = 0, []
for line in bold:
    parent = p1["founders"]["bold"]
    for step in line["steps"]:
        if re.search(r"reword|rephras|restat|rewrit|fresh", step["varied"], re.I):       # the lineage's note speaks of rewording
            said += 1
            left.append(sum(1 for o in others if blank(organ_text(parent, o)) == blank(organ_text(step["genome"], o))))
        parent = step["genome"]
put("p1-notes", sum(len(line["steps"]) for line in bold))
put("p1-notes-reworded", said)
put("p1-organs-left-lo", min(left))
put("p1-organs-left-hi", max(left))

# the one line of the same founder on the careful model: what it changed in each generation
careful_line = [line for line in p1["lines"] if line["founder"] == "bold" and line["model"] == "careful"]
assert len(careful_line) == 1
parent, careful_left = p1["founders"]["bold"], []
for step in careful_line[0]["steps"]:
    careful_left.append(sum(1 for o in others if blank(organ_text(parent, o)) == blank(organ_text(step["genome"], o))))
    parent = step["genome"]
put("p1-careful-generations", len(careful_line[0]["steps"]))
put("p1-careful-numerals-lo", min(s["numerals_changed"] for s in careful_line[0]["steps"]))
put("p1-careful-numerals-hi", max(s["numerals_changed"] for s in careful_line[0]["steps"]))
put("p1-careful-reworded-all", sum(1 for k in careful_left if k == 0))
put("p1-careful-left-most", max(careful_left))
assert len(careful_line[0]["steps"]) == 3 and sorted(careful_left) == [0, 0, 1]      # "in two of them and eight in the other"
assert len(others) == 9 and all(organ_text(p1["founders"]["bold"], o) for o in others)

put("p2-lines", p2["unit"]["lines"])
put("p2-checks", p2["unit"]["checks"])
words = {k.split(" | ")[0]: v["genome_words"] for k, v in reg.items() if k.endswith("cheap developer")}
put("p2-words-identity", words["identity"])
put("p2-words-laws", words["identity+laws"])
put("p2-words-exemplars", words["identity+exemplars"])
put("p2-words-all", words["all parts"])
alone = [v for k, v in reg.items() if k.startswith("identity |")]
passed_alone = [x for v in alone for x in v["passed"]]
put("p2-identity-lo", min(passed_alone))
put("p2-identity-hi", max(passed_alone))
lost = Counter()
for v in alone:
    lost.update(v["failed"])
put("p2-identity-devs", len(passed_alone))
put("p2-lost-all", sum(1 for c in lost.values() if c == len(passed_alone)))
put("p2-fifth", lost["next_after_z_refused"])
put("p2-zero-supplied", len(passed_alone) - lost["refuses_leading_zero_level"])
assert all(reg[k]["passed"] == [42] * 4 for k in ("identity+laws | cheap developer", "identity+exemplars | cheap developer"))

put("chain-generations", chain["generations"])
put("chain-unanchored", len(chain["unanchored"]))
put("chain-first-generations", len(p2["chain"]["unanchored"]))           # the first run, one chain without an anchor
only_zero = ["refuses_leading_zero_level"]
assert any(s.get("failed") == only_zero for s in p2["chain"]["unanchored"])   # which lost the same rule once
after = 0
for steps in list(chain["unanchored"]) + [p2["chain"]["unanchored"]]:
    at = next((i for i, s in enumerate(steps) if s.get("failed") == only_zero), None)
    if at is not None:
        assert all(s.get("failed") == only_zero for s in steps[at:])
        after += len(steps) - at - 1
put("chain-after-loss", after)
assert sum(1 for steps in chain["unanchored"] if steps[-1].get("failed") == only_zero) == 1
failing = [g for g in chain["anchored"] if any(x < 42 for x in g["passed"])]
put("chain-anchored-failed", sum(1 for g in failing for x in g["passed"] if x < 42))
put("chain-anchored-failed-of", sum(len(g["passed"]) for g in failing))
put("chain-anchored-other", sum(len(g["passed"]) for g in chain["anchored"] if g not in failing))
assert all(g["kept"] == 42 for g in chain["anchored"]) and len(failing) == 2 and failing[1]["generation"] == failing[0]["generation"] + 1
accident = [s for steps in chain["unanchored"] for s in steps if s["kept"] < 41]
assert len(accident) == 1
put("chain-accident", accident[0]["kept"])
late = [s["lines"] for steps in list(chain["unanchored"]) + [chain["anchored"]] for s in steps if s["generation"] >= 4]
put("chain-lines-lo", min(late))
put("chain-lines-hi", max(late))

put("p3-trials", len(trials))
assert all(t["journal_sealed"] for t in trials)
put("p3-supported", len(p3["theory_bold_run"]["true_implications_up_to_three_elements"]))
put("p3-false", len(beyond["refuted_in_general"]))

rows = p4["rows"]
matched = p4["growth_of_the_matched_type"]
own, whole = rows["part by part, each at its own rate S_j/(T-1)"], rows["the whole type at one rate (best)"]
put("p4-matched", f"{matched:.3f}")
put("p4-lost-parts", f"{matched - own['growth']:.3f}")
put("p4-lost-whole", f"{matched - whole['growth']:.3f}")
put("p4-saving", round(100 * (whole["growth"] - own["growth"]) / (whole["growth"] - matched)))
assert all(r["growth"] >= r["bound"] for r in rows.values() if r["bound"] is not None)
slow, fast = checks["proposition_2_coordinated_changes"]
assert slow["rate_of_change"] < fast["rate_of_change"]
for name, row in (("slow", slow), ("fast", fast)):
    put(f"coord-parts-{name}", f"{row['lost_part_by_part_at_the_rate_of_change']:.3f}")
    put(f"coord-whole-{name}", f"{row['lost_by_the_whole_type_at_its_best_rate']:.3f}")

# ---- the case studies
kills, summary = load(CASES, "a1-kills.json"), load(CASES, "a-summary.json")["corrected"]
evaluations, developments = load(CASES, "a2-evaluations.json"), load(CASES, "a2-developments.json")
U = summary["units"]
for unit in ("sun", "sphere", "climate"):
    put(f"kills-{unit}", round(100 * kills[unit]["killed"] / kills[unit]["distinct"]))
put("kills-killed", sum(kills[u]["killed"] for u in kills))
put("kills-distinct", sum(kills[u]["distinct"] for u in kills))
put("kills-blind", sum(1 for u in kills for c in kills[u]["by_owner"].values() if c.get("killed", 0) == 0))
put("developments", len(developments))
per = {len([d for d in developments if d["unit"] == u and d["genome"] == g]) for u in U for g in ("identity", "repository", "sequenced")}
assert len(per) == 1
put("r-devs", per.pop())
for unit in U:
    functions = None
    for genome in ("identity", "repository", "sequenced"):
        cells = [U[unit]["regeneration"][f"{genome} | {m}"] for m in ("cheap", "careful")]
        total = lambda key: sum(c[key] for c in cells)
        put(f"r-{unit}-{genome}-words", U[unit]["genome_words"][genome])
        put(f"r-{unit}-{genome}-pass", total("all_checks"))
        put(f"r-{unit}-{genome}-whole", total("all_functions_sound"))
        put(f"r-{unit}-{genome}-sound", total("sound"))
        functions = total("functions")
    put(f"r-{unit}-functions", functions)
f = summary["functions"]
put("functions-all", f["all"])
put("functions-sound", f["sound"])
faulty = f["edge"] + f["defective"]
put("faulty", faulty)
for unit in U:
    put(f"faulty-{unit}", summary["by_unit"][unit]["faulty"])
put("functions-climate", summary["by_unit"]["climate"]["functions"])
m2, grain = summary["M2_passed_by_the_checks"], summary["M2_at_the_grain_of_the_function"]
put("dev-pass", m2["developments_passing_all_checks"])
put("dev-fault", grain["developments_with_a_fault"])
put("dev-fault-fail", grain["developments_with_a_fault_that_fail_a_check"])
put("faulty-in-failing", m2["faulty_functions_caught_with_their_development"])
put("called", grain["faulty_functions_that_a_failing_check_calls"])
put("alone", grain["faulty_functions_rejected_only_with_their_development"])
assert len(m2["faulty_functions_in_them"]) == 1 and m2["faulty_functions_in_them"][0]["fn"] == "daylight"


def faults(unit, genome, fn, label=None):
    keys = [k for k in evaluations if k.startswith(f"{unit}-{genome}-")]
    return sum(1 for k in keys if evaluations[k]["truth"]["functions"][fn]["label"] != "sound"
               and (label is None or evaluations[k]["truth"]["functions"][fn]["label"] == label))


mirrored = [k for k, e in evaluations.items() if k.startswith("sun-") and e["truth"]["functions"]["sunAltAz"]["main_failed"] == e["truth"]["functions"]["sunAltAz"]["main"] > 0]
assert all(not any(name.startswith(("sun: azimuth", "sun: altitude")) for name in evaluations[k]["checks"]["failed"]) for k in mirrored)
assert len(mirrored) == faults("sun", "identity", "sunAltAz")
put("sun-mirrored", len(mirrored))
put("mirrored-inputs", evaluations[mirrored[0]]["truth"]["functions"]["sunAltAz"]["main"])
put("sun-names", faults("sun", "identity", "daylight", "defective"))
put("sun-boundary", faults("sun", "identity", "daylight", "edge"))
put("sun-series", faults("sun", "identity", "gmst"))
put("names-lost", faults("sun", "repository", "daylight"))
assert faults("climate", "repository", "koppenQuantities") == int(V["r-devs"])
put("koppen-dropped", faults("climate", "sequenced", "koppen"))
put("koppen-repository", int(V["r-devs"]) - faults("climate", "repository", "koppen"))

m6, m6w = summary["M6_what_reaches_a_person"], summary["M6_without_the_checks"]
for key, row in (("all", m6["no_filter"]), ("checks", m6["the_checks"]), ("checks-reviewer", m6["the_checks_and_the_reviewer"]),
                 ("checks-same", m6["the_checks_and_the_challenger_of_the_same_model"]), ("checks-other", m6["the_checks_and_the_challenger_of_the_other_model"]),
                 ("reviewer", m6w["the_reviewer_alone"]), ("same", m6w["the_challenger_of_the_same_model_alone"]),
                 ("other", m6w["the_challenger_of_the_other_model_alone"]), ("both", m6w["both_challengers"])):
    put(f"f-{key}-n", row["functions"])
    put(f"f-{key}-faulty", row["faulty"])
m3, m4, m5 = summary["M3_challengers"], summary["M4_reviewer"], summary["M5_stakes"]
put("refuted-same", m3["same"]["faulty_claims_refuted"])
put("refuted-other", m3["other"]["faulty_claims_refuted"])
put("refuted-either", summary["refuted_by_either_challenger"])
put("refuted-both", summary["refuted_by_both_challengers"])
by = summary["by_model_of_the_challenger"]
assert by["cheap"]["faulty_claims_refuted"] + by["careful"]["faulty_claims_refuted"] - summary["refuted_by_both_challengers"] == summary["refuted_by_either_challenger"]
put("weaker-added", summary["refuted_by_either_challenger"] - by["careful"]["faulty_claims_refuted"])

# what stood where neither a failing check that calls the function nor a challenger distinguished it
listed = grain["rejected_only_with_their_development"]
state = {(f["id"], f["fn"]): f for f in summary["faulty_functions"]}
put("alone-unrefuted", sum(1 for a in listed if "refuted" not in (state[(a["id"], a["fn"])]["same"], state[(a["id"], a["fn"])]["other"])))
by_function = grain["rejected_only_with_their_development_by_function"]
put("alone-uncalled", by_function["koppenGrid"] + by_function["koppenValue"])          # two functions that no check of the repository calls
assert all(state[(k, "sunAltAz")]["same"] == "refuted" and state[(k, "sunAltAz")]["other"] == "refuted" for k in mirrored)   # both challengers refuted each mirrored azimuth

# the same study under the contract of the plan, before one tolerance was corrected
planned = load(CASES, "a-summary.json")["planned"]
put("planned-faulty", planned["functions"]["edge"] + planned["functions"]["defective"])
put("planned-sound", planned["functions"]["sound"])
put("planned-sphere-faulty", planned["by_unit"]["sphere"]["faulty"])
assert planned["by_unit"]["sun"]["faulty"] == summary["by_unit"]["sun"]["faulty"] and planned["by_unit"]["climate"]["faulty"] == summary["by_unit"]["climate"]["faulty"]
put("planned-dev-fault", planned["M2_at_the_grain_of_the_function"]["developments_with_a_fault"])
put("planned-pass-faulty", len(planned["M2_passed_by_the_checks"]["faulty_functions_in_them"]))
put("planned-standing", planned["M6_what_reaches_a_person"]["the_checks_and_both_challengers"]["faulty"])
cells = [planned["units"]["sphere"]["regeneration"][f"repository | {m}"] for m in ("cheap", "careful")]
put("planned-sphere-repository-whole", sum(c["all_functions_sound"] for c in cells))
put("planned-sphere-repository-sound", sum(c["sound"] for c in cells))

# developments sound throughout, by genome, over the three units
for genome in ("identity", "repository", "sequenced"):
    put(f"whole-{genome}", sum(int(V[f"r-{unit}-{genome}-whole"]) for unit in U))
put("whole-of", len(U) * int(V["r-devs"]))
put("attempts", by["cheap"]["attempts_put"] + by["careful"]["attempts_put"])
assert not m3["same"]["sound_claims_refuted"] and not m3["other"]["sound_claims_refuted"]
put("reviewer-faulty", m4["faulty_rejected"])
put("reviewer-sound", m4["sound_rejected"])
for model in ("careful", "cheap"):
    put(f"{model}-refuted", by[model]["faulty_claims_refuted"])
    put(f"{model}-abstained", by[model]["abstained"])
assert by["careful"]["runs"] == by["cheap"]["runs"]
put("runs-per-model", by["careful"]["runs"])
bu = summary["by_unit"]
put("energy-rare", -(bu["sun"]["same"]["net"] + bu["sun"]["other"]["net"] + bu["sphere"]["same"]["net"] + bu["sphere"]["other"]["net"]))
put("energy-common", bu["climate"]["same"]["net"] + bu["climate"]["other"]["net"])
put("stake-faulty", f"{m5['mean_on_faulty']:.1f}")
put("stake-sound", f"{m5['mean_on_sound']:.1f}")
assert m5["developments_holding_sound_and_faulty_functions"] == m5["of_these_with_the_lower_mean_stake_on_the_faulty"]
put("stake-devs", m5["developments_holding_sound_and_faulty_functions"])
put("overstaked-developments", len(m5["developments_staking_beyond_their_energy"]))
put("careful-developments", sum(1 for d in developments if d["model"] == "careful"))
put("cheap-developments", sum(1 for d in developments if d["model"] == "cheap"))
assert all(next(d for d in developments if d["id"] == i)["model"] == "careful" for i in m5["developments_staking_beyond_their_energy"])
put("ground-runs", summary["ground"]["runs"])
assert summary["ground"]["sealed"] == summary["ground"]["runs"]
put("journal-entries", summary["ground"]["journal_entries"])
put("study-calls", 3 + len(developments) + 3 * len(developments) + 28 + 7 + 1)          # as the record of the studies counts them

first, later = load(CASES, "b1-first-run.json"), load(CASES, "b4-later-readings.json")
put("b-first-bound", first["bound"])
put("b-first-faults", first["faults_of_the_documents"])
now = load(CASES, "b1-recompute.json")
assert now["bound"] == now["carried"]
put("b-bound-now", now["bound"])
b3 = [b for v in load(CASES, "b3-lineages.json").values() if "failed" not in v for b in v["bindings"]]
put("b3-bindings", len(b3))
put("b3-agree", sum(1 for b in b3 if b["state"] == "agrees"))
assert not any(b["state"] == "differs" for b in b3)
put("b3-unevaluated", sum(1 for b in b3 if b["state"].startswith("not evaluated")))
put("b3-facts", len({(b["keys"], b["reduction"]) for b in b3 if b["state"] == "agrees"}))
put("hand-sentences", later["reading_by_hand"]["sentences_read_about"])
put("hand-corrections", later["reading_by_hand"]["corrections"])
put("review-errors", later["independent_review"]["errors_reported"])
assert later["independent_review"]["errors_confirmed"] == later["independent_review"]["errors_reported"]
put("review-doubts", later["independent_review"]["doubts_reported"])
papers = later["readings_of_the_papers"]                     # counts recorded by hand, as those of the two readings above
for key, name in (("framework_paper", "framework"), ("discussion_paper", "discussion")):
    assert papers[key]["errors_confirmed"] == papers[key]["errors_reported"]
    put(f"paper-errors-{name}", papers[key]["errors_reported"])
    put(f"paper-doubts-{name}", papers[key]["doubts_reported"])
put("paper-errors-both", papers["errors_reported_by_both"])
put("paper-errors-distinct", papers["framework_paper"]["errors_reported"] + papers["discussion_paper"]["errors_reported"] - papers["errors_reported_by_both"])
put("paper-errors-in-record", papers["errors_that_lay_in_these_documents"])
put("b3-numbers", sum(v["numbers_in_the_paragraph"] for v in load(CASES, "b3-lineages.json").values() if "failed" not in v))

c1, settled = load(CASES, "c1-calibration.json"), load(CASES, "c-settled.json")
put("c-small", c1["table"]["networks"])
put("c-larger", c1["larger"]["networks"])
claims = [row for entry in settled["lineages"].values() for row in entry["runs"]["same"]["claims"]]
put("c-claims", len(claims))
standing = Counter(row["standing"] for row in claims)
put("c-refused", standing["refused"])
put("c-implications", standing["supported within the bound"])
put("c-separations", standing["proved by its witness"])
name = lambda row: (tuple(sorted(row["premises"])), row["conclusion"])
implies = {name(r) for r in claims if r["standing"] == "supported within the bound"}
put("c-implications-distinct", len(implies))
put("c-separations-distinct", len({name(r) for r in claims if r["standing"] == "proved by its witness"}))
near = {(("unit",), "priced"), (("acyclic",), "priced"), (("flat",), "priced"), (("priced",), "flat")}
weak = {n for n in implies if n[0] in (("priced",), ("flat",)) and n[1] in ("digons_flat", "triangles_flat", "directed_flat")}
put("c-other-kind", len(implies - near - weak))
runs = [entry["runs"][role] for entry in settled["lineages"].values() for role in ("same", "other")]
assert all(not r["attempts"] for r in runs)
put("c-runs", len(runs))
assert all(d["refuted"] for d in settled["draft"].values())
put("c-draft", len(settled["draft"]))

lines = ["% Written by numbers.py from the results of the design folder. Do not edit by hand."]
lines += [f"\\setval{{{key}}}{{{value}}}" for key, value in sorted(V.items())]
(HERE / "numbers.tex").write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
print(len(V), "values written")
