"""Writes numbers.tex and the data of the figures: every number of the paper that reports a result, computed from the
results the prototypes keep in the design folder of the repository. The paper sets them with \\val{key}; a missing key
stops the build. What the text says in words about the results is held to them by the assertions below.

A difference between two arms is asserted only where the paired differences across seeds (paired by seed, which fixes
the initial materials) have a median of the stated sign and Wilcoxon's signed-rank test rejects equality at the 1%
level; a likeness is asserted only where it does not. The order of the regimes is decided by the same rule.

    python numbers.py
"""
from __future__ import annotations

import sys
from pathlib import Path

# this file's name shadows the standard module numbers, which statistics imports: take its folder off the path first
sys.path = [p for p in sys.path if Path(p or ".").resolve() != Path(__file__).resolve().parent]

import itertools  # noqa: E402
import json  # noqa: E402
import math  # noqa: E402
import statistics  # noqa: E402

HERE = Path(__file__).resolve().parent
DESIGN = HERE.parents[2] / "development" / "ideas" / "2026-11-23-generativity-outside-the-individual"
RESULTS = DESIGN / "prototypes" / "results"
sys.path.insert(0, str(DESIGN / "prototypes"))
import pb_ecosystem as pe                                                      # noqa: E402  the setting's facts

FIG = HERE / "figures"
FIG.mkdir(exist_ok=True)
V: dict[str, str] = {}
ALPHA = 0.01


def put(key, value):
    assert key not in V, key
    if isinstance(value, bool):
        value = str(value)
    elif isinstance(value, int):
        value = f"{value:,}"
    V[key] = str(value)


def fx(x, d=2):
    return f"{x:.{d}f}".replace("-", "\\textminus ")


def pct(x, d=0):
    return f"{100 * x:.{d}f}\\%"


def pfmt(p):
    return "$p < 0.001$" if p < 0.001 else f"$p = {p:.2g}$"


def dfmt(d):
    return "$0.00$" if abs(d) < 0.005 else f"${d:+.2f}$"


eco = json.loads((RESULTS / "pb_ecosystem.json").read_text(encoding="utf-8"))
chk = json.loads((RESULTS / "pb_checks.json").read_text(encoding="utf-8"))
P, A, S = eco["params"], eco["arms"], eco["setting"]
K = P["K"]
G_E = P["G_EPOCH"]
SEEDS = eco["seeds"]
assert all(A[a]["runs"] == SEEDS for a in A)


# ---- tests across seeds
def signed_rank(x, y):
    """Wilcoxon's signed-rank test of paired samples, two-sided, by the normal approximation with the correction for
    ties; zero differences are dropped. Returns z, p and the median of the differences."""
    diffs = [a - b for a, b in zip(x, y)]
    nz = [v for v in diffs if abs(v) > 1e-12]
    md = statistics.median(diffs)
    n = len(nz)
    if n == 0:
        return 0.0, 1.0, md
    order = sorted(range(n), key=lambda i: abs(nz[i]))
    ranks = [0.0] * n
    ties = 0.0
    i = 0
    while i < n:
        j = i
        while j + 1 < n and abs(abs(nz[order[j + 1]]) - abs(nz[order[i]])) < 1e-12:
            j += 1
        for k in range(i, j + 1):
            ranks[order[k]] = (i + j) / 2 + 1
        t = j - i + 1
        ties += t ** 3 - t
        i = j + 1
    wplus = sum(r for r, v in zip(ranks, nz) if v > 0)
    var = n * (n + 1) * (2 * n + 1) / 24 - ties / 48
    z = (wplus - n * (n + 1) / 4) / math.sqrt(var) if var > 0 else 0.0
    return z, math.erfc(abs(z) / math.sqrt(2)), md


def page_test(columns):
    """Page's test for an ordered alternative: columns[j] holds treatment j's values across the same blocks, and the
    alternative is that values rise with j. Returns z and the one-sided p, by the normal approximation."""
    k, n = len(columns), len(columns[0])
    L = 0.0
    for b in range(n):
        vals = [columns[j][b] for j in range(k)]
        order = sorted(range(k), key=lambda j: vals[j])
        rk = [0.0] * k
        i = 0
        while i < k:
            j = i
            while j + 1 < k and abs(vals[order[j + 1]] - vals[order[i]]) < 1e-12:
                j += 1
            for m in range(i, j + 1):
                rk[order[m]] = (i + j) / 2 + 1
            i = j + 1
        L += sum((j + 1) * rk[j] for j in range(k))
    mean = n * k * (k + 1) ** 2 / 4
    var = n * k ** 2 * (k + 1) * (k ** 2 - 1) / 144
    z = (L - mean) / math.sqrt(var)
    return z, 0.5 * math.erfc(z / math.sqrt(2))


def short(arm):
    fixed = {"records-corrupted-unverified": "rcu", "records-corrupted-verified": "rcv", "records-workspace": "rws",
             "admission": "adm", "admission-access": "admacc"}
    return fixed.get(arm, arm.replace("records-a", "ra").replace("dependence-", "dep"))


def runs(arm, key):
    return A[arm]["per_run"][key]


def compare(a, b, key, tag=None):
    """Puts the median paired difference and the p of a against b on a per-run key; returns (difference, p)."""
    z, p, md = signed_rank(runs(a, key), runs(b, key))
    tag = tag or f"{short(a)}-{short(b)}-{key}"
    put("d-" + tag, dfmt(md))
    put("p-" + tag, pfmt(p))
    return md, p


def higher(a, b, key, tag=None):
    md, p = compare(a, b, key, tag)
    assert md > 0 and p < ALPHA, (a, b, key, md, p)
    return md


def lower(a, b, key, tag=None):
    md, p = compare(a, b, key, tag)
    assert md < 0 and p < ALPHA, (a, b, key, md, p)
    return md


def alike(a, b, key, tag=None):
    md, p = compare(a, b, key, tag)
    assert p >= ALPHA, (a, b, key, md, p)
    return md


put("alpha", "1\\%")

# ---- the setting
put("seeds", SEEDS)
put("K", K)
put("M", P["M"])
put("N0", P["N0"])
put("N", P["N0"] * K * P["M"])
put("G-epoch", G_E)
put("G", 3 * G_E)
put("universe", S["universe"])
for k in ("THETA", "DECAY", "REINFORCE", "PREFIX", "UPTAKE", "MU", "MUT_W", "INIT_W", "CAP", "REPLACE", "TEST_RECORDS",
          "BANK_CANDIDATES", "BANK_EVERY", "ARCH_DEPOSIT", "ARCH_READS", "ARCH_PERSIST", "BANK_PERSIST",
          "COMMONS_SUBMIT", "COMMONS_READS", "COMMONS_PERSIST", "CORRUPTION", "ETA", "SMOOTH", "APPEAL", "CAP_POWER",
          "BUDGET_FLOOR", "ACCESS_FLOOR", "TRUST_UP", "TRUST_DOWN", "TRUST_MIN", "MAINT_COST", "MAINT_MIN",
          "CLOSURE_DELAY", "SELF_COST", "RECOVERY_LEVEL", "RECOVERY_WINDOW"):
    put("p-" + k.lower().replace("_", "-"), f"{P[k]:g}")
put("partner", P["PARTNER"] + 1)
assert P["BUDGET_FLOOR"] >= P["MAINT_MIN"] * K / (P["N0"] * K * P["M"])    # the floor of Proposition 5 holds
put("recovery-last", G_E - P["RECOVERY_WINDOW"])

rows = []
for k in range(K):
    p1, p2 = S["practices"][str(k)]["epoch1"], S["practices"][str(k)]["epoch2"]
    rows.append(f"{k + 1} & {', '.join(p1['work'])} & {p1['review']} & {p1['note']} & {len(p1['needs'])} & "
                f"{', '.join(p2['work'])} & {len(p2['needs'])} \\\\")
(FIG / "practices.tex").write_text("% Written by numbers.py.\n\\def\\practicerows{" + "\n".join(rows) + "}\n",
                                   encoding="utf-8")
R1 = S["recognition"]["1"]
assert S["recognition"]["1"] == S["recognition"]["2"]                         # the rotation keeps mutual recognition
rec_rows = []
for k in range(K):
    rec_rows.append(f"{k + 1} & " + " & ".join(f"{x:.3f}".rstrip("0").rstrip(".") if x not in (0, 1) else f"{int(x)}"
                                              for x in R1[k]) + f" & {sum(R1[k]) / K:.3f} \\\\")
(FIG / "recognition.tex").write_text("% Written by numbers.py.\n\\def\\recognitionrows{" + "\n".join(rec_rows) + "}\n",
                                     encoding="utf-8")
row_means = [sum(r) / K for r in R1]
assert max(range(K), key=lambda i: row_means[i]) == 2                         # population 3 is recognised most widely
put("rec-top", 3)
put("rec-top-mean", fx(row_means[2], 3))
assert R1[2][4] == 1 and R1[4][4] == 1                                        # population 5 admits 3's cycles fully

# what the populations need after the change, against what the others held before it
work1 = {k: set(pe.EPOCH1[k][0]) for k in range(K)}
work2 = {k: set(pe.EPOCH2[k][0]) for k in range(K)}
assert all(any(w in work1[l] for l in range(K) if l != k) for k in range(K) for w in work2[k])
needs2 = [(k, n) for k in range(K) for n in sorted(pe.NEEDS[(2, k)])]
orphan = [(k, n) for k, n in needs2 if not any(pe.holds_under(n, pe.PRAC[(1, l)]) for l in range(K) if l != k)]
own = [(k, n) for k, n in orphan if pe.holds_under(n, pe.PRAC[(1, k)]) or
       all(any(b in pe.PRAC[(1, l)] for l in range(K)) for b in pe.path_bigrams(n))]
put("needs2", len(needs2))
put("needs2-orphan", len(orphan))
assert len(own) == len(orphan)                          # their transitions are held, some by the population's own practice


def survey_share(k, e=1):
    ns = sorted(pe.NEEDS[(e, k)])
    return sum(1 for n in ns if "P" in n or "S" in n) / len(ns)


# ---- per-arm medians over the seeds
def med(arm, e, key):
    return A[arm]["epochs"][str(e)][key][1]


def q13(arm, e, key):
    x = A[arm]["epochs"][str(e)][key]
    return x[0], x[2]


def rec_text(x):
    return "${>}" + str(G_E - P["RECOVERY_WINDOW"]) + "$" if x >= G_E else f"{x:g}"


for arm in A:
    s = short(arm)
    for e in (1, 2, 3):
        put(f"{s}-r{e}", fx(med(arm, e, "recall")))
        lo, hi = q13(arm, e, "recall")
        put(f"{s}-r{e}-q", f"{fx(lo)}--{fx(hi)}")
        put(f"{s}-p{e}", fx(med(arm, e, "precision")))
        put(f"{s}-w{e}", fx(med(arm, e, "worst_recall")))
        put(f"{s}-g{e}", fx(med(arm, e, "gini")))
        put(f"{s}-maxp{e}", fx(med(arm, e, "max_power")))
        if e > 1:
            rq = A[arm]["epochs"][str(e)]["recovery"]
            put(f"{s}-rec{e}", rec_text(rq[1]))
            put(f"{s}-cens{e}", pct(A[arm]["epochs"][str(e)]["censored_share"]))
    c = A[arm]["cost"]
    put(f"{s}-cost", f"{round((c['events'] + c['test_events']) / 1000):,}")
    put(f"{s}-withdrew", A[arm]["withdrew"])
    put(f"{s}-transferred", A[arm]["transferred"])
    ev, dv = runs(arm, "events"), runs(arm, "developed")
    put(f"{s}-epr", fx(sum(ev) / sum(dv), 1))

r = lambda a, e: med(a, e, "recall")                                           # noqa: E731
CARRIERS = ["records", "generators", "experience", "workspace"]
assert eco["B1"][:7] == ["none"] + CARRIERS + ["records-workspace", "all"]

# ---- Section 6.3: carriers through a change and its return
assert r("none", 2) < 0.35 and r("none", 3) < 0.35 and A["none"]["epochs"]["3"]["recovery"][1] >= G_E
higher("records", "none", "recall2")
higher("records", "none", "recall3")
assert r("records", 3) > 0.85
higher("generators", "none", "recall3")
lower("generators", "records", "recall3")
higher("experience", "none", "recall2")
higher("experience", "none", "recall3")
assert A["experience"]["epochs"]["2"]["recovery"][1] >= G_E                   # its median recovery stays censored
higher("workspace", "none", "recall2")
assert r("workspace", 2) > 0.85 and r("workspace", 3) > 0.85
lower("workspace", "records", "precision1")
alike("workspace", "records", "recall3")
higher("records-workspace", "workspace", "recall3")
alike("records-workspace", "workspace", "recall2")
higher("all", "records-workspace", "recall2")
higher("all", "records-workspace", "recall3")
for a in CARRIERS:
    for e in (2, 3):
        md, p = signed_rank(runs("all", f"recall{e}"), runs(a, f"recall{e}"))[2], \
            signed_rank(runs("all", f"recall{e}"), runs(a, f"recall{e}"))[1]
        assert md > 0 and p < ALPHA, (a, e)
put("ws-admit", pct(A["workspace"]["cost"]["admitted"] / A["workspace"]["cost"]["submitted"]))

# integrity and persistence
cu, cv = "records-corrupted-unverified", "records-corrupted-verified"
put("rcu-altered", f"{A[cu]['cost']['archive_altered_taken']:,.0f}")
put("rcv-detected", f"{A[cv]['cost']['archive_detected']:,.0f}")
higher(cv, cu, "precision3")
higher(cu, cv, "recall2")
higher("records", cu, "recall3")
higher("records", cv, "recall3")
pers = eco["persistence"]
arms_p = [f"records-a{a:g}" for a in pers]
p_r3 = [r(a, 3) for a in arms_p]
p_r2 = [r(a, 2) for a in arms_p]
p_p2 = [med(a, 2, "precision") for a in arms_p]
assert all(x < y for x, y in zip(p_r3, p_r3[1:]))                            # recovery rises with persistence
higher(arms_p[-1], arms_p[0], "recall3", "pers-r3")
lower(arms_p[-1], arms_p[0], "precision2", "pers-p2")
z_pp, p_pp = page_test([runs(a, "precision2") for a in reversed(arms_p)])     # a falling trend in the persistence
assert p_pp < ALPHA
put("pers-p2-page-z", fx(z_pp))
put("pers-p2-page-p", pfmt(p_pp))
assert not all(x > y for x, y in zip(p_p2, p_p2[1:]))                        # the medians fall unevenly
alike(arms_p[-1], arms_p[0], "recall2", "pers-r2")
z_r2, p_r2_two = page_test([runs(a, "recall2") for a in arms_p])
p_r2_two = math.erfc(abs(z_r2) / math.sqrt(2))
assert p_r2_two >= ALPHA
put("pers-r2-page-p", pfmt(p_r2_two))
put("pers-lo", f"{pers[0]:g}")
put("pers-hi", f"{pers[-1]:g}")
put("pers-r3-lo", fx(p_r3[0]))
put("pers-r3-hi", fx(p_r3[-1]))
put("pers-p2-lo", fx(p_p2[-1]))
put("pers-p2-hi", fx(p_p2[0]))
put("pers-r2-lo", fx(min(p_r2)))
put("pers-r2-hi", fx(max(p_r2)))


def bars(arms, e, key, shift):
    """Medians with their interquartile ranges, each series shifted a little along the axis so that bars stay apart."""
    out = []
    for a, x in zip(pers, arms):
        q1, m, q3 = A[x]["epochs"][str(e)][key]
        out.append(f"({shift / (1 - a):.2f},{m:.3f}) += (0,{q3 - m:.3f}) -= (0,{m - q1:.3f})")
    return " ".join(out)


(FIG / "persistence.tex").write_text(
    "% Written by numbers.py.\n"
    "\\def\\persrthree{" + bars(arms_p, 3, "recall", 1.0) + "}\n"
    "\\def\\perspprectwo{" + bars(arms_p, 2, "precision", 0.87) + "}\n"
    "\\def\\persrtwo{" + bars(arms_p, 2, "recall", 1.15) + "}\n", encoding="utf-8")

# ---- Section 6.5: relations of power
B2 = eco["B2"]
assert B2[:6] == ["all", "trust", "admission", "admission-access", "adaptive", "accountable"]
assert med("trust", 3, "trust") < med("trust", 1, "trust") < 1
put("trust-t1", fx(med("trust", 1, "trust")))
put("trust-t3", fx(med("trust", 3, "trust")))
lower("trust", "all", "recall2")
for a in ("admission", "admission-access", "adaptive"):
    assert A[a]["epochs"]["3"]["winners"][2] == SEEDS and med(a, 3, "max_power") > 0.99
put("adm-wins3", A["admission"]["epochs"]["3"]["winners"][2])
put("ad-wins3", A["adaptive"]["epochs"]["3"]["winners"][2])
d_adm2 = lower("admission", "all", "recall2")
assert -0.03 < d_adm2 and r("admission", 2) > 0.9 and r("admission", 3) > 0.95
assert A["admission"]["cost"]["commons_reads"] == A["all"]["cost"]["commons_reads"]   # access stays whole
d_acc = lower("admission-access", "admission", "recall2")
assert d_acc < -0.2 and r("admission-access", 3) > 0.9
put("admacc-reads", f"{A['admission-access']['cost']['commons_reads']:,.0f}")
put("all-reads", f"{A['all']['cost']['commons_reads']:,.0f}")
put("ad-reads", f"{A['adaptive']['cost']['commons_reads']:,.0f}")
assert r("adaptive", 2) < 0.25 and r("adaptive", 3) < 0.25
lower("adaptive", "admission-access", "recall2")
assert med("accountable", 3, "max_power") <= P["CAP_POWER"] + 1e-9
assert r("accountable", 2) > 0.85 and r("accountable", 3) > 0.9
higher("accountable", "admission-access", "recall2")
d2 = lower("accountable", "all", "recall2")
d3 = lower("accountable", "all", "recall3")
assert d2 > -0.03 and d3 > -0.03
put("acc-appeals", f"{A['accountable']['cost']['appeals']:,.0f}")
put("acc-appeals-won", f"{A['accountable']['cost']['appeals_won']:,.0f}")
put("acc-appeal-share", pct(A["accountable"]["cost"]["appeals_won"] / A["accountable"]["cost"]["appeals"]))
put("acc-wins3", A["accountable"]["epochs"]["3"]["winners"][2])

# ---- Section 6.6: dependence
da, dc = "dependence-adaptive", "dependence-closure"
assert A[da]["withdrew"] == SEEDS and A[dc]["transferred"] == SEEDS
assert A["dependence-fixed"]["withdrew"] == 0 and A["dependence-accountable"]["withdrew"] == 0
assert r(da, 3) == 0 and r(dc, 3) > 0.15
assert r("dependence-fixed", 3) > 0.9 and r("dependence-accountable", 3) > 0.9
put("depad-svc1", pct(A[da]["epochs"]["1"]["service_off"][1]))
put("depad-wins1", A[da]["epochs"]["1"]["winners"][2])
svc = runs(da, "service")
win3 = runs(da, "winner3")
pr3 = runs(da, "pop_recall3")
lacking = [i for i in range(SEEDS) if svc[i][2] == 0.0]
partner_won = [i for i in range(SEEDS) if win3[i] == P["PARTNER"]]
starved = [i for i in lacking if win3[i] != P["PARTNER"]]
for i in starved:                       # the dominant population meets no more than what needs no survey
    w = win3[i]
    assert survey_share(w) > 0 and pr3[i][w] <= 1 - survey_share(w) + 0.02, (i, w, pr3[i][w])
put("depad-lacking3", len(lacking))
put("depad-starved", len(starved))
put("depad-starved-none", sum(1 for i in starved if pr3[i][win3[i]] == 0))
put("depad-partner-won", len(partner_won))
assert survey_share(2) == 1.0                                               # population 3's returning practice
put("depad-pop3-starved", sum(1 for i in starved if win3[i] == 2))
put("depad-starved-other", sum(1 for i in starved if win3[i] != 2))
assert all(0.4 < pr3[i][win3[i]] for i in starved if win3[i] != 2)                # about half, the share without a survey
assert all(pr3[i][2] == 0 for i in starved if win3[i] == 2)
returned = [i for i in range(SEEDS) if svc[i][2] > 0 and win3[i] != P["PARTNER"]]
put("depad-svc-returned", len(returned))

# ---- Section 6.7: the regimes ordered by evidence
MEAS = ("adapt", "recover", "worst", "equal")


def measures(a):
    p = A[a]["per_run"]
    return {"adapt": p["recall2"], "recover": p["recall3"],
            "worst": [min(x, y) for x, y in zip(p["worst_recall2"], p["worst_recall3"])],
            "equal": [1 - (x + y) / 2 for x, y in zip(p["gini2"], p["gini3"])],
            "cheap": [-x for x in p["events"]]}


Mm = {a: measures(a) for a in B2}


def better(x, y, m):
    z, p, md = signed_rank(Mm[x][m], Mm[y][m])
    return p < ALPHA and (md > 0 or (md == 0 and z > 0))


def dominance(ms):
    return {(x, y) for x, y in itertools.permutations(B2, 2)
            if any(better(x, y, m) for m in ms) and not any(better(y, x, m) for m in ms)}


dom = dominance(MEAS)
assert all((x, z) in dom for (x, y) in dom for (y2, z) in dom if y2 == y and x != z)       # transitive
assert not any((y, x) in dom for (x, y) in dom)                                             # antisymmetric
put("order-regimes", len(B2))
put("order-pairs", len(dom))
put("order-all-pairs", len(B2) * (len(B2) - 1) // 2)
top = [a for a in B2 if not any((b, a) in dom for b in B2)]
assert top == ["all"]
# the order is a weak order: incomparability is an equivalence, and its classes are ranked
tiers, left = [], list(B2)
while left:
    t = [a for a in left if not any((b, a) in dom for b in left)]
    tiers.append(t)
    left = [a for a in left if a not in t]
for i, t in enumerate(tiers):
    for x, y in itertools.combinations(t, 2):
        assert (x, y) not in dom and (y, x) not in dom
    for u in tiers[i + 1:]:
        assert all((x, y) in dom for x in t for y in u), (t, u)
put("order-tiers", len(tiers))
dom5 = dominance(MEAS + ("cheap",))
put("order-pairs-cost", len(dom5))
assert len(dom5) < len(dom)
# the concentrated regimes develop as many records, each shorter
for a in ("adaptive", da):
    assert abs(statistics.median(runs(a, "developed")) / statistics.median(runs("all", "developed")) - 1) < 0.02
    assert sum(runs(a, "events")) / sum(runs(a, "developed")) < sum(runs("all", "events")) / sum(runs("all", "developed")) - 0.5
for a in B2:
    s = short(a)
    put(f"{s}-m-worst", fx(statistics.median(Mm[a]["worst"])))

LABEL = {"all": "fixed relations", "trust": "trust adapting", "admission": "power over\\\\ admission",
         "admission-access": "power over\\\\ admission and access", "adaptive": "power over admission,\\\\ access and budget",
         "accountable": "accountable\\\\ power", "dependence-fixed": "dependence,\\\\ fixed relations",
         "dependence-adaptive": "dependence,\\\\ unaccountable power", "dependence-closure": "dependence,\\\\ with closure",
         "dependence-accountable": "dependence,\\\\ accountable power"}
tint = {}
for a in B2:
    w = statistics.median(Mm[a]["worst"])
    tint[a] = "bad" if w < 0.1 else ("good" if w >= 0.8 else "reg")
put("tint-good", "0.8")
put("tint-bad", "0.1")
assert {tint[a] for a in B2} == {"bad", "good", "reg"}
fig = ["% Written by numbers.py: the regimes in tiers of the order decided across seeds.",
       "\\begin{tikzpicture}[x=1cm, y=1cm,",
       "  reg/.style={draw=ink, fill=paperfill, rounded corners=2pt, inner sep=3pt, font=\\scriptsize, align=center,"
       " minimum width=31mm, minimum height=9mm},",
       "  bad/.style={reg, fill=rosepale}, good/.style={reg, fill=sagepale},",
       "  tier/.style={draw=ink!35, dashed, rounded corners=4pt, inner sep=4pt},",
       "  dom/.style={-{Stealth[length=1.8mm]}, ink!70, thick}]"]
gap, step = 3.6, 1.55
for i, t in enumerate(tiers):
    n = len(t)
    for j, a in enumerate(t):
        x = (j - (n - 1) / 2) * gap
        fig.append(f"\\node[{tint[a]}] (n{i}x{j}) at ({x:.2f},{-i * step:.2f}) {{{LABEL[a]}}};")
    fig.append(f"\\node[tier, fit={' '.join(f'(n{i}x{j})' for j in range(n))}] (t{i}) {{}};")
for i in range(len(tiers) - 1):
    fig.append(f"\\draw[dom] (t{i}.south) -- (t{i + 1}.north);")
fig.append("\\end{tikzpicture}")
(FIG / "order.tex").write_text("\n".join(fig) + "\n", encoding="utf-8")


# ---- trajectories for the figures
def series(arm, key="recall", step=2):
    ys = A[arm]["series"][key]
    return " ".join(f"({g},{ys[g]:.3f})" for g in range(0, len(ys), step)) + f" ({len(ys) - 1},{ys[-1]:.3f})"


def macro(arm):
    nm = short(arm).replace("-", "")
    assert nm.isalpha(), nm
    return nm


lines = []
for arm in ("none", "records", "generators", "experience", "workspace", "records-workspace", "all", "admission",
            "admission-access", "adaptive", "accountable", "dependence-fixed", "dependence-adaptive",
            "dependence-closure", "dependence-accountable"):
    lines.append(f"\\def\\tr{macro(arm)}{{{series(arm)}}}")
for arm in ("admission", "admission-access", "adaptive", "accountable"):
    lines.append(f"\\def\\pw{macro(arm)}{{{series(arm, 'max_power')}}}")
for arm in ("dependence-adaptive", "dependence-closure"):
    lines.append(f"\\def\\sv{macro(arm)}{{{series(arm, 'service')}}}")
for arm in ("adaptive", "accountable"):
    for k in range(K):
        ys = A[arm]["series"]["pop_recall"][k]
        lines.append(f"\\def\\pop{macro(arm)}{chr(97 + k)}{{" + " ".join(f"({g},{ys[g]:.3f})" for g in range(0, len(ys), 2))
                     + f" ({len(ys) - 1},{ys[-1]:.3f})}}")
(FIG / "trajectories.tex").write_text("% Written by numbers.py.\n" + "\n".join(lines) + "\n", encoding="utf-8")

# ---- checks of the propositions
lt = chk["lifetime"]
assert all(lt["grid"].values()) and lt["max_abs_z"] < 3.5
put("lt-settings", lt["settings"])
put("lt-n", lt["lifetimes_each"])
put("lt-z", fx(lt["max_abs_z"]))
pts = {}
for row in lt["rows"]:
    if abs(row["l"] - 0.3) < 1e-9:
        pts.setdefault(row["a"], []).append((row["u"], row["simulated"]))
(FIG / "lifetime.tex").write_text(
    "% Written by numbers.py.\n" + "\n".join(
        f"\\def\\ltpts{['zero', 'half', 'nine'][i]}{{" + " ".join(f"({u:g},{v:.3f})" for u, v in sorted(pts[a])) + "}"
        for i, a in enumerate(sorted(pts))) + "\n", encoding="utf-8")
assert sorted(pts) == [0.0, 0.5, 0.9]
tr = chk["transfer"]
assert tr["positive_never_shrinks_valid"] and tr["negative_never_enlarges_invalid"] and tr["harmless_iff_held_allowed_within_source"]
put("tr-trials", tr["trials"])
put("tr-events", tr["max_events"])
put("tr-pos-grew", tr["positive_enlarged_invalid_in"])
put("tr-neg-harm", tr["negative_removed_allowed_in"])
pw = chk["power"]
c1, c2, c3, c4 = pw["c1"], pw["c2"], pw["c3"], pw["c4"]
put("c1-n", c1["instances"])
put("c1-ret", c1["returned"])
assert c1["max_multiplier"] < 1 and c1["instances"] - c1["returned"] == len(c1.get("exceptions", []))
assert all(x["returns_from_within_0.01"] for x in c1.get("exceptions", []))
if c1.get("exceptions"):
    ex = c1["exceptions"][0]
    put("c1-ex-self", fx(ex["resident_self"], 3))
    put("c1-ex-inv", fx(ex["largest_invader"], 3))
put("c2-n", c2["instances"])
put("c2-ok", c2["predicted"])
assert c2["predicted"] == c2["instances"]
assert c3["winner"] == 2
put("c3-winner", c3["winner"] + 1)
put("c4-n", c4["instances"])
put("c4-ok", c4["vertex_stable"])
put("c4-ret", c4["returned"])
put("c4-steps", f"{c4['max_steps']:,}")
put("c4-mult", fx(c4["max_multiplier"], 4))
assert c4["vertex_stable"] == c4["instances"] == c4["returned"]
assert all(x["holding"] >= x["at_least"] for x in c4["cap"])

# the text gives one p for two comparisons where both print alike
for x, y in (("p-records-rcu-recall3", "p-records-rcv-recall3"), ("p-accountable-all-recall2", "p-accountable-all-recall3"),
             ("p-all-rws-recall2", "p-all-rws-recall3")):
    assert V[x] == V[y], (x, y)

lines = ["% Written by numbers.py from the prototypes' results; do not edit."]
lines += [f"\\setval{{{k}}}{{{v}}}" for k, v in sorted(V.items())]
(HERE / "numbers.tex").write_text("\n".join(lines) + "\n", encoding="utf-8")
print(f"{len(V)} values written; tiers {tiers}; {len(dom)} pairs, {len(dom5)} with cost")
