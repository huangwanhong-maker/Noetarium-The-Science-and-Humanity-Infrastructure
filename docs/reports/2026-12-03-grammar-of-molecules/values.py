"""Writes numbers.tex: every number of the paper that reports a result, computed from the results kept in the experiment's
record (research/experiments/2026-12-03-grammar-of-molecules/results). The paper sets them with \\val{key}; a missing key
stops the build. What the text says in words about the results is held to them by the assertions below, so that a rerun
that changed a finding stops here rather than in a reader's hands.

    python values.py
"""
from __future__ import annotations

import json
import math
from pathlib import Path

HERE = Path(__file__).resolve().parent
RESULTS = HERE.parents[2] / "research" / "experiments" / "2026-12-03-grammar-of-molecules" / "results"
V: dict[str, str] = {}


def load(name: str):
    return json.loads((RESULTS / name).read_text(encoding="utf-8"))


def optional(name: str):
    try:
        return load(name)
    except (OSError, ValueError):
        return None


def put(key: str, value) -> None:
    assert key not in V, key
    if isinstance(value, int):
        value = f"{value:,}"
    V[key] = str(value)


def fx(x: float, d: int = 2) -> str:
    s = f"{x:,.{d}f}"
    return s.replace("-", "\\textminus ")


def pct(x: float, d: int = 1) -> str:
    return f"{100 * x:.{d}f}\\%"


# ---- corpora
census = load("census.json")
for c, k in (("qm9", "qm9"), ("zinc250k", "zinc"), ("moses", "moses")):
    d = census[c]
    st = d["status"]
    put(f"n-{k}", d["molecules"])
    put(f"read-{k}", d["read"])
    put(f"residue-{k}", st.get("no connected order", 0))
    put(f"duplicates-{k}", st.get("duplicate", 0))
    put(f"letters-{k}", d["letters"])
    put(f"labels-{k}", d["atom_labels"])
    put(f"atoms-{k}", d["atoms"])
    put(f"edges-{k}", d["cones_over_vertices"])
    put(f"triangles-{k}", d["triangles"])
    put(f"tetrahedra-{k}", d["tetrahedra"])
    put(f"virtual-{k}", d["virtual_edges"])
    put(f"with-tetrahedron-{k}", d["molecules_with_a_tetrahedron"])
    put(f"mean-atoms-{k}", fx(d["atoms"] / d["read"], 1))
    tw = d["treewidth"]
    for w in ("1", "2", "3", "4"):
        put(f"tw{w}-{k}", tw.get(w, 0))
    put(f"cut-short-{k}", d["canonical_search_cut_short"])
    for part, n in d["parts"].items():
        put(f"part-{k}-{part.replace('_', '-')}", n)
    # every molecule of treewidth at most three either reads or is in the residue; the residue's width is stated in the text
    assert d["read"] + st.get("duplicate", 0) + st.get("no connected order", 0) == d["molecules"], c
assert census["qm9"]["treewidth"].get("4", 0) == 0 and census["zinc250k"]["treewidth"].get("4", 0) == 0
assert census["moses"]["treewidth"].get("4", 0) == 2  # the text: two molecules of MOSES have treewidth four

# ---- the ladder
RUNG = {"face": "face", "parent": "parent", "span": "span", "room": "room", "span+room": "spanroom", "span+room, fits": "fits",
        "span+room+size": "size", "span+room+size, fits": "sizefits"}
LADDERS = {"qm9": "qm9", "zinc250k": "zinc", "moses": "moses"}
TESTS = {"qm9": "qm9", "zinc250k": "zinc", "moses": "moses", "moses-scaffolds": "scaffolds"}
ladders = {c: load(f"ladder-{c}.json") for c in LADDERS}
for c, k in LADDERS.items():
    L = ladders[c]
    put(f"train-{k}", L["words"])
    for g in L["grammars"]:
        r = RUNG[g["name"]]
        put(f"contexts-{k}-{r}", g["contexts"][-1])
        put(f"alpha-{k}-{r}", fx(g["alpha"][-1], 2))
    put(f"productions-{k}", L["grammars"][0]["productions"])
    put(f"outcomes-{k}", L["grammars"][0]["outcomes"])
    for t, tk in TESTS.items():
        for name, r in RUNG.items():
            x = L["tests"][t]["grammars"][name]
            put(f"bits-{k}-{tk}-{r}", fx(x["bits_per_molecule"], 1))
            put(f"bpa-{k}-{tk}-{r}", fx(x["bits_per_atom"], 2))

M = ladders["moses"]["tests"]["moses"]["grammars"]
put("moses-face", fx(M["face"]["bits_per_molecule"], 1))
put("moses-parent", fx(M["parent"]["bits_per_molecule"], 1))
put("moses-top", fx(M["span+room, fits"]["bits_per_molecule"], 1))
put("moses-size", fx(M["span+room+size, fits"]["bits_per_molecule"], 1))
LM = 25.6  # Balaji et al. 2025, Table 2, 32 M parameters, MOSES test
put("moses-ratio-lm", fx(M["span+room+size, fits"]["bits_per_molecule"] / LM, 1))
put("moses-bpa-size", fx(M["span+room+size, fits"]["bits_per_atom"], 2))
# words in the text: within a collection every level of context saves bits, room more than span, and size more again
for c in LADDERS:
    G = ladders[c]["tests"][c]["grammars"]
    seq = [G[n]["bits_per_molecule"] for n in ("face", "parent", "span+room", "span+room+size")]
    assert all(a > b for a, b in zip(seq, seq[1:])), c
    assert G["room"]["bits_per_molecule"] < G["span"]["bits_per_molecule"], c
# words in the text: across collections, context costs: QM9 → ZINC and ZINC → QM9 rise from face to the top
for a, b in (("qm9", "zinc250k"), ("zinc250k", "qm9"), ("qm9", "moses")):
    G = ladders[a]["tests"][b]["grammars"]
    assert G["span+room+size, fits"]["bits_per_molecule"] > G["face"]["bits_per_molecule"], (a, b)
# the parent level saves the most of any one step, in every collection
for c in LADDERS:
    G = ladders[c]["tests"][c]["grammars"]
    steps = {"parent": G["face"]["bits_per_molecule"] - G["parent"]["bits_per_molecule"],
             "span": G["parent"]["bits_per_molecule"] - G["span"]["bits_per_molecule"],
             "room": G["span"]["bits_per_molecule"] - G["span+room"]["bits_per_molecule"],
             "size": G["span+room, fits"]["bits_per_molecule"] - G["span+room+size, fits"]["bits_per_molecule"]}
    assert max(steps, key=steps.get) == "parent", (c, steps)
put("save-size-qm9", fx(ladders["qm9"]["tests"]["qm9"]["grammars"]["span+room, fits"]["bits_per_molecule"]
                        - ladders["qm9"]["tests"]["qm9"]["grammars"]["span+room+size, fits"]["bits_per_molecule"], 1))
put("save-size-zinc", fx(ladders["zinc250k"]["tests"]["zinc250k"]["grammars"]["span+room, fits"]["bits_per_molecule"]
                         - ladders["zinc250k"]["tests"]["zinc250k"]["grammars"]["span+room+size, fits"]["bits_per_molecule"], 1))
put("save-size-moses", fx(M["span+room, fits"]["bits_per_molecule"] - M["span+room+size, fits"]["bits_per_molecule"], 1))
# uniform codes over the collections themselves
for c, k in LADDERS.items():
    put(f"uniform-{k}", fx(math.log2(census[c]["read"]), 1))

# learning curve
curve = []
for n in (1000, 10000, 100000):
    L = load(f"ladder-moses-{n}.json")
    curve.append((L["words"], L["tests"]["moses"]["grammars"]))
curve.append((ladders["moses"]["words"], M))
for i, (n, G) in enumerate(curve):
    put(f"curve-n{i}", n)
    for name, r in RUNG.items():
        if name in G:
            put(f"curve{i}-{r}", fx(G[name]["bits_per_molecule"], 1))
assert all(curve[i][1]["span+room, fits"]["bits_per_molecule"] > curve[i + 1][1]["span+room, fits"]["bits_per_molecule"] for i in range(3))


# steps of the ladder within each collection, and the differences the text cites
for c, k in LADDERS.items():
    G = ladders[c]["tests"][c]["grammars"]
    b = lambda n: G[n]["bits_per_molecule"]
    put(f"save-parent-{k}", fx(b("face") - b("parent"), 1))
    put(f"save-span-{k}", fx(b("parent") - b("span"), 1))
    put(f"save-room-{k}", fx(b("parent") - b("room"), 1))
    put(f"save-both-{k}", fx(b("parent") - b("span+room"), 1))
    assert b("parent") - b("room") > b("parent") - b("span"), c
Gm, Gs = ladders["moses"]["tests"]["moses"]["grammars"], ladders["moses"]["tests"]["moses-scaffolds"]["grammars"]
gaps = {n: Gs[n]["bits_per_molecule"] - Gm[n]["bits_per_molecule"] for n in RUNG}
gaps_atom = {n: Gs[n]["bits_per_atom"] - Gm[n]["bits_per_atom"] for n in RUNG}
put("scaffold-gap-most", fx(max(gaps.values()), 1))
put("scaffold-gap-top", fx(gaps["span+room+size, fits"], 1))
put("scaffold-gap-atom", fx(max(abs(x) for x in gaps_atom.values()), 3))
assert max(gaps.values()) < 1.5 and gaps["span+room+size, fits"] < 0.4 and max(abs(x) for x in gaps_atom.values()) < 0.02
G = ladders["qm9"]["tests"]["zinc250k"]["grammars"]
put("fits-gain-qm9-zinc", fx(G["span+room"]["bits_per_molecule"] - G["span+room, fits"]["bits_per_molecule"], 1))
for c in LADDERS:
    G = ladders[c]["tests"][c]["grammars"]
    assert abs(G["span+room"]["bits_per_molecule"] - G["span+room, fits"]["bits_per_molecule"]) < 0.02, c
# ZINC's grammar keeps the ladder's shape on MOSES; MOSES's does not on ZINC
G = ladders["zinc250k"]["tests"]["moses"]["grammars"]
assert G["face"]["bits_per_molecule"] > G["parent"]["bits_per_molecule"] > G["span"]["bits_per_molecule"] > G["span+room"]["bits_per_molecule"] > G["span+room+size, fits"]["bits_per_molecule"]
G = ladders["moses"]["tests"]["zinc250k"]["grammars"]
assert G["span"]["bits_per_molecule"] > G["parent"]["bits_per_molecule"] and G["span+room+size, fits"]["bits_per_molecule"] > G["span+room, fits"]["bits_per_molecule"]
for a, b in (("qm9", "zinc250k"), ("qm9", "moses")):
    G = ladders[a]["tests"][b]["grammars"]
    assert min(G, key=lambda n: G[n]["bits_per_molecule"]) == "parent", (a, b)
for a, b in (("zinc250k", "qm9"), ("moses", "qm9")):
    G = ladders[a]["tests"][b]["grammars"]
    assert min(G, key=lambda n: G[n]["bits_per_molecule"]) == "face", (a, b)
G = ladders["moses"]["tests"]["zinc250k"]["grammars"]
assert min(G, key=lambda n: G[n]["bits_per_molecule"]) == "room" and G["room"]["bits_per_molecule"] < G["parent"]["bits_per_molecule"] + 1
# from a thousand molecules, the size level is worse than the level below it
c0 = curve[0][1]
assert c0["span+room+size, fits"]["bits_per_molecule"] > c0["span+room, fits"]["bits_per_molecule"]
assert curve[3][1]["span+room+size, fits"]["bits_per_molecule"] < curve[3][1]["span+room, fits"]["bits_per_molecule"]
put("curve-face-gain", fx(curve[0][1]["face"]["bits_per_molecule"] - curve[3][1]["face"]["bits_per_molecule"], 1))

# ---- samples and the canonical share
for c, k in LADDERS.items():
    S = optional(f"samples-{c}.json")
    if not S:
        continue
    put(f"samples-{k}", S["samples"])
    put(f"cap-{k}", S["cap"])
    for name, g in S["grammars"].items():
        r = RUNG[name]
        n = S["samples"]
        put(f"valid-{k}-{r}", pct(g["valid"] / n))
        put(f"complete-{k}-{r}", pct(g["complete"] / n))
        put(f"unique-{k}-{r}", pct(g["unique"] / max(g["valid"], 1)))
        put(f"novel-{k}-{r}", pct(g["novel"] / max(g["valid"], 1)))
        put(f"canonical-{k}-{r}", pct(g["canonical"] / n))
        put(f"leak-{k}-{r}", fx(math.log2(n / g["canonical"]), 2) if g["canonical"] else "--")
        put(f"meanatoms-{k}-{r}", fx(g["mean_atoms"], 1))
        if r == "sizefits":
            put(f"coded-{k}", fx(ladders[c]["tests"][c]["grammars"][name]["bits_per_molecule"] - math.log2(n / g["canonical"]), 1))

J = optional("judged.json")
if J:
    for c, k in LADDERS.items():
        if c not in J:
            continue
        rows = dict(J[c]["grammars"])
        rows["held out against held out"] = J[c]["held_out_against_held_out"]
        rows["learned from against held out"] = J[c]["learned_from_against_held_out"]
        for name, g in rows.items():
            if not g:
                continue
            r = RUNG.get(name) or {"held out against held out": "heldout", "learned from against held out": "train"}[name]
            for m in ("validity", "uniqueness", "unique_at_10000", "novel_among_unique", "frag", "scaf", "fcd", "w1_atoms", "w1_rings",
                      "w1_logp", "w1_qed", "w1_weight", "tv_ring_sizes", "tv_elements", "mean_atoms"):
                if m in g and g[m] is not None:
                    v = pct(g[m]) if m in ("validity", "uniqueness", "novel_among_unique", "unique_at_10000") else fx(g[m], 2 if m.startswith("w1") or m in ("fcd", "mean_atoms") else 3)
                    put(f"j-{k}-{r}-{m.replace('_', '')}", v)

if J:
    for c, k in LADDERS.items():
        for name, g in J[c]["grammars"].items():
            r = RUNG[name]
            assert g["valid_by_rdkit"] == g["written"] == g["study"]["valid"], (c, name)  # RDKit accepts every molecule the study wrote
            assert g["unique"] == g["study"]["unique"], (c, name)  # RDKit's canonical SMILES and the study's key agree on equality
            if name.endswith("fits"):
                assert g["no_molecule"] == 0, (c, name)  # every complete word of a conditioned grammar is a molecule
            put(f"j-{k}-{r}-unfinished", pct(g["unfinished"] / g["drawn"]))
            put(f"j-{k}-{r}-nomolecule", pct(g["no_molecule"] / g["drawn"]))
        put(f"j-{k}-reference", J[c]["held_out_compared_with"])
        put(f"heldout-atoms-{k}", fx(J[c]["held_out_against_held_out"]["mean_atoms"], 1))
    for c in J:
        G = J[c]["grammars"]
        for n in ("parent", "span"):
            assert 0.25 < G[n]["no_molecule"] / G[n]["drawn"] < 0.40, (c, n)
        assert all(G[n]["validity"] > 0.9 for n in ("span+room", "span+room, fits", "span+room+size, fits")), c
        assert G["face"]["uniqueness"] < G["parent"]["uniqueness"] < G["span+room"]["uniqueness"] < G["span+room+size, fits"]["uniqueness"], c
        assert abs(G["span"]["uniqueness"] - G["parent"]["uniqueness"]) < 0.015, c
        f = [G[n]["fcd"] for n in ("face", "parent", "span+room", "span+room+size, fits")]
        assert all(a > b for a, b in zip(f, f[1:])), c
        assert abs(G["span+room, fits"]["fcd"] - G["span+room"]["fcd"]) < 0.15 * G["span+room"]["fcd"], c
        w = [G[n]["w1_atoms"] for n in ("span+room, fits", "span+room+size, fits")]
        assert w[1] < 0.5 * w[0], c
    for c in ("zinc250k", "moses"):
        G = J[c]["grammars"]
        assert G["span"]["tv_ring_sizes"] < 0.03 < 0.3 < G["parent"]["tv_ring_sizes"], c
    put("j-written-total", sum(g["written"] for c in J for g in J[c]["grammars"].values()))

# ---- semantics
S = load("semantics.json")
put("sem-molecules", S["molecules"])
put("sem-learned", S["learned_from"])
put("sem-held", S["held_out"])
put("sem-formulae-unlike", S["formulae_unlike_the_archive"])
for r, n in S["parts"].items():
    put(f"parts-{r}", n)
PROP = {"atomisation energy at 0 K": "energy", "zero-point energy": "zpve", "heat capacity": "cv", "polarisability": "alpha",
        "dipole moment": "mu", "HOMO": "homo", "LUMO": "lumo", "gap": "gap"}
SEMRUNG = ("formula", "bonds", "productions", "parent", "span")
for p, k in PROP.items():
    P = S["properties"][p]
    put(f"sd-{k}", fx(P["sd"], 2))
    put(f"within-share-{k}", pct(P["share_of_variance_within_groups"]))
    for r in SEMRUNG:
        R = P["rungs"][r]
        put(f"mae-{k}-{r}", fx(R["mae"], 2))
        put(f"r2-{k}-{r}", fx(R["r2"], 3))
    W = P["within_groups"]
    put(f"groupmean-{k}", fx(W["mae_of_group_mean"], 2))
    put(f"sdwithin-{k}", fx(W["sd_within"], 2))
    for r in SEMRUNG:
        put(f"told-{k}-{r}", fx(W[f"told_by_{r}"], 2))
        put(f"wmae-{k}-{r}", fx(W[f"mae_of_{r}"], 2))
    put("within-judged", W["held_out_judged"]) if k == "energy" else None
    put("within-compared", W["held_out_compared"]) if k == "energy" else None
    put("within-groups", W["groups_compared"]) if k == "energy" else None
    # words in the text: the rungs above bonds tell more of the within-group differences than the productions alone,
    # and the span adds almost nothing to the parent
    assert W["told_by_parent"] > W["told_by_productions"] > W["told_by_bonds"] - 1e-9, p
    assert abs(W["told_by_span"] - W["told_by_parent"]) < 0.03, p
    assert W["told_by_formula"] < 0.05 and W["told_by_bonds"] < 0.05, p
# words in the text: against the best function of atoms and bonds (the group mean), a linear reading of the productions wins for the
# energies, the heat capacity and the polarisability, of the productions with their parents for the HOMO and the gap, and neither
# for the LUMO and the dipole
for p, k in PROP.items():
    W = S["properties"][p]["within_groups"]
    if k in ("energy", "zpve", "cv", "alpha"):
        assert W["mae_of_productions"] < W["mae_of_group_mean"], p
    elif k in ("homo", "gap"):
        assert W["mae_of_productions"] > W["mae_of_group_mean"] > W["mae_of_parent"], p
    else:
        assert W["mae_of_parent"] >= W["mae_of_group_mean"] - 0.005, p
put("told-atomisation-span", fx(S["properties"]["atomisation energy at 0 K"]["within_groups"]["told_by_span"], 2))
put("told-atomisation-parent", fx(S["properties"]["atomisation energy at 0 K"]["within_groups"]["told_by_parent"], 2))
put("told-atomisation-productions", fx(S["properties"]["atomisation energy at 0 K"]["within_groups"]["told_by_productions"], 2))
for p in PROP:
    maes = [S["properties"][p]["rungs"][r]["mae"] for r in SEMRUNG]
    assert all(x > y for x, y in zip(maes, maes[1:])), p
    assert maes[3] - maes[4] < 0.05 * maes[3], p
I = S["isomers"]
put("iso-formula", I["formula"].replace("C7H10O2", "C$_7$H$_{10}$O$_2$"))
put("iso-molecules", I["molecules"])
for p, k in PROP.items():
    X = I["properties"][p]
    put(f"iso-held-{k}", X["held_out"]) if k == "energy" else None
    put(f"iso-mad-{k}", fx(X["mean_absolute_deviation"], 2))
    for r in SEMRUNG:
        put(f"iso-{k}-{r}", fx(X[f"mae_of_{r}"], 2))
X = I["properties"]["atomisation energy at 0 K"]
put("iso-recovered", pct(1 - X["mae_of_parent"] / X["mean_absolute_deviation"], 0))
assert 0.78 < 1 - X["mae_of_parent"] / X["mean_absolute_deviation"] < 0.82  # "four fifths"
T = S["surprise_and_strain"]
put("strain-held", T["held_out"])
put("strain-unseen", T["with_a_production_unseen_there"])
put("strain-pearson", fx(T["pearson"], 2))
put("strain-spearman", fx(T["spearman"], 2))
put("strain-own-pearson", fx(T["pearson_own_grammar"], 2))
put("strain-own-spearman", fx(T["spearman_own_grammar"], 2))
deciles = T["by_tenth_of_price"]
put("strain-first-bits", fx(deciles[0]["bits_per_atom"], 2))
put("strain-first", fx(deciles[0]["strain_kj_mol_per_atom"], 2))
put("strain-last-bits", fx(deciles[-1]["bits_per_atom"], 2))
put("strain-last", fx(deciles[-1]["strain_kj_mol_per_atom"], 2))
assert T["spearman"] > T["spearman_own_grammar"]

# ---- classes: molecules that share all the parts of a rung
C = load("classes.json")["classes"]
for r in ("formula", "bonds", "productions", "parent", "span"):
    X = C[r]
    put(f"classes-{r}", X["classes"])
    put(f"classes-several-{r}", X["of_several"])
    put(f"classes-in-several-{r}", X["molecules_in_classes_of_several"])
    put(f"classes-largest-{r}", X["largest"])
    put(f"classes-alone-{r}", X["classes"] - X["of_several"])
    put(f"classes-alone-share-{r}", pct((X["classes"] - X["of_several"]) / load("classes.json")["molecules"]))
    for p, k in PROP.items():
        Y = X["properties"][p]
        put(f"csd-{r}-{k}", fx(Y["sd_within"], 2))
        put(f"crange-{r}-{k}", fx(Y["largest_range"], 2))
        put(f"cmedian-{r}-{k}", fx(Y["median_range"], 2))
        for end, side in (("lowest", "lo"), ("highest", "hi")):
            put(f"pair-{r}-{k}-{side}-id", Y[end]["id"])
            put(f"pair-{r}-{k}-{side}-smiles", "\\code{" + Y[end]["smiles"].replace("#", "\\#") + "}")
            put(f"pair-{r}-{k}-{side}-value", fx(Y[end]["value"], 2))
        put(f"cshare-{r}-{k}", pct(Y["share_of_variance_within"], 2 if Y["share_of_variance_within"] < 0.01 else 1))
for p, k in PROP.items():
    sds = [C[r]["properties"][p]["sd_within"] for r in ("formula", "bonds", "productions", "parent")]
    assert all(a > b for a, b in zip(sds, sds[1:])), p

# ---- identical words
W = load("identical-words.json")
put("ident-groups", W["groups_of_several"])
put("ident-molecules", W["molecules_in_them"])
assert set(W["by_kind"]) == {"same"}, W["by_kind"].keys()
same = W["by_kind"]["same"]["largest_difference"]
put("ident-energy", fx(same["atomisation energy"], 2))
put("ident-gap", fx(same["gap"], 4))
put("ident-mu", fx(same["dipole moment"], 4))
put("ident-zpve", fx(same["zero-point energy"], 2))
Z = optional("identical-words-zinc.json")
if Z:
    put("zinc-ident-groups", Z["groups_of_several"])
    put("zinc-ident-molecules", Z["molecules_in_them"])
    for kind in ("enantiomers", "diastereomers", "same", "constitution"):
        put(f"zinc-ident-{kind}", Z["by_kind"].get(kind, {}).get("pairs", 0))
    D = Z["by_kind"]["diastereomers"]
    for d, key in (("at centres", "centres"), ("at double bonds", "double"), ("at centres and double bonds", "both"), ("different marks specified", "marks")):
        put(f"zinc-dia-{key}", D["details"].get(d, 0))
    for kind in ("enantiomers", "diastereomers"):
        L = Z["by_kind"][kind]["largest_difference"]
        put(f"zinc-{kind}-logp", fx(L["logP"], 3))
        put(f"zinc-{kind}-qed", fx(L["QED"], 3))
        put(f"zinc-{kind}-sas", fx(L["synthetic accessibility"], 2))
    assert Z["by_kind"]["enantiomers"]["largest_difference"]["logP"] == 0 and Z["by_kind"]["diastereomers"]["largest_difference"]["QED"] == 0
    put("zinc-dia-sas-pairs", sum(1 for q in Z["pairs"] if q["differences"]["synthetic accessibility"] > 1e-9))

# ---- the formal grammar: what each collection's training words use (study grammar), and what the signature admits
import csv as _csv
from itertools import product as _product


def admitted(labels):
    """Letters of arity 1 to 3 over these atom labels that Definition (letters) admits: an edge at least labelled, the
    apex not overloaded (bond orders 1, 2, 3; the virtual mark weighs nothing)."""
    n = 0
    for lab in labels:
        cap = int(lab.split(":")[1])
        for m in (1, 2, 3):
            for eps in _product((0, 1, 2, 3), repeat=m):
                if any(eps) and sum(eps) <= cap:
                    n += 1
    return n


for c, k in (("qm9", "qm9"), ("zinc250k", "zinc"), ("moses", "moses")):
    G = load(f"grammar-{c}.json")
    labels = set()
    for r in _csv.reader(open(RESULTS / f"grammar-{c}.tsv"), delimiter="\t"):
        if r[0].startswith("#"):
            continue
        if r[1] != "^":
            labels.update(r[1].split("|")[0].split(","))
        if r[3] != ".":
            labels.add(r[3].split("(")[0])
    put(f"gl-{k}-words", f"{G['words']:,}")
    put(f"gl-{k}-labels", len(labels))
    put(f"gl-{k}-roots", G["root_labels"])
    put(f"gl-{k}-letters", G["letters"]["distinct"])
    for m in ("1", "2", "3"):
        put(f"gl-{k}-l{m}", G["letters"][m])
    put(f"gl-{k}-faces", f"{G['faces']['1']}, {G['faces']['2']}, {G['faces']['3']}")
    put(f"gl-{k}-faces-1", G["faces"]["1"])
    put(f"gl-{k}-faces-2", G["faces"]["2"])
    put(f"gl-{k}-faces-3", G["faces"]["3"])
    put(f"gl-{k}-nonterminals", f"{G['nonterminals']:,}")
    put(f"gl-{k}-productions", f"{G['productions']:,}")
    put(f"gl-{k}-rules", f"{G['rules']:,}")
    put(f"lp-{k}", f"{admitted(labels):,}")
    parent = next(g for g in ladders[c]["grammars"] if g["name"] == "parent")
    put(f"gl-{k}-parent", f"{parent['contexts'][-1]:,}")
    assert G["letters"]["distinct"] == G["letters"]["1"] + G["letters"]["2"] + G["letters"]["3"]
    assert G["letters"]["distinct"] <= census[c]["letters"]  # the training words use no more letters than the collection
    assert 0.15 < G["letters"]["distinct"] / admitted(labels) < 0.25  # the text: between a sixth and a quarter of the admitted letters
    face = next(g for g in ladders[c]["grammars"] if g["name"] == "face")
    assert face["contexts"][0] == G["nonterminals"] + 1  # the ladder's context-free contexts are these nonterminals and the root's

# ---- derivations shown in the text (study derive)
DV = {d["smiles"]: d for d in load("derivations.json")}
ben = DV["c1ccccc1"]["events"]
put("benzene-events", len(ben))
closing = [i for i, e in enumerate(ben) if e["outcome"] != "." and e["arity"] > 0 and e["outcome"].count("~") == 0 and "," in e["outcome"]]
assert len(closing) == 1  # one glue with two labelled edges: the closure of the ring
put("benzene-closing-step", closing[0])
assert ben[closing[0]]["span"] == "4"
assert [e["span"] for e in ben if e["outcome"] in ("C:4(~,2)", "C:4(~,1)") and e["arity"] == 2] == ["1", "2", "3"]
eth = DV["CCO"]["events"]
assert len(eth) == 8 and sum(e["outcome"] == "." for e in eth) == 5  # the text: eight steps, five closes
assert DV["c1ccccc1"]["word"] == "C:4 C:4 C:4 C:4 C:4 C:4|0/1 0,1/~,2 0,2/~,1 0,3/~,2 0,4/2,1"
assert DV["CCO"]["word"] == "O:2 C:4 C:4|0/1 1/1"

# ---- the appendix's listing of the MOSES grammar (listings.py writes it; the same selection is counted here)
from listings import listing_counts  # noqa: E402
shown, left, total = listing_counts()
assert shown + left == total == load("grammar-moses.json")["rules"]
put("listing-shown", shown)
put("listing-left", left)

# ---- oriented words (oriented_words.py)
OW = optional("oriented-words-zinc.json")
if OW:
    put("ow-molecules", f"{OW['molecules']:,}")
    put("ow-with-stereo", f"{OW['with_a_specified_stereogenic_element']:,}")
    put("ow-centres", f"{OW['specified_centres']:,}")
    put("ow-bonds", f"{OW['specified_double_bonds']:,}")
    put("ow-words", f"{OW['oriented_words']:,}")
    put("ow-configurations", f"{OW['configurations_by_rdkit']:,}")
    put("ow-word-two-conf", OW["oriented_words_with_two_configurations"])
    put("ow-conf-two-words", OW["configurations_with_two_oriented_words"])
    put("ow-dup-groups", f"{OW['duplicate_groups']:,}")
    put("ow-dup-groups-separated", f"{OW['duplicate_groups_separated']:,}")
    put("ow-dup-pairs", f"{OW['duplicate_pairs']:,}")
    put("ow-dup-pairs-separated", f"{OW['duplicate_pairs_separated']:,}")
    R = OW["reflection"]
    put("ow-fixed", f"{R['fixed_by_reflection']:,}")
    put("ow-mirror-found", f"{R['mirror_word_held_by_another_molecule']:,}")
    put("ow-mirror-enantiomer", f"{R['and_that_molecule_is_the_enantiomer']:,}")
    put("ow-random-molecules", f"{OW['random_smiles']['molecules']:,}")
    put("ow-random-rewritings", f"{OW['random_smiles']['rewritings']:,}")
    put("ow-random-same", f"{OW['random_smiles']['same_oriented_word']:,}")
    put("ow-signs-heldout", f"{OW['sign_cost']['signs_held_out']:,}")
    put("ow-bits-per-sign", fx(OW["sign_cost"]["bits_per_sign"], 3))
    put("ow-geometry-molecules", OW["geometry"]["molecules"])
    put("ow-geometry-agree", OW["geometry"]["centres_agreeing"])
    put("ow-geometry-centres", OW["geometry"]["centres_agreeing"] + OW["geometry"]["centres_disagreeing"])
    put("ow-isos-max", f"{OW['isomorphisms_considered']['max']:,}")
    put("ow-isos-mean", fx(OW["isomorphisms_considered"]["mean_over_molecules_with_stereo"], 2))
    assert OW["oriented_words"] == OW["configurations_by_rdkit"] == OW["molecules"]
    assert OW["oriented_words_with_two_configurations"] == 0 and OW["configurations_with_two_oriented_words"] == 0
    assert OW["duplicate_pairs_separated"] == OW["duplicate_pairs"] and OW["duplicate_groups"] == Z["groups_of_several"]
    assert R["mirror_word_held_by_another_molecule"] == R["and_that_molecule_is_the_enantiomer"]
    assert OW["random_smiles"]["same_oriented_word"] == OW["random_smiles"]["rewritings"]
    assert OW["geometry"]["centres_disagreeing"] == 0
    assert 0.98 < OW["sign_cost"]["bits_per_sign"] <= 1.0  # the text: a sign costs nearly its whole bit
    al = {d["smiles"]: d for d in load("derivations.json")}
    assert "N[C@@H](C)C(=O)O" in al  # L-alanine; its sign is given in the text from oriented.py (2-), D-alanine 2+

# ---- fixtures of the domain's checks
put("fixture-molecules", 1305)  # domains/molecular-science/graphs/tests/check_graphs.cpp, tests/fixtures/rdkit.tsv

with open(HERE / "numbers.tex", "w", encoding="utf-8") as f:
    f.write("% Written by values.py from the experiment's results; do not edit.\n")
    for k in sorted(V):
        f.write(f"\\setval{{{k}}}{{{V[k]}}}\n")
print(f"{len(V)} values written to numbers.tex")
