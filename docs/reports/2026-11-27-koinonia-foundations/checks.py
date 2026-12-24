"""Checks the paper's propositions on constructed instances, against Koinonia's own books.

The league's books are kept by the work's own code: `applications/koinonia/koinonia/circulation.py`, whose `may_serve` reads the
gate when an agent offers and whose `plan` keeps the books once a round (repayment or a new debt for each service of the round,
set-off, clearing of cycles of three or more, assignment), each unit of debt used once and only debts active before the round's own
entries taking part. This script gives that code a minimal society (a league with its commitments, the arrangement in force and the
round's services), applies the plan's acts as thesmos's fold applies them (commit: a new active debt; deliver: the debt presented, out
of every gate; accept: discharged; release: released; assign: the creditor changed), and checks:

  P-circle      the stall of bilateral credit in a circle of wants, with the bound L - 1 + m;
  P-clearing    net positions under clearing, and the end of repeated clearing;
  P-assignment  an assignment: every net position kept, b(c,x), b(y,c) down by one, b(y,x) up by one, one unit fewer;
  P-transient   the transience of debt on a closed path under cleared credit, under its hypotheses, and three instances in
                which a hypothesis fails and the conclusion fails with it;
  P-chain       the accumulation of debt on an open chain under credit and cleared credit, and under transferable credit the
                debts of the downstream to the upstream that no gate on the chain reads;
  P-novation    set-off and novation on random obligations, and the instance in which novation before set-off makes a party
                owe itself;
  P-revocation  exposure after a revocation, with and without delay;
  P-origin      counts by origin, part (c);
  P-holdings    the verdict of the resolution of access independent of the declared order of the norms;

and, for the second pass, the abstract statements of the redesign's propositions on constructed models of their definitions:

  P-hosts          charges across hosts under reserving children, and the counterexample without them;
  P-declared       declared kinds add no effect: a chronicle and the chronicle of its reducts pass through the same states;
  P-taking         exclusive taking of a work item;
  P-concentration  concentration read by origin, under declared and undeclared control;
  P-capture        one captured reader under pooling by union, parts (a) to (d).

    python checks.py            # prints a summary; exit 1 on any failure
    python checks.py --json     # writes checks.json, which values.py reads

Every instance is constructed or drawn from a seeded stream, so the counts are the same at every run.
"""
from __future__ import annotations

import itertools
import json
import random
import sys
from fractions import Fraction
from math import ceil
from pathlib import Path
from types import SimpleNamespace

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(ROOT / "applications" / "koinonia")]

from koinonia import circulation as C  # noqa: E402  (the work's own books)

FAILURES: list[str] = []
COUNTS: dict[str, int] = {}


def expect(ok: bool, what: str) -> None:
    if not ok:
        FAILURES.append(what)


def count(key: str, n: int = 1) -> None:
    COUNTS[key] = COUNTS.get(key, 0) + n


# ---- a minimal society for the work's books ---------------------------------------------------------------------------------------
class Books:
    """A league's books as Koinonia keeps them, driven round by round with declared offers."""

    def __init__(self, regime: str, debts: list[tuple[str, str]] | None = None, limit: int | None = None):
        self.limit = C.LIMIT if limit is None else limit  # the declared limit L, set in the work's module while its code runs
        self.league = SimpleNamespace(name="league", preset="first-league", record=[], state={"commitments": [], "compacts": []})
        self.s = SimpleNamespace(communities={"league": self.league}, turn=0,
                                 work=SimpleNamespace(regime=regime, services={}, withheld={}, withheld_at={}))
        self.serial = 0
        self.entered: dict[str, int] = {}   # debt id -> round it was entered
        self.closed: dict[str, int] = {}    # debt id -> round it left every gate (presented, released)
        self.assignments = 0
        for debtor, creditor in debts or []:
            self._commit(debtor, creditor, 0)

    # the fold's semantics for the acts the plan makes
    def _commit(self, debtor: str, creditor: str, turn: int, ident: str | None = None) -> None:
        self.serial += 1
        ident = ident or f"d{self.serial}"
        self.league.state["commitments"].append({"id": ident, "debtor": debtor, "creditor": creditor, "matter": "service", "status": "active"})
        self.entered[ident] = turn

    def _find(self, ident: str) -> dict:
        return next(c for c in self.league.state["commitments"] if c["id"] == ident)

    def apply(self, community: str, act: dict) -> None:
        k, f = act["kind"], act["fields"]
        if k == "commit":
            self._commit(community, f["to"], self.s.turn, f["id"])
            return
        c = self._find(f["id"])
        if k == "deliver":
            assert c["debtor"] == community and c["status"] in ("active", "presented")
            c["status"] = "presented"
            self.closed.setdefault(c["id"], self.s.turn)
        elif k == "accept":
            assert c["creditor"] == community and c["status"] == "presented"
            c["status"] = "discharged"
        elif k == "release":
            assert c["creditor"] == community and c["status"] in ("active", "presented")
            c["status"] = "released"
            self.closed.setdefault(c["id"], self.s.turn)
        elif k == "assign":
            assert c["creditor"] == community and c["status"] in ("active", "presented")
            c["creditor"] = f["to"]
            self.assignments += 1
        else:
            raise ValueError(k)

    # positions read from the active debts, as the gates read them
    def active(self) -> list[dict]:
        return C.debts(self.s)

    def b(self, t: str, p: str) -> int:
        return C.owed(self.s, t, p) - C.owed(self.s, p, t)

    def N(self, c: str) -> int:
        a = self.active()
        return sum(1 for d in a if d["creditor"] == c) - sum(1 for d in a if d["debtor"] == c)

    def round(self, offers: list[tuple[str, str, int]]) -> dict:
        """One round: each offer (provider, target, n) of n services is put to the gate as the state stood at the round's start;
        the services admitted are entered at the round's books by the work's plan."""
        self.s.turn += 1
        given, withheld = {}, {}
        saved, C.LIMIT = C.LIMIT, self.limit
        try:
            for p, t, n in offers:
                for j in range(n):
                    if C.may_serve(self.s, p, t):
                        key = f"r{self.s.turn}-{p}-{t}-{j}"
                        self.s.work.services[key] = {"provider": p, "target": t, "turn": self.s.turn, "kind": "check", "state": "new"}
                        given[(p, t)] = given.get((p, t), 0) + 1
                    else:
                        withheld[(p, t)] = withheld.get((p, t), 0) + 1
            first, later, _ = C.plan(self.s)
        finally:
            C.LIMIT = saved
        for community, act in first:
            self.apply(community, act)
        for community, act, _claim in later:
            self.apply(community, act)
        for v in self.s.work.services.values():
            v["state"] = "recorded"
        return {"given": given, "withheld": withheld}


def names(k: int, rng: random.Random, prefix: str = "") -> list[str]:
    """k distinct names in a random order, so that the work's order of cycles (fixed by names) varies across instances."""
    pool = [prefix + "".join(rng.choice("abcdefghijklmnopqrstuvwxyz") for _ in range(5)) for _ in range(4 * k)]
    out = list(dict.fromkeys(pool))[:k]
    rng.shuffle(out)
    return out


# ---- P-circle: the stall of bilateral credit -------------------------------------------------------------------------------------
def check_circle(rng: random.Random) -> None:
    for k in range(3, 7):
        for u in range(1, 5):
            for L in range(1, 8):
                cs = names(k, rng)
                bk = Books("credit", limit=L)
                total = {i: 0 for i in range(k)}
                for _ in range(ceil(L / u) + 4):
                    out = bk.round([(cs[i], cs[(i + 1) % k], u) for i in range(k)])
                    for i in range(k):
                        total[i] += out["given"].get((cs[i], cs[(i + 1) % k]), 0)
                for i in range(k):
                    # each round's services are gated by the position at the round's start, which only grows
                    expect(total[i] == u * ceil(L / u), f"circle k={k} u={u} L={L}: {total[i]} services on a pair")
                    expect(total[i] <= L - 1 + u, f"circle k={k} u={u} L={L}: the bound L-1+m fails")
                    expect(bk.b(cs[(i + 1) % k], cs[i]) == total[i], "circle: the position equals the services given")
                count("circle-instances")


# ---- P-clearing: net positions under clearing ------------------------------------------------------------------------------------
def check_clearing(rng: random.Random) -> None:
    for _ in range(300):
        k = rng.randint(3, 7)
        cs = names(k, rng)
        units = [(rng.choice(cs), rng.choice(cs)) for _ in range(rng.randint(3, 25))]
        units = [(a, b) for a, b in units if a != b]
        active = [{"id": f"u{i}", "debtor": a, "creditor": b} for i, (a, b) in enumerate(units)]
        before = {c: sum(d["creditor"] == c for d in active) - sum(d["debtor"] == c for d in active) for c in cs}
        found = C.cycles(active)
        left = list(units)
        for cyc in found:
            expect(len(cyc) >= 3, "clearing: a cycle of fewer than three communities")
            for e in cyc:
                left.remove(e)
        after = {c: sum(b == c for _, b in left) - sum(a == c for a, _ in left) for c in cs}
        expect(before == after, "clearing changed a net position")
        rest = [{"id": f"v{i}", "debtor": a, "creditor": b} for i, (a, b) in enumerate(left)]
        expect(C.cycles(rest) == [], "repeated clearing left a cycle of three or more")
        count("clearing-instances")


# ---- P-assignment ------------------------------------------------------------------------------------------------------------------
def check_assignment(rng: random.Random) -> None:
    for _ in range(300):
        cs = names(rng.randint(3, 6), rng)
        units = [(rng.choice(cs), rng.choice(cs)) for _ in range(rng.randint(2, 20))]
        units = [(a, b) for a, b in units if a != b]
        c, x, y = rng.sample(cs, 3)
        units += [(c, x), (y, c)]  # c owes x; y owes c
        bk = Books("credit", units)
        N0 = {z: bk.N(z) for z in cs}
        b0 = {(a, b): bk.b(a, b) for a in cs for b in cs if a != b}
        n0 = len(bk.active())
        claim = next(d for d in bk.active() if d["debtor"] == y and d["creditor"] == c)
        mine = next(d for d in bk.active() if d["debtor"] == c and d["creditor"] == x)
        bk.apply(c, {"kind": "assign", "fields": {"id": claim["id"], "to": x}})
        bk.apply(c, {"kind": "deliver", "fields": {"id": mine["id"]}})
        expect(all(bk.N(z) == N0[z] for z in cs), "assignment changed a net position")
        expect(bk.b(c, x) == b0[(c, x)] - 1 and bk.b(y, c) == b0[(y, c)] - 1 and bk.b(y, x) == b0[(y, x)] + 1, "assignment: bilateral positions")
        expect(len(bk.active()) == n0 - 1, "assignment: the gross debt falls by one")
        count("assignment-instances")


# ---- P-transient: a closed path under cleared credit ---------------------------------------------------------------------------
def path_debts(bk: Books, cs: list[str]) -> list[dict]:
    on = set(cs)
    return [d for d in bk.active() if d["debtor"] in on or d["creditor"] in on]


def check_transient(rng: random.Random) -> None:
    for k in range(3, 8):
        for u in range(1, 5):
            for L in range(u + 1, u + 4):
                cs = names(k, rng)
                # elsewhere in the league, communities with no debt or service touching the path run a chain of their own
                others = names(3, rng, prefix="z")
                bk = Books("cleared credit", limit=L)
                R = 8
                for r in range(1, R + 1):
                    if r >= 2:
                        on = path_debts(bk, cs)
                        expect(len(on) == k * u and all(bk.b(cs[(i + 1) % k], cs[i]) == u for i in range(k)),
                               f"transient k={k} u={u} L={L} round {r}: positions between rounds differ from u")
                        expect(all(bk.entered[d["id"]] == r - 1 for d in on), "transient: a debt older than one round")
                    out = bk.round([(cs[i], cs[(i + 1) % k], u) for i in range(k)] + [(others[0], others[1], 1), (others[1], others[2], 1)])
                    expect(not any(key[0] in cs for key in out["withheld"]), f"transient k={k} u={u} L={L}: a service on the path withheld")
                    expect(all(bk.N(c) == 0 for c in cs), "transient: a net position on the path moved")
                for ident, turn in bk.entered.items():
                    d = bk._find(ident)
                    if d["debtor"] in cs and turn < R:
                        expect(bk.closed.get(ident) == turn + 1 and d["status"] == "released", "transient: a debt not cleared at the next round's books")
                count("transient-instances")

    # where a hypothesis fails, the conclusion fails with it
    a, b_, c = "a", "b", "c"
    # (1) a debt against the path's direction at the start: the first service repays it and leaves an offset clearing never removes
    bk = Books("cleared credit", [(a, b_)])
    for _ in range(6):
        bk.round([(a, b_, 1), (b_, c, 1), (c, a, 1)])
    off = (bk.b(b_, a), bk.b(c, b_), bk.b(a, c))
    expect(off == (1, 2, 2), f"transient counterexample (1): positions {off}")
    COUNTS["counter-offset"] = max(off)
    bk2 = Books("cleared credit", [(a, b_)], limit=2)  # with L = u + 1 = 2 the offset reaches the limit and the path is refused
    withheld = sum(sum(bk2.round([(a, b_, 1), (b_, c, 1), (c, a, 1)])["withheld"].values()) for _ in range(6))
    expect(withheld > 0, "transient counterexample (1): no withholding at L = u + 1")
    COUNTS["counter-offset-withheld"] = withheld
    # (2) u = L: the second round's services are withheld
    bk = Books("cleared credit", limit=2)
    bk.round([(a, b_, 2), (b_, c, 2), (c, a, 2)])
    w = bk.round([(a, b_, 2), (b_, c, 2), (c, a, 2)])["withheld"]
    expect(sum(w.values()) == 6, "transient counterexample (2): u = L withholds the second round")
    # (3) a debt between the path and an outsider: a search finds a cycle through the outsider that takes a unit of the path
    found = tried = 0
    for trial in range(400):
        r2 = random.Random(trial)
        cs = names(3, r2)
        o = names(1, r2, prefix="o")[0]
        bk = Books("cleared credit", limit=3)
        worst = 0
        tried += 1
        for r in range(1, 9):
            extra = [(r2.choice(cs), o, 1), (o, r2.choice(cs), 1)] if r2.random() < 0.7 else []
            bk.round([(cs[i], cs[(i + 1) % 3], 1) for i in range(3)] + extra)
            worst = max(worst, max(bk.b(cs[(i + 1) % 3], cs[i]) for i in range(3)))
        if worst > 1:
            found += 1
    expect(found > 0, "transient counterexample (3): no instance found")
    COUNTS["counter-outsider"] = found
    COUNTS["counter-outsider-tried"] = tried


# ---- P-chain: an open chain ----------------------------------------------------------------------------------------------------
def check_chain(rng: random.Random) -> None:
    for regime in ("credit", "cleared credit"):
        for k in range(2, 7):
            for u in range(1, 4):
                for L in range(1, 7):
                    cs = names(k, rng)
                    bk = Books(regime, limit=L)
                    stop = ceil(L / u)
                    for r in range(1, stop + 5):
                        for i in range(k - 1):
                            expect(bk.b(cs[i + 1], cs[i]) == u * min(r - 1, stop), f"chain {regime} k={k} u={u} L={L} round {r}: position")
                        out = bk.round([(cs[i], cs[i + 1], u) for i in range(k - 1)])
                        ran = sum(out["given"].values())
                        expect(ran == ((k - 1) * u if r <= stop else 0), f"chain {regime} k={k} u={u} L={L} round {r}: links ran {ran}")
                        expect(len(bk.active()) == (k - 1) * u * min(r, stop), "chain: the total debt")
                    expect(not bk.closed, "chain: a debt was discharged, set off or cleared")
                    count("chain-credit-instances")
    # transferable credit
    for k in range(3, 7):
        for u in range(1, 4):
            for L in range(2, 7):
                cs = names(k, rng)
                index = {c: i for i, c in enumerate(cs)}
                bk = Books("transferable credit", limit=L)
                gave = {c: 0 for c in cs}
                recv = {c: 0 for c in cs}
                for r in range(1, 31):
                    out = bk.round([(cs[i], cs[i + 1], u) for i in range(k - 1)])
                    for (p, t), n in out["given"].items():
                        gave[p] += n
                        recv[t] += n
                    # every net position is that of the services given, whatever was assigned
                    expect(all(bk.N(c) == gave[c] - recv[c] for c in cs), "chain transferable: a net position")
                    # every debt runs from downstream to upstream; a debt across two or more links is read by no gate on the chain
                    expect(all(index[d["debtor"]] > index[d["creditor"]] for d in bk.active()), "chain transferable: a debt upstream")
                    if k == 3 and u == 1:
                        expect(sum(out["given"].values()) == 2, f"chain transferable k=3 u=1 L={L} round {r}: a link stopped")
                        long_debt = sum(1 for d in bk.active() if d["debtor"] == cs[2] and d["creditor"] == cs[0])
                        expect(long_debt == max(0, r - L + 1), f"chain transferable k=3 u=1 L={L} round {r}: the sink's debt to the source {long_debt}")
                        expect(bk.b(cs[1], cs[0]) == min(r, L - 1) and bk.b(cs[2], cs[1]) == min(r, L - 1), "chain transferable: gate positions")
                    count("chain-transferable-rounds")
                count("chain-transferable-instances")
                count("chain-transferable-assignments", bk.assignments)
    # with u = 1, for chains of up to six communities: whether every link ran in every round (an observation, not a proposition)
    ran_all = 0
    tried = 0
    for k in range(3, 7):
        for L in range(2, 7):
            cs = names(k, rng)
            bk = Books("transferable credit", limit=L)
            ok = True
            for r in range(1, 41):
                out = bk.round([(cs[i], cs[i + 1], 1) for i in range(k - 1)])
                ok = ok and sum(out["given"].values()) == k - 1
            tried += 1
            ran_all += ok
            if k > 3:
                count("chain-u1-longer-tried")
                count("chain-u1-longer-ran-all", int(ok))
    COUNTS["chain-u1-tried"] = tried
    COUNTS["chain-u1-ran-all"] = ran_all


# ---- P-novation: set-off and novation ----------------------------------------------------------------------------------------------
def cancel_cycles(o: dict[tuple[int, int], int], n: int) -> dict[tuple[int, int], int]:
    o = {e: v for e, v in o.items() if v > 0}
    while True:
        cyc = find_cycle(o, n)
        if not cyc:
            return o
        m = min(o[e] for e in cyc)
        for e in cyc:
            o[e] -= m
            if o[e] == 0:
                del o[e]


def find_cycle(o, n):
    adj = {i: [j for (a, j) in o if a == i] for i in range(n)}
    colour, parent = {}, {}

    def dfs(v):
        colour[v] = 1
        for w in adj[v]:
            if colour.get(w) == 1:
                path, x = [(v, w)], v
                while x != w:
                    path.append((parent[x], x))
                    x = parent[x]
                return path
            if w not in colour:
                parent[w] = v
                got = dfs(w)
                if got:
                    return got
        colour[v] = 2
        return None

    for v in range(n):
        if v not in colour:
            got = dfs(v)
            if got:
                return got
    return None


def novate(o: dict[tuple[int, int], int]) -> tuple[dict[tuple[int, int], int], bool]:
    """Replace 'i owes j and j owes k' by 'i owes k' as far as it goes; returns the residual and whether a party came to owe itself."""
    o = dict(o)
    selfdebt = False
    while True:
        pair = next(((i, j, k) for (i, j) in o for (jj, k) in o if jj == j and o[(i, j)] > 0 and o[(j, k)] > 0), None)
        if pair is None:
            return o, selfdebt
        i, j, k = pair
        m = min(o[(i, j)], o[(j, k)])
        for e in ((i, j), (j, k)):
            o[e] -= m
            if o[e] == 0:
                del o[e]
        if i == k:
            selfdebt = True
            return o, selfdebt
        o[(i, k)] = o.get((i, k), 0) + m


def check_novation(rng: random.Random) -> None:
    shares_setoff, shares_nov = [], []
    for _ in range(500):
        n = rng.randint(3, 9)
        o = {}
        for i in range(n):
            for j in range(n):
                if i != j and rng.random() < 0.45:
                    o[(i, j)] = rng.randint(1, 9)
        vol = sum(o.values())
        net = [sum(v for (a, b), v in o.items() if a == i) - sum(v for (a, b), v in o.items() if b == i) for i in range(n)]
        Npos = sum(max(0, x) for x in net)
        res = cancel_cycles(o, n)
        expect(find_cycle(res, n) is None, "novation: residual has a cycle")
        net_r = [sum(v for (a, b), v in res.items() if a == i) - sum(v for (a, b), v in res.items() if b == i) for i in range(n)]
        expect(net == net_r, "set-off changed a net obligation")
        expect(sum(res.values()) >= Npos, "set-off: residual volume below N")
        nov, selfdebt = novate(res)
        expect(not selfdebt, "novation on the residual made a party owe itself")
        net_n = [sum(v for (a, b), v in nov.items() if a == i) - sum(v for (a, b), v in nov.items() if b == i) for i in range(n)]
        expect(net == net_n and sum(nov.values()) == Npos, "novation: residual volume differs from N")
        expect(all(not (any(a == i for a, _ in nov) and any(b == i for _, b in nov)) for i in range(n)), "novation: a party both debtor and creditor")
        if vol:
            shares_setoff.append(sum(res.values()) / vol)
            shares_nov.append(sum(nov.values()) / vol)
        count("novation-instances")
    COUNTS["novation-setoff-share-x100"] = round(100 * sum(shares_setoff) / len(shares_setoff))
    COUNTS["novation-nov-share-x100"] = round(100 * sum(shares_nov) / len(shares_nov))
    # novation applied before cycles are cancelled: on a two-cycle a party comes to owe itself
    _, selfdebt = novate({(0, 1): 2, (1, 0): 1})
    expect(selfdebt, "novation counterexample: no self-debt on a two-cycle")


# ---- P-revocation -----------------------------------------------------------------------------------------------------------------
def check_revocation(rng: random.Random) -> None:
    for _ in range(400):
        sigma = rng.randint(1, 20)
        window = rng.randint(2, 10)
        delay = rng.randint(0, 3)          # windows by which the revocation reaches the place of keeping late
        B = rng.randint(0, 200)
        revoked = rng.randint(0, 100)
        horizon = revoked + (delay + 3) * window
        remaining, admitted_after = B, 0
        known_at_keeping = revoked + delay * window
        believed = False   # the verifier's view of the status, refreshed at each check
        since_check = 0
        for t in range(horizon):
            if t % window == 0:
                believed = t >= known_at_keeping
                since_check = 0
            if believed:
                continue
            want = rng.randint(0, sigma)
            take = min(want, sigma - since_check, remaining)
            since_check += take
            remaining -= take
            if t >= revoked:
                admitted_after += take
        bound = min(B, (delay + 1) * sigma)
        expect(admitted_after <= bound, f"revocation: {admitted_after} admitted after, bound {bound}")
        count("revocation-instances")


# ---- P-origin: counts by origin, part (c) -----------------------------------------------------------------------------------------
def check_origin(rng: random.Random) -> None:
    for _ in range(500):
        O = rng.randint(2, 7)
        votes = [[rng.random() < 0.5 for _ in range(rng.randint(1, 5))] for _ in range(O)]
        share = sum(Fraction(sum(v), len(v)) for v in votes) / O
        k = rng.randrange(O)
        added = votes[k] + [rng.random() < 0.5 for _ in range(rng.randint(1, 6))]
        share2 = sum(Fraction(sum(v), len(v)) for v in votes[:k] + [added] + votes[k + 1:]) / O
        expect(abs(share2 - share) <= Fraction(1, O), "counts by origin: a move beyond 1/O")
        count("origin-instances")


# ---- P-holdings: the resolution of access ----------------------------------------------------------------------------------------
def resolve(norms: list[dict]) -> tuple[bool, str]:
    """The declared resolution (thesmos holdings, decide): among the matching norms the most specific decide; at that level a
    prohibition whose conditions hold prevails, else a permission whose conditions hold permits, else refusal. Returns the verdict and
    the norm cited."""
    if not norms:
        return False, ""
    top = max(n["spec"] for n in norms)
    level = [n for n in norms if n["spec"] == top]
    for n in level:
        if not n["permits"] and n["met"]:
            return False, n["id"]
    for n in level:
        if n["permits"] and n["met"]:
            return True, n["id"]
    return False, next((n["id"] for n in level if n["permits"]), level[0]["id"])


def check_holdings(rng: random.Random) -> None:
    for _ in range(500):
        norms = [{"id": f"n{i}", "spec": (rng.randint(0, 2), rng.randint(-2, 0), rng.randint(0, 5)), "permits": rng.random() < 0.6,
                  "met": rng.random() < 0.6} for i in range(rng.randint(0, 7))]
        verdict, _ = resolve(norms)
        for perm in itertools.islice(itertools.permutations(norms), 24):
            expect(resolve(list(perm))[0] == verdict, "holdings: the verdict depends on the declared order")
        count("holdings-instances")


# ---- the second pass: abstract statements of the redesign's propositions, on constructed models of their definitions -----------------
# These hold the propositions of Sections 7 to 10 as the definitions state them; the work is held to them as it is built.

def check_hosts(rng: random.Random) -> None:
    """Charges across hosts: reserving children keep the sum of what every host admits within the root's ceiling; without reserving,
    two children of 80 under a root of 100 admit 160."""
    for _ in range(400):
        root = rng.randint(20, 200)
        remaining, children = root, []
        for _ in range(rng.randint(1, 6)):
            ceiling = rng.randint(1, 120)
            if ceiling <= remaining:          # the home's fold admits a reserving child only when the root has room, and charges it
                remaining -= ceiling
                children.append(ceiling)
        admitted = 0
        for ceiling in children:              # each host charges only its own child, seeing only its own charges
            used = 0
            for _ in range(rng.randint(0, 30)):
                x = rng.randint(1, 40)
                if used + x <= ceiling:
                    used += x
            admitted += used
        expect(admitted <= root, "hosts: the hosts together admitted more than the root's ceiling")
        count("hosts-instances")
    # the counterexample without reserving: each host checks its child and the root as it knows them, its own charges alone
    root, kids = 100, [80, 80]
    admitted = sum(min(k, root) for k in kids)
    expect(admitted == 160 and admitted > root, "hosts: the counterexample without reserving children")


def check_declared(rng: random.Random) -> None:
    """Declared kinds add no effect: on a constructed fold, a chronicle with declared kinds and the chronicle of its reducts pass through
    the same states, and every reduct is admitted without the declarations."""
    P = 3

    def valid(state: tuple, kind: int, env: dict) -> bool:          # V_p: a predicate on the state and the envelope
        return (state[kind] + env["x"] + env["author"]) % 4 != 0

    def effect(state: tuple, kind: int, env: dict) -> tuple:         # E_p: an effect primitive on the state
        s = list(state)
        s[kind] += env["x"]
        s[P] += 1 if env["author"] == 0 else 0
        return tuple(s)

    for _ in range(300):
        declared = {}                                                # name -> (target, field map, own condition)
        names = []
        for d in range(rng.randint(1, 5)):
            target = rng.choice(list(range(P)) + names)              # a primitive kind or a kind declared before: acyclic
            shift = rng.randint(0, 3)
            threshold = rng.randint(0, 5)
            declared[f"k{d}"] = (target, shift, threshold)
            names.append(f"k{d}")

        def reduce(kind, env):
            conds_ok = True
            while kind in declared:
                target, shift, threshold = declared[kind]
                conds_ok = conds_ok and env.get("y", 0) <= threshold    # the declared kind's own condition, on its own fields
                env = {"author": env["author"], "x": env.get("y", 0) + shift}   # the field map; common fields kept
                kind = target
            return kind, env, conds_ok

        state = (0,) * (P + 1)
        reducts, states = [], [state]
        for _ in range(40):
            kind = rng.choice(list(range(P)) + names)
            env = {"author": rng.randint(0, 2), "x": rng.randint(0, 6), "y": rng.randint(0, 6)}
            prim, renv, ok = reduce(kind, dict(env))
            if ok and valid(state, prim, renv):
                state = effect(state, prim, renv)
                reducts.append((prim, renv))
                states.append(state)
        # the chronicle of reducts, folded with no declarations
        s2, states2 = (0,) * (P + 1), [(0,) * (P + 1)]
        for prim, renv in reducts:
            expect(valid(s2, prim, renv), "declared kinds: a reduct refused without the declarations")
            s2 = effect(s2, prim, renv)
            states2.append(s2)
        expect(states == states2, "declared kinds: the two chronicles pass through different states")
        count("declared-instances")


def check_taking(rng: random.Random) -> None:
    """Exclusive taking: the active takings of an item never exceed the number its kind declares."""
    for _ in range(300):
        takers = rng.randint(1, 3)
        active = 0
        for _ in range(60):
            move = rng.choice(["commit", "commit", "lapse", "hand over", "release", "discharge", "cancel"])
            if move == "commit":
                if active < takers:                  # admitted only on an item in the state open
                    active += 1
            elif active > 0:
                active -= 1
            expect(active <= takers, "taking: more active takings than the kind declares")
        count("taking-instances")


def check_concentration(rng: random.Random) -> None:
    """Concentration read by origin: H is unchanged when an origin's acts are spread over operatives under declared control, and falls by
    s^2 (1 - 1/n) when the control of n operatives is left undeclared."""
    for _ in range(400):
        origins = rng.randint(1, 6)
        acts = [rng.randint(1, 20) for _ in range(origins)]
        total = sum(acts)
        H = sum(Fraction(a, total) ** 2 for a in acts)
        u = rng.randrange(origins)
        n = rng.randint(1, 5)
        # declared control: n operatives of origin u, their acts attributed to u whatever their split
        split = [0] * n
        for _ in range(acts[u]):
            split[rng.randrange(n)] += 1
        H_declared = sum(Fraction(a, total) ** 2 for i, a in enumerate(acts) if i != u) + Fraction(sum(split), total) ** 2
        expect(H_declared == H, "concentration: H changed under declared control")
        # undeclared control: each of the n operatives counts as an origin with an equal part of u's acts
        s = Fraction(acts[u], total)
        H_undeclared = sum(Fraction(a, total) ** 2 for i, a in enumerate(acts) if i != u) + n * (s / n) ** 2
        expect(H - H_undeclared == s ** 2 * (1 - Fraction(1, n)), "concentration: the fall under undeclared control")
        count("concentration-instances")


def check_capture(rng: random.Random) -> None:
    """One captured reader under pooling by union: parts (a) to (d), the replacements of (c) enumerated."""

    def cls(A: frozenset, D: frozenset) -> str:
        return "clear" if A <= D else ("untenable" if not (A & D) else "arguable")

    for _ in range(300):
        I = list(range(rng.randint(2, 5)))
        D = frozenset(x for x in I if rng.random() < 0.5)
        subsets = [frozenset(c) for r in range(1, len(I) + 1) for c in itertools.combinations(I, r)]
        k = rng.randint(2, 4)
        As = [rng.choice(subsets) for _ in range(k)]
        A = frozenset().union(*As)
        i = rng.randrange(k)
        others = [As[j] for j in range(k) if j != i]
        before = cls(A, D)
        reach = set()
        for Ai in subsets:                                   # every non-empty replacement of subject i's readings
            after = cls(frozenset().union(*others, Ai), D)
            reach.add(after)
            if before == "untenable":
                expect(after != "clear", "capture (a): an untenable finding made clear")
            if before == "clear":
                expect(after != "untenable", "capture (b): a clear finding made untenable")
            if Ai >= As[i]:
                expect(after == before or (before != "arguable" and after == "arguable"), "capture (d): an added reading did more than obstruct")
        if before == "arguable":
            expect(("clear" in reach) == all(o <= D for o in others), "capture (c): the condition for making an arguable finding clear")
            expect(("untenable" in reach) == all(not (o & D) for o in others), "capture (c): the condition for making it untenable")
        count("capture-instances")


def main() -> int:
    rng = random.Random(20261127)
    for check in (check_circle, check_clearing, check_assignment, check_transient, check_chain, check_novation, check_revocation,
                  check_origin, check_holdings):
        check(rng)
    second = random.Random(20261128)   # a stream of its own, so that the first pass's counts stay as they were
    for check in (check_hosts, check_declared, check_taking, check_concentration, check_capture):
        check(second)
    COUNTS["limit"] = C.LIMIT
    if "--json" in sys.argv:
        (HERE / "checks.json").write_text(json.dumps({"failures": FAILURES, "counts": COUNTS}, indent=1, sort_keys=True), encoding="utf-8")
    for k in sorted(COUNTS):
        print(f"{k}: {COUNTS[k]}")
    if FAILURES:
        print(f"{len(FAILURES)} failures; the first: {FAILURES[:5]}")
        return 1
    print("every check holds")
    return 0


if __name__ == "__main__":
    sys.exit(main())
