"""P4. An act grammar induced from records of acts, by compression and by merging, judged against a planted grammar.

A record is a two-terminal series-parallel graph of acts, flattened into its series of tokens: an act with the role
that performs it (a person or an agent), or a parallel block of acts, whose order is immaterial. This is the rank-two
case of the typed hyperedge replacement grammars of the design (every production glues at a source and a sink).

The planted grammar, over the tokens
    A ask (person)      D draft (agent)     K check (agent)     P {draft, survey} in parallel (agents)
    M merge (agent)     R review (agent)    C accept (person)   T commit (agent)     N note (agent)
is   Project -> Cycle+ ;  Cycle -> A Work R? C T N? ;  Work -> D K | P M | D,
so that every commit (T) follows immediately on a person's acceptance (C), the guarded pair of the design.

Induction:
  compression  Re-Pair on the training records: the most frequent pair of adjacent symbols becomes a production
               while it occurs at least three times (a gain of m - 2 symbols), giving chunks;
  replay       the prefix-tree automaton of the records, whose language is the training set;
  merging      k-tails: states of the prefix tree with equal sets of futures of length at most k are merged,
               on raw tokens or on chunks, k chosen by the two-part code;
  one state    every state merged: an over-general grammar.
Each automaton is a right-linear stochastic grammar (a state is a nonterminal Q -> x Q' | end), weighted by counts.

    python p4_act_grammar.py          writes results/p4.json
Standard library only.
"""
from __future__ import annotations

import json
import math
import random
import re
from collections import Counter, defaultdict
from pathlib import Path

OUT = Path(__file__).resolve().parent / "results"
OUT.mkdir(exist_ok=True)
TOKENS = "ADKPMRCTN"
PLANTED = re.compile(r"(A(DK|PM|D)R?CTN?)+")
ROLE = {"A": "person", "C": "person", "D": "agent", "K": "agent", "P": "agent", "M": "agent", "R": "agent",
        "T": "agent", "N": "agent"}


# ------------------------------------------------------------------------------------------- the planted grammar
def planted_sample(rng: random.Random) -> str:
    out = []
    while True:
        work = rng.choices(["DK", "PM", "D"], [0.5, 0.3, 0.2])[0]
        out.append("A" + work + ("R" if rng.random() < 0.7 else "") + "CT" + ("N" if rng.random() < 0.5 else ""))
        if rng.random() > 0.6:
            return "".join(out)


def planted_prob(x: str) -> float:
    """Exact probability of a record under the planted grammar (its cycles parse uniquely)."""
    if not PLANTED.fullmatch(x):
        return 0.0
    cycles = re.findall(r"A(?:DK|PM|D)R?CTN?", x)
    p = 1.0
    for i, c in enumerate(cycles):
        w = {"DK": 0.5, "PM": 0.3, "D": 0.2}[c[1:3] if c[1:3] in ("DK", "PM") else "D"]
        p *= w * (0.7 if "R" in c else 0.3) * (0.5 if c.endswith("N") else 0.5)
        p *= 0.6 if i < len(cycles) - 1 else 0.4
    return p


def holds(x: str) -> bool:
    return bool(PLANTED.fullmatch(x))


def guard_kept(x: str) -> bool:
    return all(i > 0 and x[i - 1] == "C" for i, s in enumerate(x) if s == "T")


# ------------------------------------------------------------------------------------------------- compression
def repair(records: list[str], min_count: int = 3):
    """Re-Pair over the corpus; returns the chunked records (lists of symbols) and the chunk productions."""
    seqs = [list(r) for r in records]
    rules: dict[str, tuple[str, str]] = {}
    while True:
        counts = Counter()
        for s in seqs:
            i = 0
            while i < len(s) - 1:
                counts[(s[i], s[i + 1])] += 1
                i += 2 if (i + 2 < len(s) and s[i] == s[i + 1] == s[i + 2]) else 1
        if not counts:
            break
        pair, m = max(counts.items(), key=lambda kv: (kv[1], kv[0]))
        if m < min_count:
            break
        name = f"X{len(rules) + 1}"
        rules[name] = pair
        for k, s in enumerate(seqs):
            out, i = [], 0
            while i < len(s):
                if i < len(s) - 1 and (s[i], s[i + 1]) == pair:
                    out.append(name)
                    i += 2
                else:
                    out.append(s[i])
                    i += 1
            seqs[k] = out
    return seqs, rules


def expand(sym: str, rules) -> str:
    return sym if sym not in rules else expand(rules[sym][0], rules) + expand(rules[sym][1], rules)


# ------------------------------------------------------------------------------------------------- automata
class Automaton:
    """A weighted (possibly nondeterministic) automaton over symbols; each symbol expands to a string of tokens."""

    def __init__(self, sequences, k: int | None, rules=None):
        self.rules = rules or {}
        # prefix tree
        children, ends, counts = [dict()], [0], [Counter()]
        for s in sequences:
            q = 0
            for x in s:
                counts[q][x] += 1
                if x not in children[q]:
                    children[q][x] = len(children)
                    children.append(dict())
                    ends.append(0)
                    counts.append(Counter())
                q = children[q][x]
            ends[q] += 1
        n = len(children)
        if k is None:                                             # replay: the prefix tree itself
            cls = list(range(n))
        elif k == 0:                                              # one state
            cls = [0] * n
        else:
            def tails(q, depth):
                out = set()
                if ends[q]:
                    out.add(("$",))
                if depth == 0:
                    return frozenset(out | {("…",)}) if children[q] else frozenset(out)
                for x, c in children[q].items():
                    for t in tails(c, depth - 1):
                        out.add((x,) + t)
                return frozenset(out)
            keys = {}
            cls = []
            for q in range(n):
                cls.append(keys.setdefault(tails(q, k), len(keys)))
        self.n = max(cls) + 1
        self.start = cls[0]
        self.trans = defaultdict(Counter)                         # state -> (symbol, next) -> count
        self.end = Counter()
        for q in range(n):
            for x, c in children[q].items():
                self.trans[cls[q]][(x, cls[c])] += counts[q][x]
            self.end[cls[q]] += ends[q]

    def out_total(self, q):
        return sum(self.trans[q].values()) + self.end[q]

    def prob(self, x: str) -> float:
        """Forward algorithm over token positions, each symbol consuming its expansion."""
        dp = [defaultdict(float) for _ in range(len(x) + 1)]
        dp[0][self.start] = 1.0
        for i in range(len(x) + 1):
            for q, p in list(dp[i].items()):
                if p == 0:
                    continue
                tot = self.out_total(q)
                for (sym, q2), c in self.trans[q].items():
                    e = expand(sym, self.rules)
                    if x.startswith(e, i):
                        dp[i + len(e)][q2] += p * c / tot
        return sum(p * self.end[q] / self.out_total(q) for q, p in dp[len(x)].items() if self.out_total(q))

    def sample(self, rng: random.Random, cap: int = 200) -> str:
        q, out = self.start, []
        while len(out) < cap:
            items = list(self.trans[q].items()) + [(("$", None), self.end[q])]
            (sym, q2), = rng.choices([it[0] for it in items], [it[1] for it in items])
            if sym == "$":
                break
            out.append(expand(sym, self.rules))
            q = q2
        return "".join(out)

    def parameters(self) -> int:
        return sum(len(self.trans[q]) + (1 if self.end[q] else 0) - 1 for q in range(self.n))

    def model_bits(self, n_records: int) -> float:
        symbols = len(TOKENS) + len(self.rules)
        transitions = sum(len(self.trans[q]) for q in range(self.n))
        rule_bits = len(self.rules) * 2 * math.log2(symbols)
        return transitions * (math.log2(max(2, self.n)) + math.log2(symbols)) + rule_bits + 0.5 * self.parameters() * math.log2(n_records)


def two_part(a: Automaton, train: list[str]) -> float:
    return a.model_bits(len(train)) - sum(math.log2(a.prob(x)) for x in train)


def background(x: str, mean_len: float) -> float:
    q = 1.0 / mean_len
    return (1 - q) ** (len(x) - 1) * q * (1.0 / len(TOKENS)) ** len(x)


def judge(name, prob, sample, train, test, mean_len, rng, samples=20000):
    train_set = set(train)
    covered = [x for x in test if prob(x) > 0]
    n_new = n_holds = n_guard = 0
    gen = own_sum = 0.0
    for _ in range(samples):
        x = sample(rng)
        p, u = prob(x), background(x, mean_len)
        own = p / (p + u) if p + u > 0 else 0.0
        new, ok = x not in train_set, holds(x)
        n_new += new
        n_holds += ok
        n_guard += guard_kept(x)
        own_sum += own
        gen += new * ok * own
    return {
        "grammar": name,
        "test_coverage": round(len(covered) / len(test), 4),
        "test_bits_per_record": round(-sum(math.log2(prob(x)) for x in covered) / len(covered), 3) if covered else None,
        "new": round(n_new / samples, 4), "holds": round(n_holds / samples, 4), "guard_kept": round(n_guard / samples, 4),
        "own_mean": round(own_sum / samples, 4), "generativity": round(gen / samples, 4),
    }


def language_up_to(a: "Automaton", length: int) -> set:
    """Every record of at most `length` tokens that the automaton accepts (its support, ignoring weights)."""
    out = set()

    def walk(q, s):
        if len(s) > length:
            return
        if a.end[q] > 0:
            out.add(s)
        for (sym, q2), _ in a.trans[q].items():
            walk(q2, s + expand(sym, a.rules))
    walk(a.start, "")
    return out


def planted_up_to(length: int) -> set:
    cycles = [w + r + "CT" + n for w in ("ADK", "APM", "AD") for r in ("", "R") for n in ("", "N")]
    out = set()

    def grow(s):
        if s:
            out.add(s)
        for c in cycles:
            if len(s) + len(c) <= length:
                grow(s + c)
    grow("")
    return out


if __name__ == "__main__":
    rng = random.Random(2026)
    train = [planted_sample(rng) for _ in range(40)]
    test = [planted_sample(rng) for _ in range(200)]
    mean_len = sum(map(len, train)) / len(train)
    chunked, rules = repair(train)
    assert all("".join(expand(s, rules) for s in c) == r for c, r in zip(chunked, train))   # compression replays exactly
    dial = {}                                                     # compression stopped at three thresholds
    for mc in (3, 10, 30):
        c_mc, r_mc = repair(train, mc)
        assert all("".join(expand(s, r_mc) for s in c) == r for c, r in zip(c_mc, train))
        dial[mc] = (c_mc, r_mc)

    candidates = {}
    for k in (1, 2, 3, 4):
        candidates[f"raw-{k}"] = Automaton([list(r) for r in train], k)
        for mc, (c_mc, r_mc) in dial.items():
            candidates[f"chunk{mc}-{k}"] = Automaton(c_mc, k, r_mc)
    codes = {name: round(two_part(a, train), 1) for name, a in candidates.items()}
    best_raw = min((n for n in codes if n.startswith("raw")), key=codes.get)
    best_chunk = min((n for n in codes if n.startswith("chunk3-")), key=codes.get)
    best_dial = {mc: min((n for n in codes if n.startswith(f"chunk{mc}-")), key=codes.get) for mc in dial}
    replay = Automaton(chunked, None, rules)
    one = Automaton([list(r) for r in train], 0)
    assert all(replay.prob(x) > 0 for x in train) and abs(sum(replay.prob(x) for x in set(train)) - 1) < 1e-9

    results = []
    runs = [("replay", replay), (f"merged raw ({best_raw})", candidates[best_raw])]
    runs += [(f"merged chunks, threshold {mc} ({best_dial[mc]})", candidates[best_dial[mc]]) for mc in (3, 10, 30)]
    runs += [("one state", one)]
    for name, a in runs:
        r = judge(name, a.prob, a.sample, train, test, mean_len, random.Random(5))
        r["two_part_bits"] = round(two_part(a, train), 1)
        r["states"] = a.n
        results.append(r)
    planted = judge("planted", planted_prob, planted_sample, train, test, mean_len, random.Random(5))
    planted["two_part_bits"] = None
    results.append(planted)
    merged_language = language_up_to(candidates[best_raw], 14)
    planted_language = planted_up_to(14)
    out = {
        "language_check_length": 14,
        "language_merged_records": len(merged_language),
        "language_planted_records": len(planted_language),
        "language_equal": merged_language == planted_language,
        "train": len(train), "test": len(test), "mean_length": round(mean_len, 2),
        "distinct_train": len(set(train)),
        "test_unseen": round(sum(x not in set(train) for x in test) / len(test), 4),
        "chunks": {k: expand(k, rules) for k in rules},
        "guard_is_chunk": any(expand(k, rules) == "CT" for k in rules),
        "two_part_bits_by_candidate": codes, "best_raw": best_raw, "best_chunk": best_chunk, "best_dial": {str(k): v for k, v in best_dial.items()},
        "chunks_by_threshold": {str(mc): {k: expand(k, r) for k in r} for mc, (_, r) in dial.items()},
        "results": results,
    }
    (OUT / "p4.json").write_text(json.dumps(out, indent=1), encoding="utf-8")
    print(json.dumps({k: v for k, v in out.items() if k != "results"}, indent=1))
    for r in results:
        print(r)
