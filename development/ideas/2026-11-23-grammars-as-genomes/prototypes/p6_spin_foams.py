"""P6. The spin-foam version of a grammar of records, checked exactly.

A record is a 2-complex: events, couplings (edges) and primitives (faces), each face bounded by a closed path of
couplings with orientations. Put a variable U_e of a finite abelian group Z_N on every coupling and weigh every face by
w(U(boundary)) with w(k) = exp(beta cos(2 pi k / N)). The normalised state sum is
    Zbar(K) = average over U of the product over faces of w(U(boundary of f)).
Checked here:
  a. the spin-foam form: Zbar(K) = sum over labellings j : faces -> Z_N satisfying the Gauss law at every coupling
     (the signed sum of the labels of the faces through it is 0 mod N) of the product of the Fourier coefficients
     chat(j_f) of w; brute force against the spin-foam sum on random complexes, for N = 2, 3, 4;
  b. factorisation: on records derived by a grammar of records, where every face lies along couplings created by the
     same production, Zbar(K) is the product over production instances of Zbar of each instance's part;
  c. the labelled grammar: the admissible labellings of a derived record are the products of admissible labellings of
     its instances;
  d. the tilted grammar: P(t) proportional to P_Gamma(t) Zbar(K_t) is the weighted grammar with weights w(p) Zbar_p,
     renormalised to a probabilistic grammar after Smith and Johnson (2007) with the same distribution;
  e. closure faces glued across instances (a prism joining the gates of two successive cycles): factorisation fails,
     and elimination of the coupling variables along the derivation tree gives the exact sum, with the interface
     widths reported.

    python p6_spin_foams.py          writes results/p6.json
Standard library only.
"""
from __future__ import annotations

import cmath
import itertools
import json
import math
import random
from pathlib import Path

OUT = Path(__file__).resolve().parent / "results"
OUT.mkdir(exist_ok=True)
BETA = 0.8


# ------------------------------------------------------------------------------------------------ the state sums
def weights(N: int, beta: float = BETA):
    return [math.exp(beta * math.cos(2 * math.pi * k / N)) for k in range(N)]


def fourier(N: int, beta: float = BETA):
    w = weights(N, beta)
    return [sum(w[k] * cmath.exp(-2j * math.pi * j * k / N) for k in range(N)).real / N for j in range(N)]


def brute(edges: list, faces: list, N: int) -> float:
    """faces: lists of (edge, sign). Average over every assignment of Z_N to the edges."""
    w = weights(N)
    index = {e: i for i, e in enumerate(edges)}
    total = 0.0
    for U in itertools.product(range(N), repeat=len(edges)):
        p = 1.0
        for f in faces:
            p *= w[sum(s * U[index[e]] for e, s in f) % N]
        total += p
    return total / N ** len(edges)


def spin_foam(edges: list, faces: list, N: int) -> tuple[float, int]:
    """Sum over admissible labellings of the faces; returns the sum and the number of admissible labellings."""
    c = fourier(N)
    total, count = 0.0, 0
    for j in itertools.product(range(N), repeat=len(faces)):
        ok = True
        for e in edges:
            if sum(s * j[i] for i, f in enumerate(faces) for e2, s in f if e2 == e) % N:
                ok = False
                break
        if ok:
            count += 1
            total += math.prod(c[x] for x in j)
    return total, count


# ------------------------------------------------------------------------------------- the grammar of records
# Each production is a list of new couplings (local names) and faces along them; boundary events are not needed by
# the state sum, whose variables live on couplings. Nonterminal children are listed separately.
PRODUCTIONS = {
    "p1": {"lhs": "Project", "w": 0.4, "couplings": [], "faces": [], "children": ["Cycle"]},
    "p2": {"lhs": "Project", "w": 0.6, "couplings": [], "faces": [], "children": ["Cycle", "Project"]},
    "p3": {"lhs": "Cycle", "w": 1.0, "couplings": ["follows"], "faces": [], "children": ["Work", "Gate"]},
    "p4": {"lhs": "Work", "w": 0.6, "couplings": ["answers"], "faces": [], "children": []},
    "p5": {"lhs": "Work", "w": 0.4, "couplings": ["opens", "informs"], "faces": [], "children": []},
    # the gate: check, review, accept, commit; the face along accepts, the draft's use and the draft's keeping
    "p6": {"lhs": "Gate", "w": 0.7, "couplings": ["checks", "reviews", "weighs", "accepts", "uses", "keeps"],
           "faces": [[("uses", 1), ("accepts", 1), ("keeps", -1)]], "children": []},
    # a panel: three reviewers who consult one another (a closed tetrahedral shell of four faces), then the gate
    "p7": {"lhs": "Gate", "w": 0.3,
           "couplings": ["r1", "r2", "r3", "c12", "c23", "c13", "weighs", "accepts", "uses", "keeps"],
           "faces": [[("r1", 1), ("c12", 1), ("r2", -1)], [("r2", 1), ("c23", 1), ("r3", -1)],
                     [("r1", 1), ("c13", 1), ("r3", -1)], [("c12", 1), ("c23", 1), ("c13", -1)],
                     [("uses", 1), ("accepts", 1), ("keeps", -1)]],
           "children": []},
}


def derive(rng: random.Random, max_cycles: int = 3):
    """A random derivation tree, as nested (production, children) with at most max_cycles cycles."""
    def expand(X, budget):
        options = [p for p, d in PRODUCTIONS.items() if d["lhs"] == X]
        if X == "Project" and budget <= 1:
            options = ["p1"]
        p = rng.choices(options, [PRODUCTIONS[o]["w"] for o in options])[0]
        kids, b = [], budget
        for Y in PRODUCTIONS[p]["children"]:
            kids.append(expand(Y, b - 1 if Y == "Project" else b))
        return (p, kids)
    return expand("Project", max_cycles)


def complex_of(tree):
    """The record's couplings and faces, every coupling named by its instance; also the instance of each cell."""
    edges, faces, inst_edges, inst_faces, counter = [], [], {}, {}, itertools.count()

    def walk(node, path):
        p, kids = node
        i = next(counter)
        d = PRODUCTIONS[p]
        names = {c: f"{c}@{i}" for c in d["couplings"]}
        inst_edges[i] = [names[c] for c in d["couplings"]]
        inst_faces[i] = [[(names[e], s) for e, s in f] for f in d["faces"]]
        edges.extend(inst_edges[i])
        faces.extend(inst_faces[i])
        for k in kids:
            walk(k, path + (i,))
    walk(tree, ())
    return edges, faces, inst_edges, inst_faces


def production_factor(p: str, N: int, relative: bool = False) -> float:
    """Zbar of a production's part; relative: divided by chat(0) per face, so that a part without 2-cycles gives 1."""
    d = PRODUCTIONS[p]
    if not d["faces"]:
        return 1.0
    z = spin_foam(d["couplings"], d["faces"], N)[0]
    return z / fourier(N)[0] ** len(d["faces"]) if relative else z


def productions_used(tree):
    p, kids = tree
    out = [p]
    for k in kids:
        out += productions_used(k)
    return out


# ------------------------------------------------------------------------------------------- the checks
def check_duality(rng: random.Random, trials: int = 60):
    worst = 0.0
    for N in (2, 3, 4):
        for _ in range(trials // 3):
            E = rng.randint(3, 7 if N == 2 else 5)
            edges = [f"e{i}" for i in range(E)]
            faces = []
            for _ in range(rng.randint(1, 4)):
                k = rng.randint(2, min(4, E))
                faces.append([(e, rng.choice((1, -1))) for e in rng.sample(edges, k)])
            # add a face equal to a sum of others now and then, so that the Gauss law has non-trivial solutions
            if rng.random() < 0.5 and len(faces) >= 1:
                faces.append([(e, -s) for e, s in faces[0]])
            b = brute(edges, faces, N)
            s, _ = spin_foam(edges, faces, N)
            worst = max(worst, abs(b - s) / abs(b))
    return {"complexes": trials, "groups": [2, 3, 4], "max_relative_difference": worst}


def check_factorisation(rng: random.Random, records: int = 40):
    """The whole record's sum against the product over its applications: by the spin-foam sum when the record has at
    most 12 faces (then the numbers of admissible labellings are compared too), and otherwise by elimination along the
    derivation tree, which needs no factorisation."""
    worst, worst_count, ncells, shells, by_sum, by_elim = 0.0, 0, [], 0, 0, 0
    for N in (2, 3):
        for _ in range(records // 2):
            tree = derive(rng, 3)
            edges, faces, ie, ifc = complex_of(tree)
            if len(faces) <= 12:
                whole, count = spin_foam(edges, faces, N)
                by_sum += 1
            else:
                whole, count = eliminate(tree, ie, ifc, [], [], N)[0], None
                by_elim += 1
            prod = 1.0
            prod_count = 1
            for i in ie:
                if ifc[i]:
                    z, c = spin_foam(ie[i], ifc[i], N)
                    prod *= z
                    prod_count *= c
            worst = max(worst, abs(whole - prod) / abs(whole))
            if count is not None:
                worst_count = max(worst_count, abs(count - prod_count))
            ncells.append((len(edges), len(faces)))
            shells += productions_used(tree).count("p7")
    return {"records": records, "groups": [2, 3], "compared_by_spin_foam_sum": by_sum, "compared_by_elimination": by_elim,
            "max_relative_difference": worst, "max_count_difference": worst_count,
            "largest_record_couplings": max(e for e, _ in ncells), "largest_record_faces": max(f for _, f in ncells),
            "panels_in_records": shells}


def check_small_brute(rng: random.Random):
    """Brute force against the product on records of one cycle, for N = 2 and 3 (an independent check of b)."""
    worst = 0.0
    n = 0
    for N in (2, 3):
        for gate in ("p6", "p7"):
            for work in ("p4", "p5"):
                tree = ("p1", [("p3", [(work, []), (gate, [])])])
                edges, faces, ie, ifc = complex_of(tree)
                if N == 3 and len(edges) > 12:
                    continue
                b = brute(edges, faces, N)
                prod = math.prod(spin_foam(ie[i], ifc[i], N)[0] for i in ie if ifc[i])
                worst = max(worst, abs(b - prod) / b)
                n += 1
    return {"records": n, "max_relative_difference": worst}


def check_tilt(N: int = 2, max_cycles: int = 4):
    """The tilted grammar against its renormalised probabilistic grammar, over every derivation with at most
    max_cycles cycles (Project's recursion cut there and renormalised alike). The tilt is by the state sum relative to
    the trivial labelling, Zhat = Zbar / chat(0)^F; tilting by Zbar itself is reported to diverge."""
    Zabs = {p: production_factor(p, N) for p in PRODUCTIONS}
    wabs = {p: PRODUCTIONS[p]["w"] * Zabs[p] for p in PRODUCTIONS}
    cycle_abs = wabs["p3"] * (wabs["p4"] + wabs["p5"]) * (wabs["p6"] + wabs["p7"])
    divergence = {"recursion_factor": round(wabs["p2"] * cycle_abs, 6), "diverges": wabs["p2"] * cycle_abs >= 1}
    Zp = {p: production_factor(p, N, relative=True) for p in PRODUCTIONS}
    wt = {p: PRODUCTIONS[p]["w"] * Zp[p] for p in PRODUCTIONS}
    # inside values of the weighted grammar, exact (Project's recursion as a geometric series)
    Zw = {"Work": wt["p4"] + wt["p5"], "Gate": wt["p6"] + wt["p7"]}
    Zw["Cycle"] = wt["p3"] * Zw["Work"] * Zw["Gate"]
    assert wt["p2"] * Zw["Cycle"] < 1
    Zw["Project"] = wt["p1"] * Zw["Cycle"] / (1 - wt["p2"] * Zw["Cycle"])
    renorm = {}
    for p, d in PRODUCTIONS.items():
        renorm[p] = wt[p] * math.prod(Zw[Y] for Y in d["children"]) / Zw[d["lhs"]]
    # enumerate derivations with up to max_cycles cycles
    def all_trees(X, budget):
        out = []
        for p, d in PRODUCTIONS.items():
            if d["lhs"] != X or (p == "p2" and budget <= 1):
                continue
            kid_lists = [[]]
            for Y in d["children"]:
                kid_lists = [kl + [t] for kl in kid_lists for t in all_trees(Y, budget - 1 if Y == "Project" else budget)]
            out += [(p, kl) for kl in kid_lists]
        return out
    trees = all_trees("Project", max_cycles)
    tilted, pcfg = [], []
    for t in trees:
        used = productions_used(t)
        edges, faces, _, _ = complex_of(t)
        z = spin_foam(edges, faces, N)[0] / fourier(N)[0] ** len(faces) if len(faces) <= 14 else math.prod(Zp[p] for p in used)
        tilted.append(math.prod(PRODUCTIONS[p]["w"] for p in used) * z)
        pcfg.append(math.prod(renorm[p] for p in used))
    s1, s2 = sum(tilted), sum(pcfg)
    diff = max(abs(a / s1 - b / s2) for a, b in zip(tilted, pcfg))
    sums = {lhs: round(sum(renorm[p] for p, d in PRODUCTIONS.items() if d["lhs"] == lhs), 12) for lhs in Zw}
    exact_by_count = sum(1 for t in trees if len(complex_of(t)[1]) <= 14)
    return {"group": N, "derivations": len(trees), "derivations_summed_exactly": exact_by_count,
            "max_probability_difference": diff, "absolute_tilt": divergence,
            "renormalised_weights": {p: round(v, 6) for p, v in renorm.items()},
            "renormalised_sums": sums, "production_factors": {p: round(v, 6) for p, v in Zp.items()},
            "partition_function_project": round(Zw["Project"], 6)}


# ------------------------------------------------------------------------------------- closure across instances
def prism_record(cycles: int):
    """A record of `cycles` cycles with gates p6, and closure faces joining each pair of successive gates into a prism:
    three new couplings (draft to draft, acceptance to acceptance, commit to commit) and three quadrilateral faces."""
    tree = ("p1", [("p3", [("p4", []), ("p6", [])])])
    for _ in range(cycles - 1):
        tree = ("p2", [("p3", [("p4", []), ("p6", [])]), tree])
    edges, faces, ie, ifc = complex_of(tree)
    gates = [i for i in ie if "accepts@%d" % i in ie[i]]
    gates.sort()
    closure_edges, closure_faces = [], []
    for k in range(len(gates) - 1):
        a, b = gates[k], gates[k + 1]
        cd, ca, cc = f"cont_d{k}", f"cont_a{k}", f"cont_c{k}"
        closure_edges += [cd, ca, cc]
        closure_faces += [
            [(f"accepts@{a}", 1), (cc, 1), (f"accepts@{b}", -1), (ca, -1)],
            [(f"keeps@{a}", 1), (cc, 1), (f"keeps@{b}", -1), (cd, -1)],
            [(f"uses@{a}", 1), (ca, 1), (f"uses@{b}", -1), (cd, -1)],
        ]
    return tree, edges, faces, ie, ifc, closure_edges, closure_faces


def eliminate(tree, ie, ifc, closure_edges, closure_faces, N: int):
    """Exact sum by eliminating coupling variables along the derivation tree. Every face is assigned to the lowest
    node whose subtree created all its couplings (closure couplings are created at the root); a node's message is a
    table over its interface: couplings created in its subtree that faces assigned above it still need."""
    w = weights(N)
    created = {}                                       # coupling -> instance
    for i, es in ie.items():
        for e in es:
            created[e] = i
    for e in closure_edges:
        created[e] = 0                                 # the root instance creates the closure couplings
    parent, order, children = {}, [], {}

    def walk(node, idx_iter, par):
        i = next(idx_iter)
        parent[i] = par
        children[i] = []
        if par is not None:
            children[par].append(i)
        for k in node[1]:
            walk(k, idx_iter, i)
        order.append(i)                                # post-order
    walk(tree, itertools.count(), None)

    def ancestors(i):
        out = [i]
        while parent[out[-1]] is not None:
            out.append(parent[out[-1]])
        return out

    def lca(nodes):
        common = set(ancestors(nodes[0]))
        for n in nodes[1:]:
            common &= set(ancestors(n))
        return min(common, key=lambda x: len(ancestors(x)) * -1)   # the deepest common ancestor

    assigned = {i: [] for i in parent}
    for i, fs in ifc.items():
        for f in fs:
            assigned[lca([created[e] for e, _ in f])].append(f)
    for f in closure_faces:
        assigned[lca([created[e] for e, _ in f])].append(f)

    def subtree(i):
        out = {i}
        for c in children[i]:
            out |= subtree(c)
        return out

    messages, widths = {}, []
    for i in order:
        sub = subtree(i)
        local_vars = [e for e, n in created.items() if n == i]
        child_vars = [v for c in children[i] for v in messages[c][0]]
        scope = list(dict.fromkeys(local_vars + child_vars))
        needed_above = set()
        for j, fs in assigned.items():
            if j not in sub:
                for f in fs:
                    needed_above |= {e for e, _ in f}
        interface = [v for v in scope if v in needed_above]
        widths.append(len(scope))
        table = {}
        pos = {v: k for k, v in enumerate(scope)}
        for U in itertools.product(range(N), repeat=len(scope)):
            val = 1.0
            for f in assigned[i]:
                val *= w[sum(s * U[pos[e]] for e, s in f) % N]
            for c in children[i]:
                cv, ct = messages[c]
                val *= ct[tuple(U[pos[v]] for v in cv)]
            key = tuple(U[pos[v]] for v in interface)
            table[key] = table.get(key, 0.0) + val
        messages[i] = (interface, table)
    root = order[-1]
    total = messages[root][1][()]
    n_edges = len(created)
    return total / N ** n_edges, max(widths), max(len(m[0]) for m in messages.values())


def check_closure():
    out = []
    for N, cycles in ((2, 2), (2, 3), (3, 2)):
        tree, edges, faces, ie, ifc, ce, cf = prism_record(cycles)
        all_edges, all_faces = edges + ce, faces + cf
        sf, count = spin_foam(all_edges, all_faces, N)
        elim, scope_width, interface_width = eliminate(tree, ie, ifc, ce, cf, N)
        c0 = fourier(N)[0]
        # the sum as it would be if the closure faces were independent of one another and of the instances
        product = math.prod(spin_foam(ie[i], ifc[i], N)[0] for i in ie if ifc[i]) * c0 ** len(cf)
        zhat_whole = sf / c0 ** len(all_faces)
        zhat_parts = math.prod(spin_foam(ie[i], ifc[i], N)[0] / c0 ** len(ifc[i]) for i in ie if ifc[i])
        bf = brute(all_edges, all_faces, N) if (N ** len(all_edges)) <= 600_000 else None
        out.append({"group": N, "cycles": cycles, "couplings": len(all_edges), "faces": len(all_faces),
                    "spin_foam": sf, "admissible_labellings": count, "elimination": elim,
                    "brute_force": bf, "product_of_parts": product,
                    "elimination_matches": abs(elim - sf) / sf < 1e-12,
                    "brute_matches": None if bf is None else abs(bf - sf) / sf < 1e-9,
                    "brute_relative_difference": None if bf is None else abs(bf - sf) / sf,
                    "product_matches": abs(product - sf) / sf < 1e-12,
                    "zhat_whole": zhat_whole, "zhat_product_of_instances": zhat_parts,
                    "largest_scope": scope_width, "largest_interface": interface_width})
    return out


if __name__ == "__main__":
    rng = random.Random(20261124)
    result = {
        "beta": BETA,
        "a_duality": check_duality(rng),
        "b_factorisation": check_factorisation(rng),
        "b_small_brute_force": check_small_brute(rng),
        "d_tilt": check_tilt(),
        "e_closure": check_closure(),
    }
    (OUT / "p6.json").write_text(json.dumps(result, indent=1), encoding="utf-8")
    print(json.dumps(result, indent=1))
