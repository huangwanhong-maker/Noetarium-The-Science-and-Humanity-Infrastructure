"""PB2. Checks of the propositions of the companion paper.

  a. Lifetime with an exterior carrier. A production held by a lineage and copied into a carrier: each generation a
     held production is expressed and then lost by the lineage with probability l; the carrier's copy survives the
     generation with probability a; a production not held while the copy survives is taken up again at the start of a
     generation with probability u (and is then expressed that generation). The expected number of generations in
     which it is expressed, from held and copied, is
        V(l, a, u) = (1 - a(1-l)) (1 - a(1-u)) / ( l (1-a) (1 - a(1-l)(1-u)) ).
     Checked against 200,000 simulated lifetimes at each of 27 settings, and on a grid: V >= 1/l, with equality
     exactly when a = 0 or u = 0; V increasing in a and in u; V <= 1/l + a/(1-a), with equality at u = 1.
  b. Positive and negative transfer. For random practices and held sets of transitions over the 20 transitions of the
     companion's practices: adding transitions allowed by a source's practice never shrinks the receiver's valid
     language and may enlarge its invalid language; removing transitions refused by a source never enlarges the
     invalid language, and leaves the receiver's held allowed transitions intact exactly when the receiver's held
     allowed transitions are allowed by the source (languages compared on all records up to 9 events).
  c. Recognition-following power, E' = (1 - eta) E + eta E o (S E) / <E, S E>.
     c1. Strict self-recognition (s_kk > s_lk for l != k): every concentration on one population is asymptotically
         stable; started within 0.05 of a vertex, the map returns to it (1,000 random matrices, eta in {1, 0.1}; a
         start that leaves is reported with the resident's and the strongest invader's recognition by the resident's
         norm, and started again within 0.01), and
         the transversal multipliers (1 - eta) + eta s_lk / s_kk lie below 1.
     c2. Exclusive recognition (s_kl = 0 for k != l): the population with the largest E_k(0) s_kk takes all power
         (1,000 random instances, eta in {1, 0.1}).
     c3. The companion's recognition matrix of single-cycle needs: the map from equal power concentrates on the
         population the agent simulation found.
     c4. Appeal: with perfect self-recognition, a refused record appealed to a second evaluator chosen uniformly
         leaves every vertex stable (its multipliers stay below 1); a cap c on every share leaves at least ceil(1/c)
         populations holding power.

    python pb_checks.py          writes results/pb_checks.json
Standard library only.
"""
from __future__ import annotations

import itertools
import json
import math
import random
from pathlib import Path

import pb_ecosystem as pe

OUT = Path(__file__).resolve().parent / "results"


def V(l, a, u):
    return (1 - a * (1 - l)) * (1 - a * (1 - u)) / (l * (1 - a) * (1 - a * (1 - l) * (1 - u)))


def simulate_lifetime(l, a, u, rng):
    held, copy, expressed = True, True, 0
    while held or copy:
        if not held and copy and rng.random() < u:
            held = True
        if held:
            expressed += 1
            if rng.random() < l:
                held = False
        if copy and rng.random() >= a:
            copy = False
    return expressed


def check_lifetime():
    rng = random.Random(41)
    rows, worst = [], 0.0
    for l, a, u in itertools.product([0.1, 0.3, 0.6], [0.0, 0.5, 0.9], [0.0, 0.3, 1.0]):
        n = 200_000
        xs = [simulate_lifetime(l, a, u, rng) for _ in range(n)]
        mean = sum(xs) / n
        sd = math.sqrt(sum((x - mean) ** 2 for x in xs) / (n - 1))
        z = (mean - V(l, a, u)) / (sd / math.sqrt(n))
        worst = max(worst, abs(z))
        rows.append({"l": l, "a": a, "u": u, "formula": V(l, a, u), "simulated": mean, "z": z})
    grid_ok = {"at_least_1_over_l": True, "equality_iff_a0_or_u0": True, "increasing_in_a": True,
               "increasing_in_u": True, "bound_u1": True, "equality_at_u1": True}
    ls = [i / 20 for i in range(1, 20)]
    as_ = [i / 20 for i in range(0, 20)]
    us = [i / 20 for i in range(0, 21)]
    for l in ls:
        for a in as_:
            for j, u in enumerate(us):
                v = V(l, a, u)
                if v < 1 / l - 1e-12:
                    grid_ok["at_least_1_over_l"] = False
                eq = abs(v - 1 / l) < 1e-12
                if eq != (a == 0 or u == 0):
                    grid_ok["equality_iff_a0_or_u0"] = False
                if j > 0 and a > 0 and v <= V(l, a, us[j - 1]) - 1e-12:
                    grid_ok["increasing_in_u"] = False
                if v > 1 / l + a / (1 - a) + 1e-9:
                    grid_ok["bound_u1"] = False
            if abs(V(l, a, 1.0) - (1 / l + a / (1 - a))) > 1e-9:
                grid_ok["equality_at_u1"] = False
        for u in us:
            for i in range(1, len(as_)):
                if u > 0 and V(l, as_[i], u) <= V(l, as_[i - 1], u):
                    grid_ok["increasing_in_a"] = False
    return {"settings": len(rows), "lifetimes_each": 200_000, "max_abs_z": worst, "rows": rows, "grid": grid_ok}


def language(bigrams, n):
    """Records (strings over the kinds) of at most n events whose every transition, with start and end, is in the set."""
    adj = {}
    for x, y in bigrams:
        adj.setdefault(x, []).append(y)
    out, frontier = set(), [("", pe.START)]
    for _ in range(n + 1):
        nxt = []
        for s, last in frontier:
            for y in adj.get(last, []):
                if y == pe.END:
                    out.add(s)
                elif len(s) < n:
                    nxt.append((s + y, y))
        frontier = nxt
    return out


def check_transfer(trials=400, n=9):
    rng = random.Random(43)
    U = pe.U_ALL
    pos_ok = neg_ok = cond_ok = True
    pos_grew_invalid = neg_harm = 0
    for _ in range(trials):
        pk = frozenset(b for b in U if rng.random() < 0.6)
        pl = frozenset(b for b in U if rng.random() < 0.6)
        H = frozenset(b for b in U if rng.random() < 0.6)
        X = frozenset(b for b in pl if rng.random() < 0.5)                 # positive: allowed by the source
        Y = frozenset(b for b in H if b not in pl and rng.random() < 0.7)   # negative: refused by the source
        L_H = language(H, n)
        L_pk = language(pk, n)
        valid, invalid = L_H & L_pk, L_H - L_pk
        L_pos = language(H | X, n)
        if not (valid <= (L_pos & L_pk)):
            pos_ok = False
        pos_grew_invalid += len((L_pos - L_pk) - invalid) > 0
        L_neg = language(H - Y, n)
        if not ((L_neg - L_pk) <= invalid):
            neg_ok = False
        kept = (H & pk) <= (H - Y)
        harm = len(Y & pk) > 0
        neg_harm += harm
        Yw = frozenset(b for b in H if b not in pl)                         # the worst case: every refusal
        if (((H & pk) <= (H - Yw)) != ((H & pk) <= pl)):
            cond_ok = False
        if kept == harm:
            cond_ok = False
    return {"trials": trials, "max_events": n, "positive_never_shrinks_valid": pos_ok,
            "positive_enlarged_invalid_in": pos_grew_invalid, "negative_never_enlarges_invalid": neg_ok,
            "negative_removed_allowed_in": neg_harm, "harmless_iff_held_allowed_within_source": cond_ok}


def step(E, S, eta, appeal=0.0):
    K = len(E)
    q = []
    for k in range(K):
        tot = 0.0
        for l in range(K):
            s = S[k][l]
            if appeal > 0:
                others = [S[k][m] for m in range(K) if m != l]
                s = s + (1 - s) * appeal * sum(others) / len(others)
            tot += E[l] * s
        q.append(tot)
    mean = sum(E[k] * q[k] for k in range(K))
    if mean <= 0:
        return E
    return [(1 - eta) * E[k] + eta * E[k] * q[k] / mean for k in range(K)]


def iterate(E, S, eta, steps, appeal=0.0):
    for _ in range(steps):
        E = step(E, S, eta, appeal)
    return E


def check_power():
    rng = random.Random(47)
    K = 5
    c1 = {"instances": 0, "returned": 0, "max_multiplier": 0.0}
    for _ in range(1000):
        S = [[rng.uniform(0.0, 0.95) for _ in range(K)] for _ in range(K)]
        for k in range(K):
            S[k][k] = rng.uniform(0.96, 1.0)
            for l in range(K):
                if l != k:
                    S[l][k] = min(S[l][k], S[k][k] - 0.01)
        for eta in (1.0, 0.1):
            k = rng.randrange(K)
            E = [rng.random() for _ in range(K)]
            E = [x * 0.05 / (sum(E) - E[k]) if i != k else 0.0 for i, x in enumerate(E)]
            E[k] = 1 - sum(E)
            E0 = list(E)
            E = iterate(E, S, eta, 20_000)
            c1["instances"] += 1
            c1["returned"] += E[k] > 0.999
            if E[k] <= 0.999:
                closer = [x * 0.2 if i != k else 0.0 for i, x in enumerate(E0)]
                closer[k] = 1 - sum(closer)
                F = iterate(closer, S, eta, 20_000)
                c1.setdefault("exceptions", []).append({
                    "eta": eta, "vertex": k, "went_to": max(range(K), key=lambda i: E[i]),
                    "resident_self": S[k][k], "largest_invader": max(S[l][k] for l in range(K) if l != k),
                    "returns_from_within_0.01": F[k] > 0.999})
            for l in range(K):
                if l != k:
                    c1["max_multiplier"] = max(c1["max_multiplier"], (1 - eta) + eta * S[l][k] / S[k][k])
    c2 = {"instances": 0, "predicted": 0}
    for _ in range(1000):
        s = [rng.uniform(0.2, 1.0) for _ in range(K)]
        S = [[s[k] if k == l else 0.0 for l in range(K)] for k in range(K)]
        E = [rng.random() for _ in range(K)]
        E = [x / sum(E) for x in E]
        win = max(range(K), key=lambda i: E[i] * s[i])
        for eta in (1.0, 0.1):
            F = iterate(E, S, eta, 4000)
            c2["instances"] += 1
            c2["predicted"] += F[win] > 0.999
    S = [[sum(pe.holds_under(n, pe.PRAC[(1, l)]) for n in sorted(pe.NEEDS[(1, k)])) / len(pe.NEEDS[(1, k)])
          for l in range(K)] for k in range(K)]
    E = iterate([1 / K] * K, S, 0.1, 5000)
    c3 = {"matrix": S, "power_after": E, "winner": max(range(K), key=lambda i: E[i])}
    # c4: appeal at a vertex with perfect self-recognition: multipliers (1 - eta) + eta * payoff_l / payoff_k
    c4 = {"instances": 0, "vertex_stable": 0, "max_multiplier": 0.0}
    for _ in range(1000):
        S = [[rng.uniform(0.0, 0.99) for _ in range(K)] for _ in range(K)]
        for k in range(K):
            S[k][k] = 1.0
        alpha, eta = rng.uniform(0.1, 1.0), rng.choice([1.0, 0.1])
        k = rng.randrange(K)
        E = [1.0 if i == k else 0.0 for i in range(K)]
        q = []
        for m in range(K):
            s = S[m][k]
            others = [S[m][j] for j in range(K) if j != k]
            q.append(s + (1 - s) * alpha * sum(others) / len(others))
        mult = max((1 - eta) + eta * q[l] / q[k] for l in range(K) if l != k)
        c4["instances"] += 1
        c4["vertex_stable"] += mult < 1
        c4["max_multiplier"] = max(c4["max_multiplier"], mult)
        # the map itself, with appeals, from a start within 0.01 of the concentration
        start = [rng.random() for _ in range(K)]
        start = [x * 0.01 / (sum(start) - start[k]) if i != k else 0.0 for i, x in enumerate(start)]
        start[k] = 1 - sum(start)
        F, n = start, 0
        while F[k] <= 0.999 and n < 50_000:
            F = step(F, S, eta, alpha)
            n += 1
        c4["returned"] = c4.get("returned", 0) + (F[k] > 0.999)
        c4["max_steps"] = max(c4.get("max_steps", 0), n)
    capped = [pe.cap_project([0.9, 0.05, 0.03, 0.01, 0.01], c) for c in (0.4, 0.25, 0.5)]
    c4["cap"] = [{"cap": c, "shares": [round(x, 6) for x in E], "holding": sum(1 for x in E if x > 1e-9),
                  "at_least": math.ceil(1 / c)} for c, E in zip((0.4, 0.25, 0.5), capped)]
    return {"c1": c1, "c2": c2, "c3": c3, "c4": c4}


if __name__ == "__main__":
    out = {"lifetime": check_lifetime(), "transfer": check_transfer(), "power": check_power()}
    (OUT / "pb_checks.json").write_text(json.dumps(out, indent=1), encoding="utf-8")
    lt = out["lifetime"]
    print("lifetime: max |z|", round(lt["max_abs_z"], 3), lt["grid"])
    print("transfer:", out["transfer"])
    pw = out["power"]
    print("c1", pw["c1"], "\nc2", pw["c2"], "\nc3 winner", pw["c3"]["winner"], [round(x, 4) for x in pw["c3"]["power_after"]],
          "\nc4", {k: v for k, v in pw["c4"].items() if k != "cap"}, pw["c4"]["cap"])
