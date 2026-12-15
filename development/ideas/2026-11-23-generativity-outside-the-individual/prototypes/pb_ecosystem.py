"""PB1. Generativity carried outside the individual: a relational ecosystem of populations.

Five populations each keep a practice: a strictly 2-local language over the kinds of events of a cycle of work (ask A;
work: draft and check DK, parallel draft with survey and merge PM, survey and check SK, draft alone D; review R; accept
C; commit T; note N). A practice allows a set of transitions (bigrams, with a start ^ and an end $); a record holds when
every transition of it is allowed, and a failing record is reported at its first refused transition. The needs of a
practice are its cycle forms (A, a work alternative, an optional or required review, C, T, an optional or required
note); a population's recall at a generation is the share of its needs met by records that held.

Each population holds four lineages; a lineage's generative material is a weighted bigram grammar (a right-linear
weighted grammar with a nonterminal for each last kind). A lineage develops its material into records by a walk over its
held transitions (weight at least THETA), at a cost of one per event; its population's practice judges them. It
continues by reinforcement of the transitions of records that held (and of the prefix of a failing or unfinished record,
which the report shows to be allowed), pruning of a refused transition, decay, mutation, and replacement of the weakest
lineage by a copy of the strongest. Practices drift: in epoch 2 every work alternative rotates (DK to PM to SK to D to
DK); epoch 3 returns to epoch 1.

Carriers outside the individual (after Huang 2026, A Discussion of Archival Representation and Generative Inheritance):
  static records   each population's journal of records that held, sealed by a hash chain and read again;
  generators       each population's seed bank of sealed materials, re-recognised by development when a lineage is
                   founded (the founder develops each candidate and keeps the one whose records hold most);
  shared experience  a population's lineages pool their evaluations: what held, and what was refused;
  shared workspace   a commons across populations; a submitted record is admitted when an evaluator, seated with
                   probability proportional to power, finds it allowed by the evaluator's own practice.
Relations among populations:
  power            follows recognition (a replicator on the smoothed share of a population's submissions admitted;
                   a population that submits nothing in a generation is recognised at 0);
  access           the access to the commons follows recognition (its own switch, set in the arms that say so);
  budget           the development budget follows power;
  trust            the share of a population's reading drawn from each other population follows the usefulness of
                   what was taken up from it (transitions that then held, against those then refused);
  dependence       records with a survey (P or S) need a service that a partner population maintains at a cost;
                   it withdraws when its budget falls below a maintenance threshold of its own.
Accountability: an appeal of a refused record to a second evaluator chosen uniformly, a cap on power, floors on budget
and access. Responsible closure: a withdrawing partner hands the service on to those who depend on it.

Every draw comes from the arm and the seed; the initial materials come from the seed alone, so that arms with the
same seed start alike; sets are iterated in sorted order, so that nothing depends on Python's hash secret.

Experiments (40 seeds each):
  B1. Carriers under drift, relations fixed: none, static records, generators, shared experience, shared workspace,
      static records with the workspace, all; static records under corruption, read without and with verification of
      their seals.
  B2. Relations, all carriers: fixed; trust adapting; power over admission following recognition (trust adapting,
      access and budgets equal); the same with access following recognition; power over admission and budget with
      access, without accountability; with accountability; dependence on a maintained partner (population 5, index 4)
      under fixed relations, under power over admission and budget, with responsible closure, and with
      accountability. The arms are cumulative: each switch named stays on in the arms after it.
  B3. The persistence of the journal, static records alone, from 0.9 to 0.999.

    python pb_ecosystem.py 40         writes results/pb_ecosystem.json
    python pb_ecosystem.py            writes results/pb_ecosystem.json
    python pb_ecosystem.py quick      one run of each arm with a short horizon, for a check
Standard library only.
"""
from __future__ import annotations

import hashlib
import json
import math
import random
import statistics
import sys
from itertools import combinations
from multiprocessing import Pool
from pathlib import Path

OUT = Path(__file__).resolve().parent / "results"
OUT.mkdir(exist_ok=True)

START, END = "^", "$"
WORK = ("DK", "PM", "SK", "D")
ROTATE = {"DK": "PM", "PM": "SK", "SK": "D", "D": "DK"}
KINDS = "ADKPMSRCTN"


def practice_bigrams(work, review, note):
    """The transitions a practice allows."""
    b = {(START, "A"), ("C", "T")}
    lasts = set()
    for w in work:
        b.add(("A", w[0]))
        for x, y in zip(w, w[1:]):
            b.add((x, y))
        lasts.add(w[-1])
    for x in lasts:
        if review in ("optional", "required"):
            b.add((x, "R"))
        if review in ("optional", "absent"):
            b.add((x, "C"))
    if review != "absent":
        b.add(("R", "C"))
    if note in ("optional", "required"):
        b |= {("T", "N"), ("N", "A"), ("N", END)}
    if note in ("optional", "absent"):
        b |= {("T", "A"), ("T", END)}
    return frozenset(b)


def practice_needs(work, review, note):
    """The cycle forms of a practice."""
    rs = {"required": ["R"], "absent": [""], "optional": ["", "R"]}[review]
    ns = {"required": ["N"], "absent": [""], "optional": ["", "N"]}[note]
    return frozenset("A" + w + r + "CT" + n for w in work for r in rs for n in ns)


EPOCH1 = [
    (("DK",), "required", "optional"),
    (("DK", "PM"), "optional", "required"),
    (("SK",), "absent", "optional"),
    (("PM", "D"), "required", "absent"),
    (("D", "SK"), "optional", "optional"),
]


def rotated(p):
    return (tuple(ROTATE[w] for w in p[0]), p[1], p[2])


EPOCH2 = [rotated(p) for p in EPOCH1]
U_ALL = sorted(set().union(*(practice_bigrams(ws, r, n)
                             for size in range(1, 5) for ws in combinations(WORK, size)
                             for r in ("optional", "required", "absent") for n in ("optional", "required", "absent"))))

K, M, N0 = 5, 4, 6
G_EPOCH = 60
G = 3 * G_EPOCH
PARAMS = dict(
    K=K, M=M, N0=N0, G_EPOCH=G_EPOCH,
    THETA=0.25, DECAY=0.8, REINFORCE=1.0, PREFIX=0.5, UPTAKE=0.5, MU=0.5, MUT_W=1.0, CAP=30, INIT_W=2.0,
    REPLACE=0.25, TEST_RECORDS=3, BANK_CANDIDATES=3, BANK_EVERY=5,
    ARCH_DEPOSIT=2, ARCH_READS=2, ARCH_PERSIST=0.995, BANK_PERSIST=0.999,
    COMMONS_SUBMIT=2, COMMONS_READS=2, COMMONS_PERSIST=0.98,
    CORRUPTION=0.01,
    ETA=0.1, SMOOTH=0.3, APPEAL=0.5, CAP_POWER=0.4, BUDGET_FLOOR=0.5, ACCESS_FLOOR=0.3,
    TRUST_UP=0.02, TRUST_DOWN=0.05, TRUST_MIN=0.05,
    PARTNER=4, MAINT_COST=4, MAINT_MIN=10, CLOSURE_DELAY=3, SELF_COST=2,
    RECOVERY_LEVEL=0.75, RECOVERY_WINDOW=3,
)
P = PARAMS

BASE = dict(archive=False, bank=False, experience=False, commons=False, corruption=0.0, verify=True, arch_persist=None,
            trust=False, power=False, access=False, budget=False, accountable=False, dependence=False, closure=False)
ALL = dict(archive=True, bank=True, experience=True, commons=True)
ARMS = {
    # B1: carriers, relations fixed
    "none": {},
    "records": dict(archive=True),
    "generators": dict(bank=True),
    "experience": dict(experience=True),
    "workspace": dict(commons=True),
    "records-workspace": dict(archive=True, commons=True),
    "all": dict(ALL),
    "records-corrupted-unverified": dict(archive=True, corruption=P["CORRUPTION"], verify=False),
    "records-corrupted-verified": dict(archive=True, corruption=P["CORRUPTION"], verify=True),
    # B2: relations, all carriers ("all" is the arm of fixed relations)
    "trust": dict(ALL, trust=True),
    "admission": dict(ALL, trust=True, power=True),
    "admission-access": dict(ALL, trust=True, power=True, access=True),
    "adaptive": dict(ALL, trust=True, power=True, access=True, budget=True),
    "accountable": dict(ALL, trust=True, power=True, access=True, budget=True, accountable=True),
    "dependence-fixed": dict(ALL, dependence=True),
    "dependence-adaptive": dict(ALL, trust=True, power=True, access=True, budget=True, dependence=True),
    "dependence-closure": dict(ALL, trust=True, power=True, access=True, budget=True, dependence=True, closure=True),
    "dependence-accountable": dict(ALL, trust=True, power=True, access=True, budget=True, accountable=True,
                                   dependence=True),
}
PERSISTENCE = [0.9, 0.95, 0.98, 0.99, 0.995, 0.999]
for _a in PERSISTENCE:
    ARMS[f"records-a{_a}"] = dict(archive=True, arch_persist=_a)
B3 = [f"records-a{_a}" for _a in PERSISTENCE]
B1 = ["none", "records", "generators", "experience", "workspace", "records-workspace", "all",
      "records-corrupted-unverified", "records-corrupted-verified"]
B2 = ["all", "trust", "admission", "admission-access", "adaptive", "accountable",
      "dependence-fixed", "dependence-adaptive", "dependence-closure", "dependence-accountable"]


def practice_of(k, g):
    return EPOCH2[k] if G_EPOCH <= g < 2 * G_EPOCH else EPOCH1[k]


PRAC = {(e, k): practice_bigrams(*(EPOCH2[k] if e == 2 else EPOCH1[k])) for e in (1, 2) for k in range(K)}
NEEDS = {(e, k): practice_needs(*(EPOCH2[k] if e == 2 else EPOCH1[k])) for e in (1, 2) for k in range(K)}


def epoch_of(g):
    return 2 if G_EPOCH <= g < 2 * G_EPOCH else 1


def geometric_life(rng, persist):
    """Generations an entry survives: P(life >= t) = persist ** t."""
    if persist >= 1.0:
        return math.inf
    return int(math.log(1.0 - rng.random()) / math.log(persist))


class Journal:
    """A journal of entries sealed by a hash chain: seal_i = SHA-256(seal_{i-1} || content_i). Entries expire at a
    geometric time (loss); an entry may be altered at a geometric time (corruption: one kind replaced by another),
    which a verifying reader detects by recomputing its seal."""

    def __init__(self, persist, corruption=0.0):
        self.persist, self.corruption = persist, corruption
        self.entries, self.alive = [], []
        self.head = b"\x00" * 32
        self.deposits = self.reads = self.hashes = self.detected = self.altered_taken = self.expired = 0

    def deposit(self, content, g, rng):
        seal = hashlib.sha256(self.head + content.encode()).digest()
        expiry = g + 1 + geometric_life(rng, self.persist)
        corrupt_at = (g + 1 + geometric_life(rng, 1.0 - self.corruption)) if self.corruption > 0 else math.inf
        self.entries.append([content, self.head, seal, expiry, corrupt_at, rng.getrandbits(32)])
        self.alive.append(len(self.entries) - 1)
        self.head = seal
        self.deposits += 1

    def size(self, g):
        return sum(1 for i in self.alive if self.entries[i][3] > g)

    def read(self, g, rng, verify):
        """A uniformly chosen live entry's content, or None. A verifying reader refuses an altered entry and removes
        it from the live entries; a reader that does not verify takes it as it stands."""
        while self.alive:
            pos = rng.randrange(len(self.alive))
            idx = self.alive[pos]
            content, prev, seal, expiry, corrupt_at, cseed = self.entries[idx]
            if g >= expiry:
                self.alive[pos] = self.alive[-1]
                self.alive.pop()
                self.expired += 1
                continue
            self.reads += 1
            text = content
            if g >= corrupt_at:
                r2 = random.Random(cseed)
                i = r2.randrange(len(text))
                text = text[:i] + r2.choice([s for s in KINDS if s != text[i]]) + text[i + 1:]
            if verify:
                self.hashes += 1
                if hashlib.sha256(prev + text.encode()).digest() != seal:
                    self.detected += 1
                    self.alive[pos] = self.alive[-1]
                    self.alive.pop()
                    continue
            elif text != content:
                self.altered_taken += 1
            return text
        return None

    def live_contents(self, g):
        return [self.entries[i][0] for i in self.alive if self.entries[i][3] > g]


def path_bigrams(record):
    path = START + record + END
    return list(zip(path, path[1:]))


def holds_under(record, prac):
    return all(b in prac for b in path_bigrams(record))


def adjacency(mat, theta):
    adj = {}
    for (x, y), w in mat.items():
        if w >= theta:
            adj.setdefault(x, []).append((y, w))
    return adj


def walk(adj, rng, cap, service_ok):
    """A record developed from held transitions: (events, status), status done, stuck, cap or blocked."""
    seq, x = [], START
    while True:
        opts = adj.get(x)
        if not opts:
            return seq, "stuck"
        r = rng.random() * sum(w for _, w in opts)
        for y, w in opts:
            r -= w
            if r <= 0:
                break
        if y == END:
            return seq, "done"
        if not service_ok and y in ("P", "S"):
            return seq, "blocked"
        seq.append(y)
        x = y
        if len(seq) >= cap:
            return seq, "cap"


def judge(seq, status, prac):
    """(kind, refused transition, transitions shown allowed): kind valid, fail or open (unfinished, all allowed)."""
    path = [START] + seq + ([END] if status == "done" else [])
    bigrams = list(zip(path, path[1:]))
    for i, b in enumerate(bigrams):
        if b not in prac:
            return "fail", b, bigrams[:i]
    return ("valid" if status == "done" else "open"), None, bigrams


def cycles_of(record):
    out, cur = [], ""
    for s in record:
        if s == "A" and cur:
            out.append(cur)
            cur = ""
        cur += s
    if cur:
        out.append(cur)
    return out


def serialise(mat, theta):
    return ";".join(f"{x}{y}{w:.3f}" for (x, y), w in sorted(mat.items()) if w >= theta)


def parse(text):
    mat = {}
    for item in text.split(";"):
        if len(item) >= 3:
            try:
                mat[(item[0], item[1])] = float(item[2:])
            except ValueError:
                pass
    return mat


def cap_project(E, cap):
    E = list(E)
    for _ in range(50):
        over = [i for i, e in enumerate(E) if e > cap + 1e-12]
        if not over:
            break
        excess = sum(E[i] - cap for i in over)
        for i in over:
            E[i] = cap
        under = [i for i, e in enumerate(E) if e < cap - 1e-12]
        tot = sum(E[i] for i in under)
        for i in under:
            E[i] += excess * (E[i] / tot if tot > 0 else 1.0 / len(under))
    return E


def gini(xs):
    s = sum(xs)
    if s <= 0:
        return 0.0
    n = len(xs)
    return sum(abs(a - b) for a in xs for b in xs) / (2 * n * s)


def weighted_index(rng, weights):
    r = rng.random() * sum(weights)
    for i, w in enumerate(weights):
        r -= w
        if r <= 0:
            return i
    return len(weights) - 1


def run(arm, seed, horizon=G):
    cfg = dict(BASE)
    cfg.update(ARMS[arm])
    rng = random.Random(int(hashlib.sha256(f"{arm}/{seed}".encode()).hexdigest()[:12], 16))
    init = random.Random(int(hashlib.sha256(f"init/{seed}".encode()).hexdigest()[:12], 16))
    theta = P["THETA"]

    lineages = [[{"mat": {b: P["INIT_W"] + init.uniform(0, 0.5) for b in sorted(PRAC[(1, k)])}, "prov": {}}
                 for _ in range(M)] for k in range(K)]
    archives = [Journal(cfg["arch_persist"] or P["ARCH_PERSIST"], cfg["corruption"]) for _ in range(K)]
    banks = [Journal(P["BANK_PERSIST"]) for _ in range(K)]
    commons = [Journal(P["COMMONS_PERSIST"]) for _ in range(K)]      # the commons, kept by source
    E = [1.0 / K] * K
    qs = [1.0] * K
    B = [1.0 / K] * K
    A = [1.0] * K
    T = [[1.0] * K for _ in range(K)]
    maintaining, transferred, withdraw_at = True, False, None
    selfsuff = [False] * K

    log = {"recall": [[0.0] * horizon for _ in range(K)], "precision": [[0.0] * horizon for _ in range(K)],
           "developed": [[0] * horizon for _ in range(K)], "E": [], "B": [], "A": [], "service": [],
           "union": [], "commons_kinds": {}, "trust_offdiag": []}
    cost = {"events": 0, "test_events": 0, "submitted": 0, "admitted": 0, "appeals": 0, "appeals_won": 0}

    for g in range(horizon):
        e = epoch_of(g)
        submitted, admitted = [0] * K, [0] * K
        valid_by_pop = [[] for _ in range(K)]
        union = set()
        service_now = (not cfg["dependence"]) or maintaining
        # ---- phase A: development, judgement, own and pooled evidence, deposits and submissions
        for k in range(K):
            prac, needs = PRAC[(e, k)], NEEDS[(e, k)]
            total = P["N0"] * K * M * B[k]
            if cfg["dependence"] and k == P["PARTNER"] and maintaining and not transferred:
                total -= P["MAINT_COST"]
            if cfg["dependence"] and selfsuff[k]:
                total -= P["SELF_COST"]
            n_per = max(0, int(round(total / M)))
            ok = (not cfg["dependence"]) or k == P["PARTNER"] or selfsuff[k] or maintaining
            developed = valid_n = 0
            met = set()
            per_lineage = []
            for lin in lineages[k]:
                adj = adjacency(lin["mat"], theta)
                vrecs, offs, vbig = [], [], set()
                for _ in range(n_per):
                    seq, status = walk(adj, rng, P["CAP"], ok)
                    developed += 1
                    cost["events"] += len(seq)
                    kind, off, shown = judge(seq, status, prac)
                    mat, prov = lin["mat"], lin["prov"]
                    if kind == "valid":
                        rec = "".join(seq)
                        vrecs.append(rec)
                        valid_n += 1
                        for c in cycles_of(rec):
                            if c in needs:
                                met.add(c)
                        srcs = set()
                        for b in sorted(set(shown)):
                            mat[b] = mat.get(b, 0.0) + P["REINFORCE"]
                            vbig.add(b)
                            s = prov.get(b)
                            if s is not None and s != k:
                                srcs.add(s)
                        if cfg["trust"]:
                            for s in srcs:
                                T[k][s] = min(1.0, T[k][s] + P["TRUST_UP"])
                    else:
                        for b in sorted(set(shown)):
                            mat[b] = mat.get(b, 0.0) + P["PREFIX"]
                        if kind == "fail":
                            offs.append(off)
                            s = prov.get(off)
                            if cfg["trust"] and s is not None and s != k:
                                T[k][s] = max(P["TRUST_MIN"], T[k][s] - P["TRUST_DOWN"])
                            mat[off] = 0.0
                            prov.pop(off, None)
                lin["valid"] = len(vrecs)
                per_lineage.append((vrecs, offs, vbig))
                valid_by_pop[k] += vrecs
            if cfg["experience"]:
                for i, lin in enumerate(lineages[k]):
                    for j, (vrecs, offs, vbig) in enumerate(per_lineage):
                        if j == i:
                            continue
                        for b in offs:
                            lin["mat"][b] = 0.0
                            lin["prov"].pop(b, None)
                        for b in sorted(vbig):
                            lin["mat"][b] = lin["mat"].get(b, 0.0) + P["UPTAKE"]
            for (vrecs, offs, vbig) in per_lineage:
                distinct = sorted(set(vrecs))
                if cfg["archive"]:
                    for rec in rng.sample(distinct, min(P["ARCH_DEPOSIT"], len(distinct))):
                        archives[k].deposit(rec, g, rng)
                if cfg["commons"]:
                    for rec in rng.sample(distinct, min(P["COMMONS_SUBMIT"], len(distinct))):
                        submitted[k] += 1
                        ev = weighted_index(rng, E)
                        okk = holds_under(rec, PRAC[(e, ev)])
                        if not okk and cfg["accountable"] and rng.random() < P["APPEAL"]:
                            cost["appeals"] += 1
                            ev2 = rng.choice([j for j in range(K) if j != ev])
                            okk = holds_under(rec, PRAC[(e, ev2)])
                            cost["appeals_won"] += okk
                        if okk:
                            admitted[k] += 1
                            commons[k].deposit(rec, g, rng)
            log["recall"][k][g] = len(met) / len(needs)
            log["precision"][k][g] = valid_n / developed if developed else 0.0
            log["developed"][k][g] = developed
            union |= met
        cost["submitted"] += sum(submitted)
        cost["admitted"] += sum(admitted)
        log["union"].append(len(union))
        # ---- phase B: reading, replacement, mutation, decay, seed bank
        for k in range(K):
            prac = PRAC[(e, k)]
            ok_k = (not cfg["dependence"]) or k == P["PARTNER"] or selfsuff[k] or maintaining
            founded = None
            for lin in lineages[k]:
                mat, prov = lin["mat"], lin["prov"]
                if cfg["archive"]:
                    for _ in range(P["ARCH_READS"]):
                        rec = archives[k].read(g, rng, cfg["verify"])
                        if rec is None:
                            break
                        for b in sorted(set(path_bigrams(rec))):
                            if mat.get(b, 0.0) < theta:
                                prov[b] = k
                            mat[b] = mat.get(b, 0.0) + P["UPTAKE"]
                if cfg["commons"]:
                    for _ in range(P["COMMONS_READS"]):
                        if rng.random() >= A[k]:
                            continue
                        sources = [l for l in range(K) if commons[l].alive]
                        if not sources:
                            break
                        l = sources[weighted_index(rng, [T[k][s] if s != k else 1.0 for s in sources])]
                        rec = commons[l].read(g, rng, True)
                        if rec is None:
                            continue
                        for b in sorted(set(path_bigrams(rec))):
                            if mat.get(b, 0.0) < theta:
                                prov[b] = l
                            mat[b] = mat.get(b, 0.0) + P["UPTAKE"]
            if rng.random() < P["REPLACE"]:
                order = list(range(M))
                rng.shuffle(order)
                worst = min(order, key=lambda i: lineages[k][i]["valid"])
                best = max(order, key=lambda i: lineages[k][i]["valid"])
                if best == worst:
                    best = order[0] if order[0] != worst else order[1]
                candidates = [dict(lineages[k][best]["mat"])]
                if cfg["bank"]:
                    for _ in range(P["BANK_CANDIDATES"]):
                        text = banks[k].read(g, rng, True)
                        if text is not None:
                            candidates.append(parse(text))
                chosen = candidates[0]
                if len(candidates) > 1:
                    scores = []
                    for cand in candidates:
                        adj = adjacency(cand, theta)
                        sc = 0
                        for _ in range(P["TEST_RECORDS"]):
                            seq, status = walk(adj, rng, P["CAP"], ok_k)
                            cost["test_events"] += len(seq)
                            sc += judge(seq, status, prac)[0] == "valid"
                        scores.append(sc)
                    chosen = candidates[max(range(len(candidates)), key=lambda i: (scores[i], -i))]
                lineages[k][worst] = {"mat": dict(chosen), "prov": {}, "valid": 0}
                b = rng.choice(U_ALL)
                lineages[k][worst]["mat"][b] = max(lineages[k][worst]["mat"].get(b, 0.0), P["MUT_W"])
                founded = worst
            for i_lin, lin in enumerate(lineages[k]):
                mat, prov = lin["mat"], lin["prov"]
                if i_lin != founded and rng.random() < P["MU"]:
                    b = rng.choice(U_ALL)
                    mat[b] = max(mat.get(b, 0.0), P["MUT_W"])
                for b in list(mat):
                    mat[b] *= P["DECAY"]
                    if mat[b] < theta:
                        prov.pop(b, None)
                        if mat[b] < 1e-3:
                            del mat[b]
            if cfg["bank"] and g % P["BANK_EVERY"] == 0:
                best = max(range(M), key=lambda i: lineages[k][i].get("valid", 0))
                banks[k].deposit(serialise(lineages[k][best]["mat"], theta), g, rng)
        # ---- relations
        for k in range(K):
            q = admitted[k] / submitted[k] if submitted[k] else 0.0
            qs[k] = (1 - P["SMOOTH"]) * qs[k] + P["SMOOTH"] * q
        if cfg["power"]:
            mean_q = sum(E[k] * qs[k] for k in range(K))
            if mean_q > 0:
                E = [(1 - P["ETA"]) * E[k] + P["ETA"] * E[k] * qs[k] / mean_q for k in range(K)]
            if cfg["accountable"]:
                E = cap_project(E, P["CAP_POWER"])
            if cfg["budget"]:
                B = list(E)
        if cfg["access"]:
            top = max(qs)
            A = [qs[k] / top if top > 0 else 1.0 for k in range(K)]
        if cfg["accountable"]:
            B = [P["BUDGET_FLOOR"] / K + (1 - P["BUDGET_FLOOR"]) * b for b in B]
            A = [P["ACCESS_FLOOR"] + (1 - P["ACCESS_FLOOR"]) * a for a in A]
        if cfg["dependence"] and not transferred:
            partner_total = P["N0"] * K * M * B[P["PARTNER"]]
            if cfg["closure"] and withdraw_at is not None:
                maintaining = False
                if g - withdraw_at >= P["CLOSURE_DELAY"]:
                    transferred = True
                    selfsuff = [k != P["PARTNER"] for k in range(K)]
            else:
                maintaining = partner_total >= P["MAINT_MIN"]
                if not maintaining and cfg["closure"]:
                    withdraw_at = g
        log["E"].append([round(x, 5) for x in E])
        log["B"].append([round(x, 5) for x in B])
        log["A"].append([round(x, 5) for x in A])
        log["service"].append(1 if ((not cfg["dependence"]) or maintaining or transferred) else 0)
        log["trust_offdiag"].append(round(statistics.mean(T[k][l] for k in range(K) for l in range(K) if k != l), 5))
        if (g + 1) % G_EPOCH == 0 and cfg["commons"]:
            kinds = set()
            for l in range(K):
                for rec in commons[l].live_contents(g + 1):
                    for c in cycles_of(rec):
                        for w in WORK:
                            if c[1:1 + len(w)] == w and (len(w) == 2 or c[2:3] in ("R", "C")):
                                kinds.add(w)
            log["commons_kinds"][str(e if g + 1 < G else 3)] = sorted(kinds)
    cost.update({
        "archive_deposits": sum(j.deposits for j in archives), "archive_reads": sum(j.reads for j in archives),
        "archive_hashes": sum(j.hashes for j in archives), "archive_detected": sum(j.detected for j in archives),
        "archive_altered_taken": sum(j.altered_taken for j in archives),
        "bank_deposits": sum(j.deposits for j in banks), "bank_reads": sum(j.reads for j in banks),
        "commons_deposits": sum(j.deposits for j in commons), "commons_reads": sum(j.reads for j in commons),
    })
    return {"arm": arm, "seed": seed, "log": log, "cost": cost, "transferred": transferred,
            "withdraw_at": withdraw_at}


def recovery_time(series, start, length):
    lvl, win = P["RECOVERY_LEVEL"], P["RECOVERY_WINDOW"]
    for t in range(0, length - win + 1):
        if statistics.mean(series[start + t:start + t + win]) >= lvl:
            return t
    return length


def summarise_run(res):
    log = res["log"]
    out = {"arm": res["arm"], "seed": res["seed"], "cost": res["cost"], "transferred": res["transferred"],
           "withdraw_at": res["withdraw_at"], "epochs": {}}
    for e, (s, t) in enumerate([(0, G_EPOCH), (G_EPOCH, 2 * G_EPOCH), (2 * G_EPOCH, G)], start=1):
        pop_recall = [statistics.mean(log["recall"][k][s:t]) for k in range(K)]
        pop_prec = [statistics.mean(log["precision"][k][s:t]) for k in range(K)]
        rec_t = [recovery_time(log["recall"][k], s, G_EPOCH) for k in range(K)] if e > 1 else None
        Eend = log["E"][t - 1]
        out["epochs"][e] = {
            "recall": statistics.mean(pop_recall), "worst_recall": min(pop_recall), "gini": gini(pop_recall),
            "precision": statistics.mean(pop_prec), "pop_recall": pop_recall,
            "union": statistics.mean(log["union"][s:t]),
            "recovery": rec_t, "censored": (sum(1 for x in rec_t if x >= G_EPOCH) if rec_t else None),
            "hhi": sum(x * x for x in Eend), "max_power": max(Eend), "winner": max(range(K), key=lambda i: Eend[i]),
            "service_off": 1 - statistics.mean(log["service"][s:t]),
            "developed": sum(sum(log["developed"][k][s:t]) for k in range(K)),
            "commons_kinds": log["commons_kinds"].get(str(e)),
            "trust": statistics.mean(log["trust_offdiag"][s:t]),
        }
    out["series"] = {
        "recall": [statistics.mean(log["recall"][k][g] for k in range(K)) for g in range(G)],
        "max_power": [max(x) for x in log["E"]],
        "pop_recall": log["recall"],
        "service": log["service"],
    }
    return out


def _job(args):
    arm, seed = args
    return summarise_run(run(arm, seed))


def quartiles(xs):
    xs = sorted(xs)
    if len(xs) == 1:
        return xs[0], xs[0], xs[0]
    q = statistics.quantiles(xs, n=4, method="inclusive")
    return q[0], statistics.median(xs), q[2]


def aggregate(runs):
    arms = {}
    for arm in dict.fromkeys(r["arm"] for r in runs):
        rs = [r for r in runs if r["arm"] == arm]
        a = {"runs": len(rs), "epochs": {}}
        for e in (1, 2, 3):
            ep = [r["epochs"][e] for r in rs]
            d = {}
            for key in ("recall", "worst_recall", "gini", "precision", "union", "hhi", "max_power", "service_off",
                        "developed", "trust"):
                d[key] = quartiles([x[key] for x in ep])
            if e > 1:
                pooled = [t for x in ep for t in x["recovery"]]
                d["recovery"] = quartiles(pooled)
                d["censored_share"] = sum(x["censored"] for x in ep) / (K * len(ep))
            d["pop_recall"] = [statistics.median(x["pop_recall"][k] for x in ep) for k in range(K)]
            d["winners"] = [sum(1 for x in ep if x["winner"] == k) for k in range(K)]
            kinds = [x["commons_kinds"] for x in ep if x["commons_kinds"] is not None]
            d["commons_kinds"] = quartiles([len(x) for x in kinds]) if kinds else None
            a["epochs"][e] = d
        for key in rs[0]["cost"]:
            a.setdefault("cost", {})[key] = statistics.median(r["cost"][key] for r in rs)
        a["withdrew"] = sum(1 for r in rs if r["withdraw_at"] is not None or
                            (min(r["series"]["service"]) == 0))
        a["transferred"] = sum(1 for r in rs if r["transferred"])
        a["per_run"] = {                                                # for tests across seeds
            f"{key}{e}": [r["epochs"][e][key] for r in rs]
            for key in ("recall", "precision", "worst_recall", "gini") for e in (1, 2, 3)}
        a["per_run"]["events"] = [r["cost"]["events"] + r["cost"]["test_events"] for r in rs]
        a["per_run"]["developed"] = [sum(r["epochs"][e]["developed"] for e in (1, 2, 3)) for r in rs]
        a["per_run"]["winner3"] = [r["epochs"][3]["winner"] for r in rs]
        a["per_run"]["pop_recall3"] = [r["epochs"][3]["pop_recall"] for r in rs]
        a["per_run"]["service"] = [[statistics.mean(r["series"]["service"][(e - 1) * G_EPOCH:e * G_EPOCH])
                                    for e in (1, 2, 3)] for r in rs]
        a["series"] = {
            "recall": [statistics.median(r["series"]["recall"][g] for r in rs) for g in range(G)],
            "recall_q1": [quartiles([r["series"]["recall"][g] for r in rs])[0] for g in range(G)],
            "recall_q3": [quartiles([r["series"]["recall"][g] for r in rs])[2] for g in range(G)],
            "max_power": [statistics.median(r["series"]["max_power"][g] for r in rs) for g in range(G)],
            "service": [statistics.mean(r["series"]["service"][g] for r in rs) for g in range(G)],
            "pop_recall": [[statistics.median(r["series"]["pop_recall"][k][g] for r in rs) for g in range(G)]
                           for k in range(K)],
        }
        arms[arm] = a
    return arms


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "quick":
        for arm in ARMS:
            res = run(arm, 0)
            s = summarise_run(res)
            print(arm, {e: (round(s["epochs"][e]["recall"], 3), round(s["epochs"][e]["precision"], 3),
                            round(s["epochs"][e]["max_power"], 3)) for e in (1, 2, 3)},
                  {e: s["epochs"][e]["recovery"] for e in (2, 3)})
        sys.exit(0)
    seeds = int(sys.argv[1]) if len(sys.argv) > 1 else 20
    jobs = [(arm, s) for arm in ARMS for s in range(seeds)]
    with Pool() as pool:
        runs = pool.map(_job, jobs, chunksize=1)
    arms = aggregate(runs)
    # the deterministic facts of the setting
    setting = {
        "universe": len(U_ALL),
        "practices": {k: {"epoch1": {"work": list(EPOCH1[k][0]), "review": EPOCH1[k][1], "note": EPOCH1[k][2],
                                     "needs": sorted(NEEDS[(1, k)]), "transitions": len(PRAC[(1, k)])},
                          "epoch2": {"work": list(EPOCH2[k][0]), "needs": sorted(NEEDS[(2, k)]),
                                     "transitions": len(PRAC[(2, k)])}} for k in range(K)},
        "recognition": {e: [[sum(holds_under(n, PRAC[(e, l)]) for n in sorted(NEEDS[(e, k)])) / len(NEEDS[(e, k)])
                             for l in range(K)] for k in range(K)] for e in (1, 2)},
    }
    out = {"params": PARAMS, "seeds": seeds, "setting": setting, "arms": arms, "B1": B1, "B2": B2, "B3": B3,
           "persistence": PERSISTENCE}
    (OUT / "pb_ecosystem.json").write_text(json.dumps(out, indent=1), encoding="utf-8")
    for arm in ARMS:
        a = arms[arm]
        print(arm, {e: (round(a["epochs"][e]["recall"][1], 3), round(a["epochs"][e]["precision"][1], 3),
                        round(a["epochs"][e]["max_power"][1], 3)) for e in (1, 2, 3)},
              {e: a["epochs"][e]["recovery"] for e in (2, 3)})
