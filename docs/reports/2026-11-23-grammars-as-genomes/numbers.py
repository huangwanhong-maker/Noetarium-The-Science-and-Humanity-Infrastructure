"""Writes numbers.tex: every number of the paper that reports a result, computed from the results the prototypes
keep in the design folder of the repository. The paper sets them with \\val{key}; a missing key stops the build.
What the text says in words about the results is held to them by the assertions below.

    python numbers.py
"""
from __future__ import annotations

import json
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
DESIGN = HERE.parents[2] / "development" / "ideas" / "2026-11-23-grammars-as-genomes"
RESULTS = DESIGN / "prototypes" / "results"
V: dict[str, str] = {}


def load(name: str):
    return json.loads((RESULTS / name).read_text(encoding="utf-8"))


def put(key: str, value) -> None:
    assert key not in V, key
    if isinstance(value, bool):
        value = str(value)
    elif isinstance(value, int):
        value = f"{value:,}"
    V[key] = str(value)


def fx(x: float, d: int = 2) -> str:
    return f"{x:.{d}f}".replace("-", "\\textminus ")


def pct(x: float, d: int = 1) -> str:
    return f"{100 * x:.{d}f}\\%"


# ---- P1: exact checks
p1 = load("p1.json")
a, b, c = p1["a_debt_bound"], p1["b_cost"], p1["c_reserved"]
assert a["bound_holds"] and a["max_manifestation_minus_history"] <= 1e-12
put("p1-trials", a["trials"])
put("p1-ambiguous", a["ambiguous_grammars"])
put("p1-strict", a["strictly_smaller"])
put("p1-ex-history", fx(a["example_history_divergence_nats"]))
assert a["example_manifestation_divergence_nats"] == 0
mod, sh = b["modular"], b["shared"]
assert mod["phenotype_size"] == sh["phenotype_size"]
assert mod["measured_mean_cost"] == mod["formula_expected_cost_mutable_rules"] and sh["measured_mean_cost"] == sh["formula_expected_cost_mutable_rules"]
put("p1-n", mod["phenotype_size"])
for key, d in (("mod", mod), ("sh", sh)):
    put(f"p1-{key}-rules", d["rules"])
    put(f"p1-{key}-size", d["grammar_size"])
    put(f"p1-{key}-dbar", f"{d['mean_distinct_rules_per_path']:g}")
    put(f"p1-{key}-formula", fx(d["formula_expected_cost_all_rules"], 1))
    put(f"p1-{key}-bound", fx(d["lower_bound_n_over_rules"], 1))
    put(f"p1-{key}-cost", f"{d['measured_mean_cost']:g}")
    put(f"p1-{key}-frac", pct(d["measured_fraction_of_phenotype"]))
assert sh["measured_fraction_of_phenotype"] == 1.0 and mod["measured_fraction_of_phenotype"] < 0.02
r, u = c["restricted"], c["unrestricted"]
assert r["derivations_with_an_unguarded_act"] == 0 and u["derivations_with_an_unguarded_act"] > 0
put("p1-res-lineages", r["lineages"])
put("p1-res-steps", r["steps"])
put("p1-res-derivations", r["derivations_checked"])
put("p1-res-broken", u["derivations_with_an_unguarded_act"])
put("p1-res-broken-pct", pct(u["derivations_with_an_unguarded_act"] / u["derivations_checked"]))
put("p1-res-lineages-broken", u["lineages_with_an_unguarded_act"])
put("p1-res-first", u["first_unguarded_median"])
put("p1-res-first-q1", u["first_unguarded_quartiles"][0])
put("p1-res-first-q3", u["first_unguarded_quartiles"][1])
assert r["lineages_with_an_unguarded_act"] == 0

# ---- P2: evolution through three epochs, under two rules for ties
p2 = load("p2.json")
s = p2["summary"]
put("p2-seeds", p2["settings"]["seeds"])
put("p2-mu", p2["settings"]["mu"])
put("p2-lambda", p2["settings"]["lambda"])
put("p2-budget", p2["settings"]["budget_per_epoch"])
put("p2-cap", p2["settings"]["cap"])
names = {"direct": "d", "grammar-full": "gf", "grammar-incremental": "gi"}
for tie in ("child", "parent"):
    for variant, v in names.items():
        base = s[f"{tie}/change/{variant}"]
        for i in range(2):                                   # epochs 1 and 2 are one experiment in every environment
            assert all(s[f"{tie}/{env}/{variant}"]["end_of_epoch"][i] == base["end_of_epoch"][i] for env in ("change-one", "control"))
            put(f"p2-{tie}-{v}-e{i+1}", fx(base["end_of_epoch"][i]["median"]))
        put(f"p2-{tie}-{v}-g1", f"{base['median_generations'][0]:g}")
        for env in ("change", "change-one", "control"):
            e = env.replace("-one", "one")
            row = s[f"{tie}/{env}/{variant}"]
            put(f"p2-{tie}-{e}-{v}-e3", fx(row["end_of_epoch"][2]["median"]))
            put(f"p2-{tie}-{e}-{v}-rec", row["recovered_0_8"])
            put(f"p2-{tie}-{e}-{v}-all", row["all_needs_met_epoch3"])
            put(f"p2-{tie}-{e}-{v}-len", f"{row['median_length_epoch3']:g}")
# the words of Section 6.2
C, Pa = "child", "parent"
gi = lambda tie, env: s[f"{tie}/{env}/grammar-incremental"]
gf = lambda tie, env: s[f"{tie}/{env}/grammar-full"]
dd = lambda tie, env: s[f"{tie}/{env}/direct"]
ratio = gi(C, "change")["median_generations"][0] / gf(C, "change")["median_generations"][0]
put("p2-gen-ratio", fx(ratio, 1))
assert 1.7 < ratio < 2.0
for env in ("change", "change-one"):                         # with neutral variants admitted, every grammar run regains
    assert gi(C, env)["recovered_0_8"] == gf(C, env)["recovered_0_8"] == 12
    assert gi(C, env)["all_needs_met_epoch3"] == gf(C, env)["all_needs_met_epoch3"] == 12
assert dd(C, "change")["recovered_0_8"] == 0 and dd(C, "change-one")["recovered_0_8"] <= 1
assert gi(Pa, "change")["recovered_0_8"] <= 1 and gf(Pa, "change")["recovered_0_8"] <= 1     # parents win ties: the plateau holds
assert gi(Pa, "change")["median_length_epoch3"] == 3 and gi(Pa, "change")["median_generations"][2] > 5 * gi(Pa, "change")["median_generations"][1]
assert dd(Pa, "change")["median_length_epoch3"] > 200                                          # the direct projects kept their length
assert gi(Pa, "change-one")["recovered_0_8"] == 12
one = [s[f"{tie}/change-one/{v}"] for tie in (C, Pa) for v in ("grammar-full", "grammar-incremental")]
assert all(x["recovered_0_8"] == 12 for x in one)
put("p2-changeone-grammar-runs", 12 * len(one))
put("p2-changeone-grammar-all", sum(x["all_needs_met_epoch3"] for x in one))
assert all(s[f"{tie}/control/{v}"]["recovered_0_8"] == 12 for tie in (C, Pa) for v in names)
assert gi(C, "control")["all_needs_met_epoch3"] == 12 and dd(C, "control")["all_needs_met_epoch3"] < 12
assert dd(Pa, "control")["all_needs_met_epoch3"] < 12
missing = sorted({r["needs"][2] - r["needs_met"][2] for r in p2["runs"]["child/control/direct"] if r["needs_met"][2] < r["needs"][2]})
put("p2-control-d-missing-lo", missing[0])
put("p2-control-d-missing-hi", missing[-1])

# the trajectories of epoch 3 drawn in Figure 11: the median best fitness over the seeds at each spent cost
grid = [p2["settings"]["budget_per_epoch"] * k / 24 for k in range(1, 25)]
lines = []
for key, name in (("child/change/direct", "d"), ("child/change/grammar-incremental", "gi"), ("parent/change/grammar-incremental", "gip"),
                  ("child/change-one/direct", "dd"), ("child/change-one/grammar-incremental", "gii"), ("parent/change-one/grammar-incremental", "gipp")):
    pts = []
    for x in grid:
        vals = []
        for r in p2["runs"][key]:
            best = None
            for spent, f in r["trajectory"]:
                if spent <= x:
                    best = f
            vals.append(best if best is not None else r["first_after_switch"])
        vals.sort()
        pts.append((x / 1000, (vals[len(vals) // 2 - 1] + vals[len(vals) // 2]) / 2))
    lines.append(f"\\def\\traj{name}{{" + " ".join(f"({x:.0f},{y:.3f})" for x, y in pts) + "}")
(HERE / "figures").mkdir(exist_ok=True)
(HERE / "figures" / "p2-trajectories.tex").write_text("% Written by numbers.py.\n" + "\n".join(lines) + "\n", encoding="utf-8")

# ---- P3: the record of the repositories
p3 = load("p3.json")
repos = p3["repositories"]
put("p3-repos", len(repos))
put("p3-commits", sum(r["commits"] for r in repos.values()))
put("p3-era", sum(r["in_the_era_of_release_notes"] for r in repos.values()))
put("p3-train", p3["commits_train"])
put("p3-test", p3["commits_test"])
put("p3-kinds-of-act", len(p3["alphabet"]))
put("p3-distinct", p3["distinct_words_train"])
put("p3-unseen", pct(p3["test_words_unseen_in_train"]))
put("p3-holds-train", pct(p3["record_holds_share_train"]))
put("p3-holds-test", pct(p3["record_holds_share_test"]))
put("p3-k", p3["k_chosen"])
put("p3-k-max", max(int(k) for k in p3["two_part_bits_by_k"]))
for name, g in p3["grammars"].items():
    put(f"p3-{name}-params", g["parameters"])
    put(f"p3-{name}-bits", f"{round(g['two_part_bits_train']):,}")
    put(f"p3-{name}-coverage", pct(g["test_coverage"]))
    put(f"p3-{name}-test-bits", "--" if g["test_bits_per_commit"] is None else fx(g["test_bits_per_commit"]))
    for f in ("new", "holds", "new_and_holds", "own_mean", "generativity"):
        put(f"p3-{name}-{f.replace('_', '-')}", fx(g[f], 3))
G = p3["grammars"]
assert G["kinds"]["two_part_bits_train"] < G["independent"]["two_part_bits_train"] < G["replay"]["two_part_bits_train"]
assert G["kinds"]["generativity"] > G["independent"]["generativity"] > G["replay"]["generativity"] == 0
assert G["kinds"]["holds"] > G["independent"]["holds"] and G["independent"]["new"] > G["kinds"]["new"]
assert G["replay"]["test_coverage"] < 0.6 and G["kinds"]["test_coverage"] == 1.0
kinds = p3["kinds"]
put("p3-kind1-weight", pct(kinds[0]["weight"]))
put("p3-kind-notes-weight", pct(next(k["weight"] for k in kinds if k["acts_likely"] == ["R", "Rx"])))
assert {"D+", "Dx", "R+", "Rx", "K", "T"} <= set(kinds[0]["acts_likely"])

# the kinds of Figure 12: each kind's probability of each act
codes = p3["alphabet"]
cells = []
for j, k in enumerate(kinds):
    for i, th in enumerate(k["theta"]):
        cells.append(f"\\fill[orchid, opacity={th:.3f}] ({i},-{j}) rectangle +(0.92,-0.82);")
labels = " ".join(f"\\node[font=\\tiny, rotate=60, anchor=west] at ({i + 0.3},0.12) {{{c.replace('+', '{+}')}}};" for i, c in enumerate(codes))
rows = " ".join(f"\\node[font=\\scriptsize, anchor=east] at (-0.15,-{j + 0.41}) {{{100 * k['weight']:.1f}\\%}};" for j, k in enumerate(kinds))
(HERE / "figures" / "p3-kinds.tex").write_text("% Written by numbers.py.\n" + "\n".join(cells) + "\n" + labels + "\n" + rows + "\n", encoding="utf-8")
put("p3-own-lo", fx(min(g["own_mean"] for g in p3["grammars"].values()), 3))
put("p3-own-hi", fx(max(g["own_mean"] for g in p3["grammars"].values()), 3))
put("p3-git-singletons", sum(1 for r in repos.values() if r["in_the_era_of_release_notes"] == 1))

# ---- P4: an act grammar induced from records of a planted grammar
p4 = load("p4.json")
put("p4-train", p4["train"])
put("p4-test", p4["test"])
put("p4-distinct", p4["distinct_train"])
put("p4-unseen", pct(p4["test_unseen"]))
put("p4-mean-length", fx(p4["mean_length"], 1))
assert p4["language_equal"] and p4["language_merged_records"] == p4["language_planted_records"]
put("p4-lang-length", p4["language_check_length"])
put("p4-lang-records", p4["language_merged_records"])
assert p4["guard_is_chunk"] and p4["best_raw"] == "raw-1"
res = {r["grammar"]: r for r in p4["results"]}
label = {"replay": "replay", "merged raw (raw-1)": "raw", "one state": "one", "planted": "planted"}
for mc in (3, 10, 30):
    label[f"merged chunks, threshold {mc} ({p4['best_dial'][str(mc)]})"] = f"t{mc}"
for name, short in label.items():
    r = res[name]
    for f in ("test_coverage", "new", "holds", "guard_kept", "generativity"):
        put(f"p4-{short}-{f.replace('_', '-')}", fx(r[f], 3))
    put(f"p4-{short}-bits", "--" if r["test_bits_per_record"] is None or r["test_coverage"] < 1 else fx(r["test_bits_per_record"], 2))
    put(f"p4-{short}-code", "--" if r["two_part_bits"] is None else f"{round(r['two_part_bits']):,}")
    put(f"p4-{short}-states", r.get("states", "--"))
assert res["replay"]["generativity"] == 0 and res["one state"]["generativity"] == 0
gens = [res[n]["generativity"] for n in label if label[n] in ("t3", "t10", "t30")]
assert gens == sorted(gens) and res["merged raw (raw-1)"]["generativity"] > gens[-1]          # the dial: less compression, more generativity
assert res["merged raw (raw-1)"]["holds"] == 1.0 and res["merged raw (raw-1)"]["test_coverage"] == 1.0
assert res["one state"]["guard_kept"] < 0.5
assert abs(res["merged raw (raw-1)"]["test_bits_per_record"] - res["planted"]["test_bits_per_record"]) < 0.5
codes4 = p4["two_part_bits_by_candidate"]
assert min(codes4, key=codes4.get) == "raw-1"
put("p4-chunk-span", max(p4["chunks"].values(), key=len))
assert p4["chunks"]["X1"] == "CT"
bars = [("replay", "replay"), ("t3", "threshold 3"), ("t10", "threshold 10"), ("t30", "threshold 30"), ("raw", "merged, no chunks"), ("planted", "planted"), ("one", "one state")]
inv = {v: k for k, v in label.items()}
gen_coords = " ".join(f"({i},{res[inv[s]]['generativity']:.3f})" for i, (s, _) in enumerate(bars))
cov_coords = " ".join(f"({i},{res[inv[s]]['test_coverage']:.3f})" for i, (s, _) in enumerate(bars))
hold_coords = " ".join(f"({i},{res[inv[s]]['holds']:.3f})" for i, (s, _) in enumerate(bars))
(HERE / "figures" / "p4-dial.tex").write_text(
    "% Written by numbers.py.\n"
    f"\\def\\dialgen{{{gen_coords}}}\n\\def\\dialcov{{{cov_coords}}}\n\\def\\dialhold{{{hold_coords}}}\n"
    "\\def\\diallabels{" + ",".join("{" + n + "}" for _, n in bars) + "}\n", encoding="utf-8")

# ---- P5: the geometric version on records drawn in lanes
def sci(x: float, d: int = 1) -> str:
    if x == 0:
        return "$0$"
    m, e = f"{x:.{d}e}".split("e")
    return f"${m} \\times 10^{{{int(e)}}}$"


p5 = load("p5.json")
g5, o5, ref = p5["geometric"], p5["order_only"], p5["refinement"]
var, cap = p5["variants"], p5["rhythm_in_the_grammar"]
nj, nsr, nb = var["without_jitter"], var["without_slow_review"], var["without_both"]
put("p5-records", p5["records"])
put("p5-events", p5["events"])
put("p5-kmax", p5["kmax"])
put("p5-kmax8", 8)
put("p5-tau", f"{p5['tau']:g}")
put("p5-geo-rules", g5["rules"])
put("p5-geo-size", g5["size_after"])
put("p5-geo-rulesym", g5["rule_symbols"])
put("p5-geo-total", g5["total_size"])
put("p5-ord-rules", o5["rules"])
put("p5-ord-size", o5["size_after"])
put("p5-ord-rulesym", o5["rule_symbols"])
put("p5-ord-total", o5["total_size"])
assert g5["rules"] > o5["rules"] and g5["size_after"] == o5["size_after"] + 2 and g5["rule_symbols"] < o5["rule_symbols"]
assert g5["total_size"] < o5["total_size"]                                     # the geometric grammar is the smaller
for key, v in (("nsr", nsr), ("nj", nj), ("nb", nb)):
    put(f"p5-{key}-rules", v["geometric"]["rules"])
    put(f"p5-{key}-ord-rules", v["order_only"]["rules"])
assert nb["geometric"]["rules"] == nb["order_only"]["rules"] == o5["rules"]    # without timing variation: as many rules
assert nsr["geometric"]["rules"] == nj["geometric"]["rules"] == g5["rules"]    # with either source alone: the extra rules
assert g5["replay_exact_from_rules"] and g5["replay_max_time_error"] <= g5["bound_span_tau_half"]
put("p5-replay-exact", f"all {p5['records']} records")
put("p5-replay-err", fx(g5["replay_max_time_error"], 3))
put("p5-replay-bound", fx(g5["bound_span_tau_half"], 2))
assert p5["invariance"]["identical_rule_keys_and_uses"] == p5["invariance"]["trials"]
put("p5-inv-same", p5["invariance"]["identical_rule_keys_and_uses"])
put("p5-inv-trials", p5["invariance"]["trials"])
assert ref["holds"] and nj["refinement"]["holds"]
put("p5-ord-keys", ref["order_keys_of_whole_cycles"])
put("p5-geo-keys", ref["geometric_keys_of_whole_cycles"])
put("p5-geo-keys-nojit", nj["refinement"]["geometric_keys_of_whole_cycles"])
assert nj["refinement"]["tempo_groups_compared"] == ref["tempo_groups_compared"]
put("p5-tempo-compared", ref["tempo_groups_compared"])
put("p5-tempo-split", ref["tempo_groups_split"])
assert nj["refinement"]["tempo_groups_split"] == 0 and 0 < ref["tempo_groups_split"] < ref["tempo_groups_compared"]
put("p5-tempo-split-nojit", nj["refinement"]["tempo_groups_split"])
assert ref["rhythm_pairs_split"] == ref["rhythm_pairs"] > 0
put("p5-rhythm-pairs", ref["rhythm_pairs"])
put("p5-rhythm-split", ref["rhythm_pairs_split"])
# rhythm in the induced rules
c6, c8, k3, k3nj = cap["kmax6"], cap["kmax8"], cap["kmin3_kmax8"], cap["kmin3_kmax8_without_jitter"]
assert c6["slow_missed"] == 0 and c6["slow_cycles_in_shared_keys"] == c6["slow_captured"]
assert c8["slow_cycles_in_shared_keys"] == c8["slow_captured"] == c6["slow_captured"]
assert cap["kmax8_without_jitter"]["slow_cycles_in_shared_keys"] == cap["kmax8_without_jitter"]["slow_captured"]
put("p5-cap6-slow", c6["slow_captured"])
put("p5-cap6-shared", c6["slow_cycles_in_shared_keys"])
assert k3["replay_exact_from_rules"] and k3nj["replay_exact_from_rules"]
assert k3["slow_cycles_in_shared_keys"] == 0 and 0 < k3nj["slow_cycles_in_shared_keys"] < k3nj["slow_captured"]
put("p5-k3-slow", k3["slow_captured"])
put("p5-k3-shared", k3["slow_cycles_in_shared_keys"])
put("p5-k3nj-slow", k3nj["slow_captured"])
put("p5-k3nj-shared", k3nj["slow_cycles_in_shared_keys"])
acc = cap["acceptance_in_window"]
assert acc["cell_normal"] == acc["cell_slow"] and acc["slow"] - acc["normal"] < p5["tau"]
put("p5-acc-normal", fx(acc["normal"], 3))
put("p5-acc-slow", fx(acc["slow"], 3))
put("p5-acc-cell", acc["cell_normal"])

# ---- P6: the spin-foam version
p6 = load("p6.json")
put("p6-beta", f"{p6['beta']:g}")
put("p6-dual-n", p6["a_duality"]["complexes"])
assert p6["a_duality"]["max_relative_difference"] < 1e-9
put("p6-dual-err", sci(p6["a_duality"]["max_relative_difference"]))
fb = p6["b_factorisation"]
assert fb["max_relative_difference"] < 1e-9 and fb["max_count_difference"] == 0
put("p6-fact-n", fb["records"])
put("p6-fact-couplings", fb["largest_record_couplings"])
put("p6-fact-faces", fb["largest_record_faces"])
put("p6-fact-panels", fb["panels_in_records"])
put("p6-fact-err", sci(fb["max_relative_difference"]))
assert fb["compared_by_spin_foam_sum"] + fb["compared_by_elimination"] == fb["records"]
put("p6-fact-bysum", fb["compared_by_spin_foam_sum"])
put("p6-fact-byelim", fb["compared_by_elimination"])
sb = p6["b_small_brute_force"]
assert sb["max_relative_difference"] < 1e-9
put("p6-small-n", sb["records"])
put("p6-small-err", sci(sb["max_relative_difference"]))
dt = p6["d_tilt"]
assert dt["max_probability_difference"] < 1e-12 and dt["absolute_tilt"]["diverges"]
assert all(abs(v - 1) < 1e-9 for v in dt["renormalised_sums"].values())
assert all(abs(dt["production_factors"][p] - 1) < 1e-12 for p in ("p1", "p2", "p3", "p4", "p5", "p6"))
assert dt["renormalised_weights"]["p2"] > 0.6 and dt["renormalised_weights"]["p7"] > 0.3     # longer and more panels
put("p6-tilt-trees", dt["derivations"])
put("p6-tilt-exact", dt["derivations_summed_exactly"])
put("p6-tilt-err", sci(dt["max_probability_difference"]))
put("p6-zhat7", fx(dt["production_factors"]["p7"], 3))
for p in ("p1", "p2", "p6", "p7"):
    put(f"p6-w{p[1]}", fx(dt["renormalised_weights"][p], 3))
put("p6-recursion", fx(dt["absolute_tilt"]["recursion_factor"], 2))
cl = p6["e_closure"]
assert all(c["elimination_matches"] and not c["product_matches"] for c in cl)
assert all(c["brute_matches"] in (True, None) for c in cl) and any(c["brute_matches"] for c in cl)
put("p6-closure-err", sci(max(abs(c["elimination"] - c["spin_foam"]) / c["spin_foam"] for c in cl)))
two = next(c for c in cl if c["group"] == 2 and c["cycles"] == 2)
three = next(c for c in cl if c["group"] == 2 and c["cycles"] == 3)
tanh5 = __import__("math").tanh(p6["beta"]) ** 5
assert abs(two["zhat_whole"] - (1 + tanh5)) < 1e-12 and abs(two["spin_foam"] / two["product_of_parts"] - two["zhat_whole"]) < 1e-12
put("p6-prism-product", fx(two["product_of_parts"], 3))
put("p6-prism-sum", fx(two["spin_foam"], 3))
put("p6-prism-zhat", fx(two["zhat_whole"], 3))
put("p6-prism-scope2", two["largest_scope"])
put("p6-prism-scope3", three["largest_scope"])
put("p6-prism-iface2", two["largest_interface"])
put("p6-prism-iface3", three["largest_interface"])

# ---- the schema of records, as kategoria answered it
report = (DESIGN / "schema" / "figures" / "README.md").read_text(encoding="utf-8")
rows_cat = [l for l in report.splitlines() if l.startswith("| ") and l.split("|")[1].strip().isdigit()]
assert all("not as expected" not in l for l in rows_cat)
put("cat-statements", len(rows_cat))
kinds_row = next(l for l in rows_cat if "Kinds is a category" in l)
rec_row = next(l for l in rows_cat if "Record is a category" in l)
m1 = re.search(r"(\d+) objects, (\d+) arrows", kinds_row)
m2 = re.search(r"(\d+) objects, (\d+) arrows", rec_row)
put("cat-kinds-objects", int(m1.group(1)))
put("cat-kinds-arrows", int(m1.group(2)))
put("cat-rec-objects", int(m2.group(1)))
put("cat-rec-arrows", int(m2.group(2)))
fails = [l for l in rows_cat if "| fails |" in l]
assert len(fails) == 2 and any("role ∘ actor = performer ∘ kind" in l for l in fails) and any("from ∘ ckind = kind ∘ src" in l for l in fails)
assert any("left Kan extension" in l and "| holds |" in l for l in rows_cat)

lines = ["% Written by numbers.py from the prototypes' results; do not edit."]
lines += [f"\\setval{{{k}}}{{{v}}}" for k, v in sorted(V.items())]
(HERE / "numbers.tex").write_text("\n".join(lines) + "\n", encoding="utf-8")
print(f"{len(V)} values written")
