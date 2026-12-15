"""P1. Exact checks of three formal claims of the design (stochastic grammars as genomes).

  a. The debt bound: for two weightings of one grammar, the relative entropy between the distributions over
     manifestations (yields) never exceeds that between the distributions over histories (derivations), and equal
     manifestations can hide unequal histories.
  b. The cost of development: under uniform choice of the mutated rule, the expected number of phenotype symbols
     to be derived again is (1/|R|) * sum over leaves of the number of distinct rules on the leaf's path, which is
     at least N * dbar / |R|; checked against an incremental implementation, for a modular and a maximally shared
     grammar of the same phenotype size.
  c. Reserved acts: operators that leave the guarded pair (a reserved hole followed by the act it guards) untouched
     keep the guard in every derivation of every evolved grammar; unrestricted operators lose it.

    python p1_exact.py            writes results/p1.json
Standard library only. Every draw is from random.Random with a stated seed.
"""
from __future__ import annotations

import json
import math
import random
from collections import defaultdict
from pathlib import Path

OUT = Path(__file__).resolve().parent / "results"
OUT.mkdir(exist_ok=True)


# ---------------------------------------------------------------------------------------------------- a. debt bound
def random_acyclic_grammar(rng: random.Random, k: int = 4):
    """Nonterminals 0..k-1; a rule of i may call only nonterminals of larger index, so the language is finite."""
    rules = {}
    for i in range(k):
        options = []
        for _ in range(rng.randint(2, 3)):
            rhs = []
            for _ in range(rng.randint(1, 2)):
                if i < k - 1 and rng.random() < 0.5:
                    rhs.append(rng.randint(i + 1, k - 1))
                else:
                    rhs.append(rng.choice("ab"))
            options.append(tuple(rhs))
        rules[i] = options
    return rules


def count_derivations(rules, symbol, memo=None):
    memo = {} if memo is None else memo
    if isinstance(symbol, str):
        return 1
    if symbol not in memo:
        total = 0
        for rhs in rules[symbol]:
            n = 1
            for s in rhs:
                n *= count_derivations(rules, s, memo)
            total += n
        memo[symbol] = total
    return memo[symbol]


def dirichlet(rng: random.Random, n: int):
    xs = [rng.gammavariate(1.0, 1.0) for _ in range(n)]
    s = sum(xs)
    return [x / s for x in xs]


def derivations(rules, weights, symbol):
    """All derivations of a symbol: list of (tree, yield, probability). A tree is (nonterminal, rule index, children)."""
    if isinstance(symbol, str):
        return [(symbol, symbol, 1.0)]
    out = []
    for j, rhs in enumerate(rules[symbol]):
        partial = [((), "", weights[symbol][j])]
        for s in rhs:
            partial = [(kids + (t,), y + yy, p * pp) for kids, y, p in partial for t, yy, pp in derivations(rules, weights, s)]
        out += [((symbol, j, kids), y, p) for kids, y, p in partial]
    return out


def kl(p: dict, q: dict) -> float:
    return sum(pv * math.log(pv / q[k]) for k, pv in p.items() if pv > 0)


def check_debt_bound(trials: int = 2000, seed: int = 20261123):
    rng = random.Random(seed)
    worst_gap, strict, equal_yield_unequal_tree, ambiguous = 0.0, 0, 0, 0
    for _ in range(trials):
        rules = random_acyclic_grammar(rng)
        while count_derivations(rules, 0) > 4000:              # small enough to enumerate every history
            rules = random_acyclic_grammar(rng)
        w1 = {i: dirichlet(rng, len(r)) for i, r in rules.items()}
        w2 = {i: dirichlet(rng, len(r)) for i, r in rules.items()}
        d1, d2 = derivations(rules, w1, 0), derivations(rules, w2, 0)
        t1 = {repr(t): p for t, _, p in d1}
        t2 = {repr(t): p for t, _, p in d2}
        y1, y2 = defaultdict(float), defaultdict(float)
        for _, y, p in d1:
            y1[y] += p
        for _, y, p in d2:
            y2[y] += p
        assert abs(sum(t1.values()) - 1) < 1e-12 and abs(sum(t2.values()) - 1) < 1e-12
        dt, dy = kl(t1, t2), kl(y1, y2)
        worst_gap = max(worst_gap, dy - dt)
        if len(y1) < len(t1):
            ambiguous += 1
        if dy < dt - 1e-12:
            strict += 1
    # an explicit case: two histories, one manifestation
    rules = {0: [(1,), (2,)], 1: [("a",)], 2: [("a",)]}
    w1 = {0: [0.9, 0.1], 1: [1.0], 2: [1.0]}
    w2 = {0: [0.1, 0.9], 1: [1.0], 2: [1.0]}
    d1, d2 = derivations(rules, w1, 0), derivations(rules, w2, 0)
    dt_ex = kl({repr(t): p for t, _, p in d1}, {repr(t): p for t, _, p in d2})
    dy_ex = kl({"a": 1.0}, {"a": 1.0})
    return {
        "trials": trials,
        "seed": seed,
        "max_manifestation_minus_history": worst_gap,
        "bound_holds": worst_gap <= 1e-12,
        "ambiguous_grammars": ambiguous,
        "strictly_smaller": strict,
        "example_history_divergence_nats": round(dt_ex, 6),
        "example_manifestation_divergence_nats": dy_ex,
    }


# --------------------------------------------------------------------------------------------- b. cost of development
def expand(rules, symbol, path=()):
    """Deterministic derivation. Returns the leaves, each with the list of (rule name, node address) on its path."""
    if symbol not in rules:
        return [(symbol, [])]
    out = []
    for i, s in enumerate(rules[symbol]):
        for leaf, trail in expand(rules, s, path + (i,)):
            out.append((leaf, [(symbol, path)] + trail))
    return out


def formula_cost(rules):
    leaves = expand(rules, "S")
    n = len(leaves)
    distinct = [len({name for name, _ in trail}) for _, trail in leaves]
    expected = sum(distinct) / len(rules)
    return n, expected, sum(distinct) / n


class Incremental:
    """Expression with a cache keyed by (node address, nonterminal, the version of every rule beneath it)."""

    def __init__(self, rules):
        self.rules = {k: list(v) for k, v in rules.items()}
        self.version = {k: 0 for k in rules}
        self.cache = {}
        self.sigs = {}

    def signature(self, symbol):
        if symbol not in self.sigs:
            self.sigs[symbol] = self._signature(symbol)
        return self.sigs[symbol]

    def _signature(self, symbol, seen=None):
        if symbol not in self.rules:
            return ()
        seen = set() if seen is None else seen
        if symbol in seen:
            return ()
        seen.add(symbol)
        sig = [(symbol, self.version[symbol])]
        for s in self.rules[symbol]:
            sig += list(self._signature(s, seen))
        return tuple(sorted(set(sig)))

    def express(self, symbol="S", path=()):
        """Returns (yield, symbols derived anew)."""
        if symbol not in self.rules:
            return symbol, 0
        key = (path, symbol, self.signature(symbol))
        if key in self.cache:
            return self.cache[key], 0
        parts, fresh, below = [], 0, 0
        for i, s in enumerate(self.rules[symbol]):
            y, f = self.express(s, path + (i,))
            parts.append(y)
            below += f
            if s not in self.rules:
                fresh += 1                                    # a terminal written at this node
        y = "".join(parts)
        self.cache[key] = y
        return y, fresh + below

    def mutate(self, rng, name):
        rhs = self.rules[name]
        positions = [i for i, s in enumerate(rhs) if s not in self.rules]
        if positions:                                         # change one terminal of the rule; its shape is kept
            i = rng.choice(positions)
            rhs[i] = rng.choice([c for c in "abcdefgh" if c != rhs[i]])
        self.version[name] += 1
        self.sigs = {}


def modular_grammar(modules=32, width=16):
    rules = {"S": [f"M{i}" for i in range(modules)]}
    for i in range(modules):
        rules[f"M{i}"] = [f"P{i}", f"Q{i}"]
        rules[f"P{i}"] = ["a"] * (width // 2)
        rules[f"Q{i}"] = ["b"] * (width // 2)
    return rules


def shared_grammar(depth=8):
    """The most compact grammar of a string of 2**(depth+1) symbols: X_k -> X_{k-1} X_{k-1}, each level with a terminal mark."""
    rules = {"S": ["X0", "X0"]}
    for k in range(depth - 1):
        rules[f"X{k}"] = [f"X{k+1}", f"X{k+1}"]
    rules[f"X{depth-1}"] = ["a", "b"]
    return rules


def check_cost(trials: int = 400, seed: int = 11):
    rng = random.Random(seed)
    out = {}
    for label, rules in (("modular", modular_grammar()), ("shared", shared_grammar())):
        n, expected, dbar = formula_cost(rules)
        mutable = [k for k, v in rules.items() if any(s not in rules for s in v)]
        # The formula counts every rule; only rules with a terminal can be mutated in this operator, so the
        # measured cost is compared with the formula restricted to those rules.
        leaves = expand(rules, "S")
        restricted = sum(len({name for name, _ in trail} & set(mutable)) for _, trail in leaves) / len(mutable)
        measured = []
        for _ in range(trials):
            inc = Incremental(rules)
            y0, f0 = inc.express()
            assert len(y0) == n and f0 == n
            inc.mutate(rng, rng.choice(mutable))
            _, f1 = inc.express()
            measured.append(f1)
        out[label] = {
            "rules": len(rules),
            "grammar_size": sum(len(v) for v in rules.values()),
            "phenotype_size": n,
            "mean_distinct_rules_per_path": round(dbar, 4),
            "formula_expected_cost_all_rules": round(expected, 4),
            "lower_bound_n_over_rules": round(n / len(rules), 4),
            "formula_expected_cost_mutable_rules": round(restricted, 4),
            "measured_mean_cost": round(sum(measured) / trials, 4),
            "measured_fraction_of_phenotype": round(sum(measured) / trials / n, 4),
        }
        assert expected >= n / len(rules) - 1e-9
    return out


# ------------------------------------------------------------------------------------------------ c. reserved acts
HOLE, ACT = "?accept", "commit"


def guarded_start(rng: random.Random):
    """A small grammar of a process: work, review, then the guarded pair (a person's acceptance, then the commit)."""
    return {
        "S": ["Work", "Work", "Close"],
        "Work": ["draft", "check"],
        "Close": ["review", "G"],
        "G": [HOLE, ACT],                                   # the guarded pair, locked
    }


TERMINALS = ["draft", "check", "review", "test", "revise", "note", ACT, HOLE]


def operate(rng: random.Random, rules: dict, restricted: bool):
    rules = {k: list(v) for k, v in rules.items()}
    names = [k for k in rules if not (restricted and k == "G")]
    name = rng.choice(names)
    rhs = rules[name]
    op = rng.choice(["point", "insert", "delete", "duplicate", "transfer"])
    pool = [t for t in TERMINALS if not (restricted and t in (HOLE, ACT))] + [k for k in rules if k != "S"]
    if op == "point" and rhs:
        rhs[rng.randrange(len(rhs))] = rng.choice(pool)
    elif op == "insert":
        rhs.insert(rng.randint(0, len(rhs)), rng.choice(pool))
    elif op == "delete" and len(rhs) > 1:
        del rhs[rng.randrange(len(rhs))]
    elif op == "duplicate" and name != "S":
        new = f"{name}'{rng.randrange(10**6)}"
        rules[new] = list(rhs)
        rules["S"].insert(rng.randint(0, len(rules["S"])), new)
    elif op == "transfer":                                   # a rule taken from the archive of another lineage
        rhs.append(rng.choice(["note", "test", "revise"] + ([] if restricted else [ACT])))
    if restricted:                                           # the operators of the restricted set never break the pair
        assert rules["G"] == [HOLE, ACT]
    return rules


def flatten(rules, symbol="S", limit=400):
    """The word a deterministic grammar derives, expanded leftmost; a derivation that a cycle makes longer than the
    limit is cut there (the cut word is still checked for the guard)."""
    out, stack, steps = [], [symbol], 0
    while stack and len(out) < limit and steps < 20 * limit:
        steps += 1
        s = stack.pop()
        if s in rules:
            if len(stack) > limit:
                break
            stack.extend(reversed(rules[s]))
        else:
            out.append(s)
    return out


def guard_kept(word):
    return all(i > 0 and word[i - 1] == HOLE for i, s in enumerate(word) if s == ACT)


def check_reserved(lineages: int = 500, steps: int = 40, seed: int = 7):
    out = {}
    for restricted in (True, False):
        rng = random.Random(seed)
        broken, words, first = 0, 0, []
        for _ in range(lineages):
            rules = guarded_start(rng)
            first_break = None
            for step in range(1, steps + 1):
                rules = operate(rng, rules, restricted)
                word = flatten(rules)
                words += 1
                if not guard_kept(word):
                    broken += 1
                    if first_break is None:
                        first_break = step
            if first_break is not None:
                first.append(first_break)
        first.sort()
        out["restricted" if restricted else "unrestricted"] = {
            "lineages": lineages,
            "steps": steps,
            "derivations_checked": words,
            "derivations_with_an_unguarded_act": broken,
            "lineages_with_an_unguarded_act": len(first),
            "first_unguarded_median": first[len(first) // 2] if first else None,
            "first_unguarded_quartiles": [first[len(first) // 4], first[(3 * len(first)) // 4]] if first else None,
        }
    return out


if __name__ == "__main__":
    result = {"a_debt_bound": check_debt_bound(), "b_cost": check_cost(), "c_reserved": check_reserved()}
    (OUT / "p1.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps(result, indent=2))
