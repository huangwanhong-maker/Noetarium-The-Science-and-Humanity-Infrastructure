"""P2. A project evolved through three epochs of its environment, by a direct encoding and by a grammar genome, with the
cost of development counted.

The project is a string of modules. Under the contract of an epoch a module is valid when it is wrapped by the
epoch's pair of brackets and its body is at most ten letters; a need (a motif of three letters) is met when a valid
module contains it. Fitness is the share of the epoch's needs met less 0.3 times the share of the string outside
valid modules.

  epoch 1  twelve needs, contract < >
  epoch 2  twelve more needs, contract < >
  epoch 3  'change': the contract becomes [ ] (a shared convention changes in two symbols at once)
           'change-one': the contract becomes [ > (a shared convention changes in one symbol)
           'control': twelve more needs, contract unchanged

Encodings (both start from the same random projects):
  direct      the genome is the string; point mutation, insertion, deletion, copy of a segment
  grammar     S -> module names; module -> O body C; O and C one rule each, shared by every module; body mutation,
              duplication of a module, deletion, a new module, mutation of O or C. This is the form an induction
              returns on a record of modules (the shared rules are the brackets); P2 does not test induction.
Cost of a candidate: its evaluation (the length of its string) plus its development:
  direct 0; grammar-full the whole string; grammar-incremental only the symbols derived again
  (a body: that module; a new or duplicated module: that module; O or C: one symbol per module).
Each epoch has the same budget of cost for every encoding. (mu + lambda) selection with mu = 10, lambda = 40, ties
broken first by length (shorter wins) and then by the tie rule (a child or a parent wins). The direct encoding applies
one or two edits to a child, the grammar one. The incremental cost assumes a cache keyed by content, so that a module
inserted into or deleted from S's list leaves the later modules' developments reusable.

    python p2_evolution.py            writes results/p2.json
Standard library only.
"""
from __future__ import annotations

import json
import random
import statistics
from pathlib import Path

OUT = Path(__file__).resolve().parent / "results"
OUT.mkdir(exist_ok=True)
LETTERS = "abcdef"
BRACKETS = "<>[]()"
CAP = 600
MU, LAMBDA = 10, 40
BUDGET = 600_000
SEEDS = 12


def contract_for(epoch: int, env: str):
    if epoch == 3 and env == "change":
        return ("[", "]")
    if epoch == 3 and env == "change-one":
        return ("[", ">")
    return ("<", ">")


def needs_for(epoch: int, env: str, motifs):
    k = 12 * epoch if env == "control" else 12 * min(epoch, 2)
    return motifs[:k]


def components(s: str, contract, needs):
    """The needs met and the share of the string outside valid modules."""
    o, c = contract
    valid_chars, bodies, i, n = 0, [], 0, len(s)
    while i < n:
        if s[i] == o:
            j = i + 1
            while j < n and s[j] in LETTERS and j - i - 1 < 11:
                j += 1
            if j < n and s[j] == c and 0 < j - i - 1 <= 10:
                bodies.append(s[i + 1:j])
                valid_chars += j - i + 1
                i = j + 1
                continue
        i += 1
    return sum(1 for m in needs if any(m in b for b in bodies)), (n - valid_chars) / max(1, n)


def fitness(s: str, contract, needs):
    o, c = contract
    valid_chars, bodies, i, n = 0, [], 0, len(s)
    while i < n:
        if s[i] == o:
            j = i + 1
            while j < n and s[j] in LETTERS and j - i - 1 < 11:
                j += 1
            if j < n and s[j] == c and 0 < j - i - 1 <= 10:
                bodies.append(s[i + 1:j])
                valid_chars += j - i + 1
                i = j + 1
                continue
        i += 1
    met = sum(1 for m in needs if any(m in b for b in bodies))
    junk = (n - valid_chars) / max(1, n)
    return met / len(needs) - 0.3 * junk


# ---------------------------------------------------------------------------------------------------- encodings
def random_body(rng):
    return [rng.choice(LETTERS) for _ in range(rng.randint(3, 8))]


class Grammar:
    def __init__(self, order, bodies, o="<", c=">"):
        self.order, self.bodies, self.o, self.c = order, bodies, o, c

    def copy(self):
        return Grammar(list(self.order), {k: list(v) for k, v in self.bodies.items()}, self.o, self.c)

    def express(self) -> str:
        return "".join(self.o + "".join(self.bodies[m]) + self.c for m in self.order)[:CAP]

    def mutate(self, rng):
        """Returns the child and the number of symbols its development derives anew."""
        g = self.copy()
        r = rng.random()
        if r < 0.6 and g.order:
            m = rng.choice(g.order)
            body = g.bodies[m]
            op = rng.random()
            if op < 0.5 and body:
                body[rng.randrange(len(body))] = rng.choice(LETTERS)
            elif op < 0.75:
                body.insert(rng.randint(0, len(body)), rng.choice(LETTERS))
            elif len(body) > 1:
                del body[rng.randrange(len(body))]
            # a body used by several modules is derived again at each of its uses
            return g, sum(len(body) + 2 for x in g.order if x == m)
        if r < 0.75 and g.order:                                  # duplication: the copy diverges at once
            m = rng.choice(g.order)
            new = f"m{rng.randrange(10**9)}"
            g.bodies[new] = list(g.bodies[m])
            b = g.bodies[new]
            b[rng.randrange(len(b))] = rng.choice(LETTERS)
            g.order.insert(rng.randint(0, len(g.order)), new)
            return g, len(b) + 2
        if r < 0.85 and len(g.order) > 1:
            del g.order[rng.randrange(len(g.order))]
            return g, 0
        if r < 0.95:
            new = f"m{rng.randrange(10**9)}"
            g.bodies[new] = random_body(rng)
            g.order.insert(rng.randint(0, len(g.order)), new)
            return g, len(g.bodies[new]) + 2
        if rng.random() < 0.5:
            g.o = rng.choice(BRACKETS)
        else:
            g.c = rng.choice(BRACKETS)
        return g, len(g.order)                                    # one symbol of each module


def mutate_direct(s: str, rng) -> str:
    chars = list(s)
    for _ in range(rng.randint(1, 2)):
        r = rng.random()
        alphabet = LETTERS + BRACKETS
        if r < 0.4 and chars:
            chars[rng.randrange(len(chars))] = rng.choice(alphabet)
        elif r < 0.6:
            chars.insert(rng.randint(0, len(chars)), rng.choice(alphabet))
        elif r < 0.8 and len(chars) > 1:
            del chars[rng.randrange(len(chars))]
        elif chars:                                               # copy of a segment, the direct encoding's reuse
            a = rng.randrange(len(chars))
            seg = chars[a:a + rng.randint(2, 12)]
            p = rng.randint(0, len(chars))
            chars[p:p] = seg
    return "".join(chars)[:CAP]


# ---------------------------------------------------------------------------------------------------------- runs
def run(variant: str, env: str, seed: int, tie: str = "child"):
    """tie = 'child': survivors are sorted with the children first, so that a child wins a tie and neutral variants
    enter the population; tie = 'parent': the parents first, so that a parent wins every tie."""
    rng = random.Random(seed * 1000)                          # the same needs and starts in every environment
    letters3 = [a + b + c for a in LETTERS for b in LETTERS for c in LETTERS]
    motifs = rng.sample(letters3, 36)
    start = []
    for _ in range(MU):
        names = [f"s{i}" for i in range(4)]
        start.append(Grammar(names, {n: random_body(rng) for n in names}))
    rng = random.Random(seed * 7919 + {"direct": 0, "grammar-full": 1, "grammar-incremental": 2}[variant])
    pop = [g if variant != "direct" else g.express() for g in start]
    record = {"end_of_epoch": [], "first_after_switch": None, "cost_to_recover_0_8": None, "generations": [],
              "needs_met": [], "needs": [], "junk": [], "length": [], "trajectory": []}
    for epoch in (1, 2, 3):
        contract, needs = contract_for(epoch, env), needs_for(epoch, env, motifs)
        spent = 0

        def phen(x):
            return x if variant == "direct" else x.express()

        scored = []
        for x in pop:                                             # the population is evaluated again under the new epoch
            p = phen(x)
            spent += len(p) + (len(p) if variant == "grammar-full" else 0)
            scored.append((fitness(p, contract, needs), -len(p), x))
        scored.sort(key=lambda t: (t[0], t[1]), reverse=True)
        if epoch == 3:
            record["first_after_switch"] = round(scored[0][0], 4)
        gens = 0
        while spent < BUDGET:
            children = []
            for _ in range(LAMBDA):
                parent = rng.choice(scored[:MU])[2]
                if variant == "direct":
                    child, dev = mutate_direct(parent, rng), 0
                else:
                    child, dev = parent.mutate(rng)
                p = phen(child)
                if variant == "grammar-full":
                    dev = len(p)
                spent += len(p) + dev
                children.append((fitness(p, contract, needs), -len(p), child))
            pool = children + scored if tie == "child" else scored + children
            scored = sorted(pool, key=lambda t: (t[0], t[1]), reverse=True)[:MU]     # a stable sort keeps the first of equals
            gens += 1
            if epoch == 3 and gens % 5 == 0:
                record["trajectory"].append([spent, round(scored[0][0], 4)])
            if epoch == 3 and record["cost_to_recover_0_8"] is None and scored[0][0] >= 0.8:
                record["cost_to_recover_0_8"] = spent
        record["end_of_epoch"].append(round(scored[0][0], 4))
        best = phen(scored[0][2])
        met, junk = components(best, contract, needs)
        record["needs_met"].append(met)
        record["needs"].append(len(needs))
        record["junk"].append(round(junk, 4))
        record["length"].append(len(best))
        record["generations"].append(gens)
        pop = [t[2] for t in scored]
    return record


def summary(values):
    vs = sorted(values)
    return {"median": round(statistics.median(vs), 4), "q1": round(vs[len(vs) // 4], 4), "q3": round(vs[(3 * len(vs)) // 4], 4)}


if __name__ == "__main__":
    out = {"settings": {"mu": MU, "lambda": LAMBDA, "budget_per_epoch": BUDGET, "seeds": SEEDS, "cap": CAP}, "runs": {}, "summary": {}}
    for tie in ("child", "parent"):
      for env in ("change", "change-one", "control"):
        for variant in ("direct", "grammar-full", "grammar-incremental"):
            runs = [run(variant, env, s, tie) for s in range(SEEDS)]
            key = f"{tie}/{env}/{variant}"
            out["runs"][key] = runs
            out["summary"][key] = {
                "end_of_epoch": [summary([r["end_of_epoch"][e] for r in runs]) for e in range(3)],
                "first_after_switch": summary([r["first_after_switch"] for r in runs]),
                "recovered_0_8": sum(1 for r in runs if r["cost_to_recover_0_8"] is not None),
                "median_generations": [statistics.median(r["generations"][e] for r in runs) for e in range(3)],
                "all_needs_met_epoch3": sum(1 for r in runs if r["needs_met"][2] == r["needs"][2]),
                "median_length_epoch3": statistics.median(r["length"][2] for r in runs),
            }
            print(key, json.dumps(out["summary"][key]), flush=True)
    (OUT / "p2.json").write_text(json.dumps(out, indent=1), encoding="utf-8")
