"""Further studies behind the technical note *Towards Simulators of Emerging Computing and Their Energy Profiling from an Integrative Dynamical Systems View*: what moves its verdicts, how they hold
as problems grow, and how the reservoirs' results hold over seeds.

    python3 research/experiments/2026-12-11-from-the-primitive-to-the-wall-plug/further.py

It reads ``results/accounts.json`` (written by ``run.py``) and asks the physical-computing engines, through
``science.physical_computing``, for the rest; it writes ``results/further.json``. Most studies book the saved workloads again
through the ledger alone, with figures of one side or the other changed; the studies of size and of seeds run the
experiments again. Every figure changed here is said to be changed, and the scenarios' own figures (a hard-wired circuit, a
digital annealer, the delay line that beat a reservoir) are declared below with their reasons; none is a measurement.

The studies, each a key of the output:

``baseline``       the digital baseline's own account, stage by stage, for every comparison: its arithmetic's share.
``precision``      every comparison made against the fp32 baseline made again against the int8 one.
``improved``       the baseline made cheaper by factors, in its arithmetic alone, its overheads alone, its making alone, or
                   all of them.
``hardwired``      every comparison made against a hard-wired circuit at 45 nm (no instruction stream, a small block's
                   leakage at idle), declared here.
``utilisation``    every comparison with the substrate's and the baseline's utilisation each fixed, on a grid.
``midpoints``      every interval of both sides pinned at its geometric midpoint: the verdict a point estimate would give.
``measurement``    for every comparison and every declared interval on either side, the verdicts with that figure pinned
                   at either end of its interval: which single measurement could decide a verdict, and which must.
``algorithm``      verdicts whose baseline is a direct algorithm (exhaustive search) or the emulation of a reservoir that a
                   delay line beats, made again against a digital heuristic at the substrate's own odds, or against the line.
``sizes``          experiments with a size, run over it: the ratio and the run's own correctness as the problem grows.
``seeds``          every reservoir run over twenty seeds, against its linear twin and its delay line.
``one_task``       one task carried onto three substrates (an N × N matrix–vector product on an interferometer mesh, a
                   memristive crossbar and ch. 33's lossy product of light): each against one digital baseline doing the
                   same real product, and each against the others, figures they declare alike taken as one figure.
``errors_on``      the mesh and the crossbar with their own errors switched on (the mesh's phase and splitter errors drawn at
                   fabrication, its insertion loss off so that a uniform loss a detector's gain removes is not counted;
                   the crossbar's cycle-to-cycle spread of conductance, and its converter's bits), over sizes and ten
                   seeds: each one's error of the realised product as the problem grows.
``reservoir_sizes`` every reservoir with a size (nodes, cells, vessels, qubits) run over it on five seeds, against its
                   linear twin and its delay line: the gain as the reservoir grows.
``reservoir_noise`` the reservoirs that declare a noise of observation (and the quantum reservoir's finite shots), run over
                   it on five seeds: the gain as the noise rises.
``trajectories``   one run of one experiment of each family at its defaults, kept with the series it draws: the gallery
                   of the families' dynamics.
``matched_accuracy`` the crossbar booked at each width of its converter (the extra bits its profile then declares) against the
                   one task's common digital product, beside the error each width leaves: the energy of the bits that hold
                   its error within a tolerance.

    python3 further.py --only one_task     runs one study and merges it into the existing results/further.json
"""

from __future__ import annotations

import copy
import json
import math
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import physical_computing as pc  # noqa: E402

RESULTS = HERE / "results"
ROWS = json.loads((RESULTS / "accounts.json").read_text(encoding="utf-8"))
COMPARED = [r for r in ROWS if (r.get("comparison") or {}).get("verdict") in ("superior", "inferior", "undecided")]

U_GRID = [0.01, 0.1, 0.5, 0.9, 1.0]
FACTORS = [1, 3, 10, 30, 100, 1000]
SEEDS = list(range(1, 21))

# The baseline's figures by what they are: its arithmetic, its overheads around the arithmetic, its making.
ARITHMETIC = ["core_energy_per_operation"]
OVERHEADS = ["control_power", "memory_energy_per_bit", "idle_power"]
MAKING = ["fabrication_energy"]

# A hard-wired circuit at 45 nm, declared for this study (grade C): the int8 baseline's arithmetic, with no instruction
# stream, registers and a small SRAM in place of a memory hierarchy, a block's leakage at idle and its share of a die.
HARDWIRED = {
    "control_power": {"value": 0, "grade": "C", "source": "declared for this study",
                      "reason": "a hard-wired circuit has no instruction stream: its control is its wiring"},
    "memory_energy_per_bit": {"value": [1e-14, 1.6e-13], "grade": "C",
                              "source": "declared for this study: a register (about 10 fJ a bit) to a small SRAM (Horowitz's 0.16 pJ)"},
    "idle_power": {"value": [1e-6, 1e-4], "grade": "C",
                   "source": "declared for this study: the leakage of a block of 10^3 to 10^5 gates at 45 nm, about 1 nW a gate"},
    "fabrication_energy": {"value": [3.6e4, 3.6e5], "grade": "C",
                           "source": "declared for this study: a block's share of a die, 0.01 to 0.1 kWh"},
}

# One task on three substrates: an N × N matrix–vector product, the parameter that sets N in each, and the sizes run.
ONE_TASK = {"photonics.mesh": "modes", "memristive.crossbar": "n", "photonics.conversion-wall": "width"}
ONE_SIZES = [4, 8, 16, 32]  # the mesh takes at most 32 modes
ONE_BASELINE = "digital.int8-45nm"
ONE_CHECKS = 6  # random interior points of the tied figures per pair and size, held to the vertices' range

# Experiments with a size, and the sizes run.
SIZES = {
    "photonics.mesh": ("modes", [2, 4, 8, 16, 32]),
    "memristive.crossbar": ("n", [4, 8, 16, 32, 64]),
    "photonics.conversion-wall": ("width", [4, 16, 64, 256, 1024, 4096]),
    "photonics.pre-adc": ("side", [16, 32, 64, 128, 256]),
    "photonics.diffractive-network": ("pixels", [4, 8, 12, 16, 20, 24]),
    "probabilistic.pbits": ("n", [6, 8, 10, 12, 14, 16, 18, 20]),
    "analogue.oscillator-ising": ("n", [6, 8, 10, 12, 14]),
    "photonics.coherent-ising": ("spins", [4, 8, 12, 16, 20]),
    "quantum.ising-reservoir": ("qubits", [2, 3, 4, 5, 6]),
    "photonics.delay-reservoir": ("nodes", [5, 10, 25, 50, 100, 200]),
}

# The reservoirs, with the values the note compares (as values.py's RES).
RESERVOIRS = [
    ("photonics.delay-reservoir", "NARMA10", "nrmse", ["twin", "line"]),
    ("chemical.bz-reservoir", "NARMA10", "nrmse", ["twin", "line"]),
    ("analogue.reservoir", "NARMA10", "nrmse", ["twin", "delay"]),
    ("thermal.waste-heat-reservoir", "NARMA10", "nrmse", ["twin", "line"]),
    ("mechanical.elastic-reservoir", "NARMA10", "nrmse", ["twin", "line"]),
    ("infrastructure.district-heating", "NARMA10", "nrmse", ["line", "line5"]),
    ("living.microcosm", "NARMA10", "narma10", ["narma10_best"]),
    ("living.microcosm", "NARMA2", "narma2", ["narma2_best"]),
    ("living.microcosm", "the input's square", "square", ["square_best"]),
    ("spintronics.oscillator-reservoir", "NARMA2", "nrmse", ["twin", "line"]),
    ("quantum.ising-reservoir", "NARMA2", "nrmse", ["twin", "line"]),
    ("fluids.channel-reservoir", "EC2's target", "nrmse", ["twin_best", "line"]),
    ("fluids.wave-tank", "XOR of two bits", "nrmse", ["twin", "line"]),
    ("geophysical.seismic-coda", "a deep stratum's change", "coda_nrmse", ["direct_nrmse", "delay_nrmse"]),
]

CATALOGUE = {e["id"]: e for e in pc.catalogue()}


# ---- helpers ------------------------------------------------------------------------------------------------------------

def gmid(lo: float, hi: float) -> float:
    return math.sqrt(lo * hi) if lo > 0 and hi > 0 else 0.5 * (lo + hi)


def interval_keys(p: dict) -> dict[str, tuple[float, float]]:
    out = {}
    for k, v in (p.get("parameters") or {}).items():
        x = v.get("value") if isinstance(v, dict) else v
        if isinstance(x, list) and len(x) == 2 and x[0] != x[1]:
            out[k] = (float(x[0]), float(x[1]))
    return out


def scaled(p: dict, keys: list[str], f: float, why: str) -> dict:
    """A copy of profile p with the named keys divided by f, each saying so."""
    q = copy.deepcopy(p)
    for k in keys:
        v = q["parameters"].get(k)
        if not v:
            continue
        x = v["value"]
        v["value"] = [x[0] / f, x[1] / f] if isinstance(x, list) else x / f
        v["source"] = f"{why}: divided by {f:g} (was {x}, {v.get('source', '')})"
    return q


def pinned(p: dict, values: dict[str, float]) -> dict:
    q = copy.deepcopy(p)
    for k, x in values.items():
        v = q["parameters"].setdefault(k, {"grade": "C"})
        was = v.get("value")
        v["value"] = x
        v["source"] = f"pinned here at {x:g} (was {was})"
    return q


def compare(sub: dict | str, base: dict | str, workload: dict, baseline_workload: dict | None = None,
            rule: str = "none") -> dict:
    """The comparison of one result booked again from its saved workload: under the experiment's own rule for the
    repetitions (the substrate repeats until it succeeds or averages to its target; the baseline, exact, is booked once)."""
    a = pc.account(sub, workload, rule=rule, baseline=base, baseline_workload=baseline_workload)
    c = a.get("comparison") or {}
    return {"ratio": c.get("ratio"), "verdict": c.get("verdict"), "standing": c.get("standing"),
            "core_ratio": c.get("core_ratio"), "core_verdict": c.get("core_verdict"),
            "substrate_missing": c.get("substrate_missing"), "baseline_missing": c.get("baseline_missing"),
            "total": (a.get("account") or {}).get("total"), "repetitions": (a.get("account") or {}).get("repetitions"),
            "baseline_total": ((c.get("baseline_account") or {}).get("total")),
            "baseline_workload": c.get("baseline_workload")}


def RULE(r: dict) -> str:
    return r["account"].get("rule") or "none"


def profiles_of(r: dict) -> tuple[dict, dict]:
    return pc.profile(r["profile"]), pc.profile(r["baseline"])


def short(c: dict) -> dict:
    return {"ratio": c["ratio"], "verdict": c["verdict"]}


# ---- the studies --------------------------------------------------------------------------------------------------------

def reproduced() -> dict:
    """Every saved comparison booked again from its saved workload: the studies below change figures of this booking, so
    it must first give back what the run gave."""
    worst = 0.0
    for r in COMPARED:
        c = compare(r["profile"], r["baseline"], r["workload"], rule=RULE(r))
        assert c["verdict"] == r["comparison"]["verdict"], (r["experiment"], c["verdict"], r["comparison"]["verdict"])
        for x, y in zip(c["ratio"], r["comparison"]["ratio"]):
            worst = max(worst, abs(x / y - 1))
    assert worst < 1e-9, worst
    return {"comparisons": len(COMPARED), "worst_relative_difference": worst}


def baseline_anatomy() -> list[dict]:
    out = []
    for r in COMPARED:
        a = pc.account(r["profile"], r["workload"], rule=RULE(r), baseline=r["baseline"])
        b = a["comparison"]["baseline_account"]
        out.append({"experiment": r["experiment"], "baseline": r["baseline"],
                    "operations": a["comparison"]["baseline_workload"]["operations"],
                    "duration": a["comparison"]["baseline_workload"]["duration"],
                    "total": b["total"], "total_mid": b["total_mid"], "core": b["core"], "core_share": b.get("core_share"),
                    "dominant": b["dominant"], "stages": {s["stage"]: s["mid"] for s in b["stages"] if s.get("present")}})
    return out


def precision() -> list[dict]:
    out = []
    for r in COMPARED:
        if r["baseline"] != "digital.fp32-45nm":
            continue
        c = compare(r["profile"], "digital.int8-45nm", r["workload"], rule=RULE(r))
        out.append({"experiment": r["experiment"], "fp32": short(r["comparison"]), "int8": short(c)})
    return out


def improved() -> dict:
    modes = {"arithmetic": ARITHMETIC, "overheads": OVERHEADS, "making": MAKING, "all": ARITHMETIC + OVERHEADS + MAKING}
    out: dict = {m: {} for m in modes}
    for r in COMPARED:
        base = pc.profile(r["baseline"])
        for m, keys in modes.items():
            out[m][r["experiment"]] = []
            for f in FACTORS:
                c = compare(r["profile"], scaled(base, keys, f, f"a better baseline ({m})"), r["workload"], rule=RULE(r))
                out[m][r["experiment"]].append({"factor": f, **short(c)})
    return out


def hardwired() -> list[dict]:
    out = []
    for r in COMPARED:
        base = copy.deepcopy(pc.profile("digital.int8-45nm"))
        base["id"] = "study.hardwired-45nm"
        base["title"] = "A hard-wired circuit at 45 nm, 8-bit (declared for this study)"
        base["parameters"].update(copy.deepcopy(HARDWIRED))
        c = compare(r["profile"], base, r["workload"], rule=RULE(r))
        out.append({"experiment": r["experiment"], "matched": short(r["comparison"]), "hardwired": short(c),
                    "hardwired_total": c["baseline_total"], "standing": c["standing"]})
    return out


def utilisation() -> list[dict]:
    out = []
    for r in COMPARED:
        sub, base = profiles_of(r)
        grid = []
        for us in U_GRID:
            for ub in U_GRID:
                c = compare(pinned(sub, {"utilisation": us}), pinned(base, {"utilisation": ub}), r["workload"], rule=RULE(r))
                grid.append({"substrate": us, "baseline": ub, **short(c)})
        out.append({"experiment": r["experiment"], "declares_idle": "idle_power" in sub["parameters"],
                    "declares_lifetime": "lifetime" in sub["parameters"], "grid": grid})
    return out


def midpoints() -> list[dict]:
    out = []
    for r in COMPARED:
        sub, base = profiles_of(r)
        ps = {k: gmid(*v) for k, v in interval_keys(sub).items()}
        pb = {k: gmid(*v) for k, v in interval_keys(base).items()}
        c = compare(pinned(sub, ps), pinned(base, pb), r["workload"], rule=RULE(r))
        out.append({"experiment": r["experiment"], "interval": short(r["comparison"]), "midpoint": short(c),
                    "pinned": len(ps) + len(pb)})
    return out


def measurement() -> list[dict]:
    out = []
    for r in COMPARED:
        sub, base = profiles_of(r)
        rows = []
        for side, prof in (("substrate", sub), ("baseline", base)):
            for k, (lo, hi) in interval_keys(prof).items():
                ends = []
                for x in (lo, gmid(lo, hi), hi):
                    p2 = pinned(prof, {k: x})
                    c = compare(p2, base, r["workload"], rule=RULE(r)) if side == "substrate" else compare(sub, p2, r["workload"], rule=RULE(r))
                    ends.append(short(c))
                rows.append({"side": side, "key": k, "interval": [lo, hi], "grade": prof["parameters"][k].get("grade"),
                             "at_lo": ends[0], "at_mid": ends[1], "at_hi": ends[2]})
        out.append({"experiment": r["experiment"], "verdict": r["comparison"]["verdict"], "ratio": r["comparison"]["ratio"],
                    "keys": rows})
    return out


def annealer_workload(w: dict, sweeps: float, edges: float, n: float, success: float, repetitions: float) -> dict:
    """A digital annealer on the same graph, at the substrate's own odds per anneal and so run as many times as the
    substrate for the same confidence (the baseline is booked once, so its repetitions are in its operations): a sweep
    updates the n spins, each by its local field over its neighbours (two operations an edge end), βI, a rational tanh of
    20 operations, a draw of 7 and a comparison (29 in all, as the p-bits' digital annealer counts them); the couplings
    read once a sweep at 8 bits."""
    ops = repetitions * sweeps * (4.0 * edges + 29.0 * n)
    return {"duration": ops / 1e9, "operations": ops, "samples_in": 0, "samples_out": 0, "bits_in": w.get("bits_in") or 0,
            "bits_out": w.get("bits_out") or 0, "erased_bits": 0,
            "memory_bits": repetitions * sweeps * 8.0 * 2.0 * edges,
            "source": f"a digital annealer of {sweeps:g} sweeps at the substrate's success {success:.3g}, run {repetitions:g} times"}


def line_workload(w: dict, taps: float, why: str) -> dict:
    """The delay line that beat the reservoir: per sample, its readout's taps multiply–accumulates (two operations each),
    its weights read at 32 bits and its taps kept at 32 bits."""
    ops = 2.0 * taps
    return {"duration": ops / 1e9, "operations": ops, "samples_in": 0, "samples_out": 0, "bits_in": w.get("bits_in") or 0,
            "bits_out": w.get("bits_out") or 0, "erased_bits": 0, "memory_bits": 2 * 32.0 * taps, "source": why}


def algorithm() -> dict:
    out: dict = {"annealer": [], "line": []}
    # Exhaustive search against a digital annealer at the oscillators' own odds.
    for exp, size in (("analogue.oscillator-ising", "n"),):
        for n in SIZES[exp][1]:
            r = pc.run_account(exp, params={size: n})
            w = r["result"]["workload"]
            p = w.get("success")
            acc = r["energy"]["account"]
            reps = acc["repetitions"][1]
            row = {"experiment": exp, "size": n, "exhaustive": short(r["energy"]["comparison"]), "success": p,
                   "repetitions": acc["repetitions"], "rule": acc["rule"], "annealers": []}
            if p:
                edges = w["samples_in"]
                for s in (10, 100, 1000):
                    c = compare(CATALOGUE[exp]["profile"], CATALOGUE[exp]["baseline"], w,
                                annealer_workload(w, s, edges, n, p, reps), rule=acc["rule"])
                    assert c["ratio"] and c["repetitions"] == acc["repetitions"]
                    row["annealers"].append({"sweeps": s, **short(c), "operations": c["baseline_workload"]["operations"]})
            out["annealer"].append(row)
    # Reservoirs whose verdict is superior or undecided, against the delay line that beat them (a cheaper baseline can
    # only lower a verdict, so the inferior are left as they are).
    for exp, task, k, bks in RESERVOIRS:
        r = next((x for x in COMPARED if x["experiment"] == exp), None)
        if r is None or r["comparison"]["verdict"] == "inferior":
            continue
        vals = {v["id"]: v["value"] for v in r["values"]}
        best = min(bks, key=lambda b: vals[b])
        taps = next((p.get("value") for p in CATALOGUE[exp]["params"] if p["id"] in ("nodes", "taps")), None)
        c = compare(r["profile"], r["baseline"], r["workload"],
                    line_workload(r["workload"], taps, f"a delay line of {taps} taps, which beat the reservoir"), rule=RULE(r))
        out["line"].append({"experiment": exp, "task": task, "reservoir": vals[k], "best_baseline": best,
                            "best_value": vals[best], "taps": taps, "emulation": short(r["comparison"]), "line": short(c),
                            "line_operations": c["baseline_workload"]["operations"],
                            "emulation_operations": r["workload"].get("digital_operations")})
    return out


def sizes() -> dict:
    out = {}
    for exp, (key, values) in SIZES.items():
        rows = []
        for v in values:
            t0 = time.time()
            r = pc.run_account(exp, params={key: v})
            res, en = r.get("result") or {}, r.get("energy") or {}
            c, a = en.get("comparison") or {}, en.get("account") or {}
            w = res.get("workload") or {}
            rows.append({"size": v, "seconds": round(time.time() - t0, 2), "verdict": c.get("verdict"), "ratio": c.get("ratio"),
                         "core_verdict": c.get("core_verdict"), "core_ratio": c.get("core_ratio"), "standing": c.get("standing"),
                         "total": a.get("total"), "core": a.get("core"), "core_share": a.get("core_share"),
                         "dominant": a.get("dominant"), "repetitions": a.get("repetitions"),
                         "baseline_total": ((c.get("baseline_account") or {}).get("total")),
                         "digital_operations": w.get("digital_operations"), "run_error": w.get("run_error"),
                         "success": w.get("success"), "duration": w.get("duration"),
                         "claims": [{"id": x["id"], "verdict": x["verdict"]} for x in res.get("claims") or []],
                         "values": {x["id"]: x["value"] for x in res.get("values") or [] if isinstance(x.get("value"), (int, float))}})
            print(f"  size {exp:34s} {key}={v:<6} {rows[-1]['verdict'] or '-':10s} {rows[-1]['seconds']:6.2f} s", flush=True)
        out[exp] = {"key": key, "rows": rows}
    return out


def seeds() -> dict:
    out = {}
    for exp in dict.fromkeys(e for e, *_ in RESERVOIRS):
        rows = []
        for seed in SEEDS:
            try:
                res = pc.run(exp, {"seed": seed})
            except pc.EngineError as e:  # a stream on which the task itself diverges (NARMA10 can): kept, with its reason
                rows.append({"seed": seed, "error": str(e)})
                continue
            res = res.get("result") or {}
            rows.append({"seed": seed, "values": {v["id"]: v["value"] for v in res.get("values") or []
                                                  if isinstance(v.get("value"), (int, float))}})
            assert rows[-1]["values"], (exp, seed)
        out[exp] = rows
        print(f"  seeds {exp:34s} {len(rows)} runs", flush=True)
    return out


def real_product(w: dict, n: int, bits: int = 8) -> dict:
    """The run's workload with its digital side set to the real N × N product at 8 bits: N² multiply–accumulates (two
    operations each), the N² weights and the two vectors read once. The crossbar's and the lossy product's own matched
    baselines are exactly this; the mesh's is a complex product in fp32, which is more than the common task asks."""
    q = dict(w)
    q["digital_operations"] = 2.0 * n * n
    q["digital_memory_bits"] = float(bits * (n * n + 2 * n))
    return q


def tied_keys(pa: dict, pb: dict) -> list[str]:
    """The figures two profiles declare over the same interval: taken as one figure when the two are compared."""
    ka, kb = interval_keys(pa), interval_keys(pb)
    return sorted(k for k in ka if k in kb and ka[k] == kb[k])


def total(p: dict, w: dict, rule: str) -> tuple[list[float], list[str]]:
    a = pc.account(p, w, rule=rule)["account"]
    return a["total"], a.get("missing") or []


def pair_range(pa: dict, pb: dict, A: dict, B: dict, tied: list[str], fix_a: dict, fix_b: dict) -> tuple[float, float]:
    """The exact range of A's total over B's with the named figures pinned on each side, the tied figures not pinned
    taken at every vertex of their box and the rest of each side apart (see one_task)."""
    import itertools
    ka, kb = interval_keys(pa), interval_keys(pb)
    free = [k for k in tied if k not in fix_a]
    lo, hi = math.inf, 0.0
    for corner in itertools.product(*[(ka[k][0], ka[k][1]) for k in free]):
        v = dict(zip(free, corner))
        ta, _ = total(pinned(pa, {**fix_a, **v}), A["workload"], A["rule"])
        tb, _ = total(pinned(pb, {**fix_b, **v}), B["workload"], B["rule"])
        lo, hi = min(lo, ta[0] / tb[1]), max(hi, ta[1] / tb[0])
    return lo, hi


def pair_verdict(lo: float, hi: float) -> str:
    return "cheaper" if hi < 1 else ("dearer" if lo > 1 else "undecided")


def one_task() -> dict:
    import itertools
    import random
    rng = random.Random(20261212)
    runs: dict = {}
    for exp, key in ONE_TASK.items():
        prof = pc.profile(CATALOGUE[exp]["profile"])
        for n in ONE_SIZES:
            r = pc.run_account(exp, params={key: n})
            res, acc = r["result"], r["energy"]["account"]
            w = real_product(res["workload"], n)
            c = compare(prof, ONE_BASELINE, w, rule=acc["rule"])
            runs[(exp, n)] = {"experiment": exp, "size": n, "workload": w, "rule": acc["rule"], "profile": prof,
                              "total": acc["total"], "missing": acc.get("missing") or [], "dominant": acc.get("dominant"),
                              "values": {x["id"]: x["value"] for x in res.get("values") or [] if isinstance(x.get("value"), (int, float))},
                              "claims": [{"id": x["id"], "verdict": x["verdict"]} for x in res.get("claims") or []],
                              "against_baseline": {k: c[k] for k in ("ratio", "verdict", "standing", "baseline_total", "total")}}
            print(f"  one task {exp:28s} N={n:<3} {c['verdict']}", flush=True)
    # one baseline for every substrate at a size: the same digital product
    for n in ONE_SIZES:
        bt = [runs[(e, n)]["against_baseline"]["baseline_total"] for e in ONE_TASK]
        assert all(abs(x[0] / bt[0][0] - 1) < 1e-12 and abs(x[1] / bt[0][1] - 1) < 1e-12 for x in bt), (n, bt)
    pairs = []
    for ea, eb in itertools.combinations(ONE_TASK, 2):
        pa, pb = pc.profile(CATALOGUE[ea]["profile"]), pc.profile(CATALOGUE[eb]["profile"])
        tied = tied_keys(pa, pb)
        ints = interval_keys(pa)
        for n in ONE_SIZES:
            A, B = runs[(ea, n)], runs[(eb, n)]
            # the enclosure that takes every figure apart
            loose = [A["total"][0] / B["total"][1], A["total"][1] / B["total"][0]]
            # the tied figures at each vertex, the rest of each side apart: exact at the vertex by Proposition 1, the two
            # sides then sharing no figure; the union over vertices is the exact range when the ratio is monotone in each
            # tied figure, which the interior points below test
            lo, hi = math.inf, 0.0
            for corner in itertools.product(*[(ints[k][0], ints[k][1]) for k in tied]):
                v = dict(zip(tied, corner))
                ta, _ = total(pinned(pa, v), A["workload"], A["rule"])
                tb, _ = total(pinned(pb, v), B["workload"], B["rule"])
                lo, hi = min(lo, ta[0] / tb[1]), max(hi, ta[1] / tb[0])
            for _ in range(ONE_CHECKS):
                v = {k: math.exp(rng.uniform(math.log(ints[k][0]), math.log(ints[k][1]))) for k in tied}
                ta, _ = total(pinned(pa, v), A["workload"], A["rule"])
                tb, _ = total(pinned(pb, v), B["workload"], B["rule"])
                assert ta[0] / tb[1] >= lo * (1 - 1e-9) and ta[1] / tb[0] <= hi * (1 + 1e-9), (ea, eb, n, v)
            assert loose[0] <= lo * (1 + 1e-9) and hi <= loose[1] * (1 + 1e-9)
            if hi < 1:
                verdict, cheaper = "cheaper", A
            elif lo > 1:
                verdict, cheaper = "dearer", B
            else:
                verdict, cheaper = "undecided", None
            standing = (None if cheaper is None else ("on what is declared" if cheaper["missing"] else "complete"))
            # which single figure, measured, could rank the two: each declared interval of either side (a tied one on
            # both) pinned at either end, and at its geometric midpoint for the narrowest ratio it leaves
            kb_ = interval_keys(pb)
            figures = [(k, "both") for k in tied] + [(k, "a") for k in ints if k not in tied] + [(k, "b") for k in kb_ if k not in tied]
            decides, mids = [], []
            for k, side in figures:
                iv = ints[k] if side in ("both", "a") else kb_[k]
                ends = {}
                for label, x in (("lo", iv[0]), ("hi", iv[1]), ("mid", gmid(*iv))):
                    fa = {k: x} if side in ("both", "a") else {}
                    fb = {k: x} if side in ("both", "b") else {}
                    ends[label] = pair_range(pa, pb, A, B, tied, fa, fb)
                vs = {pair_verdict(*ends["lo"]), pair_verdict(*ends["hi"])}
                if vs != {"undecided"}:
                    decides.append({"key": k, "side": side, "lo": pair_verdict(*ends["lo"]), "hi": pair_verdict(*ends["hi"])})
                mids.append({"key": k, "side": side, "ratio": list(ends["mid"]),
                             "decades": math.log10(ends["mid"][1] / ends["mid"][0])})
            mids.sort(key=lambda m: m["decades"])
            pairs.append({"a": ea, "b": eb, "size": n, "tied": tied, "ratio": [lo, hi], "enclosure": loose,
                          "verdict": verdict, "standing": standing, "decides": decides, "narrowest": mids[:3]})
            print(f"  one task {ea} / {eb} N={n:<3} {lo:.3g}..{hi:.3g} {verdict}", flush=True)
    return {"sizes": ONE_SIZES, "baseline": ONE_BASELINE, "interior_checks": ONE_CHECKS,
            "runs": [{k: v for k, v in r.items() if k not in ("profile",)} for r in runs.values()], "pairs": pairs}


# ---- errors switched on, and reservoirs over their size and under noise -----------------------------------------------

ERR_SEEDS = list(range(1, 11))
MESH_SIGMAS = [0.0, 0.002, 0.005, 0.01, 0.02, 0.05]          # rad, the phase and the splitter error alike
MESH_SIZES = [4, 8, 16, 32]
XB_SPREADS = [0.0, 0.02, 0.05, 0.1, 0.2]                      # sd of ln G, cycle to cycle
XB_SIZES = [4, 8, 16, 32, 64]
XB_BITS = [6, 8, 10, 12]

RES_SIZES = {
    "photonics.delay-reservoir": ("nodes", [10, 25, 50, 100, 200]),
    "chemical.bz-reservoir": ("cells", [4, 8, 12, 18, 24]),
    "analogue.reservoir": ("nodes", [10, 25, 50, 100, 150]),
    "mechanical.elastic-reservoir": ("nodes", [5, 10, 20, 30, 40]),
    "spintronics.oscillator-reservoir": ("nodes", [6, 12, 24, 32, 40]),
    "quantum.ising-reservoir": ("qubits", [2, 3, 4, 5, 6]),
    "living.microcosm": ("vessels", [2, 4, 8, 12, 16]),
    "fluids.channel-reservoir": ("cells", [8, 16, 32, 48, 64]),
}
RES_NOISE = {
    "photonics.delay-reservoir": ("noise", [0.0, 0.001, 0.003, 0.01, 0.03, 0.05]),
    "spintronics.oscillator-reservoir": ("noise", [0.0, 0.0003, 0.001, 0.003, 0.01]),
    "living.microcosm": ("noise", [0.0, 0.01, 0.03, 0.1, 0.2]),
    "quantum.ising-reservoir": ("shots", [0, 10000, 3000, 1000, 300, 100]),   # 0: exact expectations
}
RES_SEEDS = list(range(1, 6))


def _values(res: dict) -> dict:
    return {v["id"]: v["value"] for v in (res.get("result") or {}).get("values") or [] if isinstance(v.get("value"), (int, float))}


def errors_on() -> dict:
    mesh, xb, xb_bits = [], [], []
    for n in MESH_SIZES:
        for sigma in MESH_SIGMAS:
            for seed in ERR_SEEDS:
                v = _values(pc.run("photonics.mesh", {"modes": n, "phase_error": sigma, "splitter_error": sigma, "loss": 0,
                                                      "seed": seed}))
                mesh.append({"size": n, "sigma": sigma, "seed": seed, "error": 1 - v["fidelity"], "depth": v["depth"]})
        print(f"  errors on: mesh N={n}", flush=True)
    for n in XB_SIZES:
        for spread in XB_SPREADS:
            for seed in ERR_SEEDS:
                v = _values(pc.run("memristive.crossbar", {"n": n, "spread": spread, "seed": seed}))
                xb.append({"size": n, "spread": spread, "seed": seed, "error": v["error"], "wire_error": v["wire_error"]})
        for bits in XB_BITS:
            v = _values(pc.run("memristive.crossbar", {"n": n, "adc_bits": bits, "seed": 1}))
            xb_bits.append({"size": n, "bits": bits, "error": v["error"]})
        print(f"  errors on: crossbar N={n}", flush=True)
    return {"mesh_sigmas": MESH_SIGMAS, "mesh_sizes": MESH_SIZES, "xb_spreads": XB_SPREADS, "xb_sizes": XB_SIZES,
            "xb_bits": XB_BITS, "seeds": ERR_SEEDS, "mesh": mesh, "crossbar": xb, "crossbar_bits": xb_bits}


def _reservoir_runs(exp: str, key: str, levels: list, fixed: dict | None = None) -> list:
    rows = []
    for x in levels:
        for seed in RES_SEEDS:
            params = dict(fixed or {})
            params.update({key: x, "seed": seed})
            try:
                rows.append({"level": x, "seed": seed, "values": _values(pc.run(exp, params))})
            except pc.EngineError as e:   # a stream on which the task itself diverges: kept, with its reason
                rows.append({"level": x, "seed": seed, "error": str(e)})
    return rows


def reservoir_sizes() -> dict:
    out = {}
    for exp, (key, levels) in RES_SIZES.items():
        out[exp] = {"key": key, "levels": levels, "runs": _reservoir_runs(exp, key, levels)}
        print(f"  reservoir sizes {exp:34s} {len(out[exp]['runs'])} runs", flush=True)
    return out


def reservoir_noise() -> dict:
    out = {}
    for exp, (key, levels) in RES_NOISE.items():
        out[exp] = {"key": key, "levels": levels, "runs": _reservoir_runs(exp, key, levels)}
        print(f"  reservoir noise {exp:34s} {len(out[exp]['runs'])} runs", flush=True)
    return out


GALLERY = [  # (experiment, the series drawn): one of each family, chosen for a trajectory of its own state
    ("fluids.convection-cell", "run"), ("chemical.dual-rail", "x"), ("molecular.pen", "cycle"),
    ("thermal.radiative-switch", "latch"), ("mechanical.snap-latch", "loop"), ("soft_matter.liquid-crystal-cell", "switching"),
    ("photonics.kerr-comb", "field"), ("spintronics.stochastic-junction", "trace"), ("memristive.hp-memristor", "loop"),
    ("probabilistic.pbits", "anneal"), ("analogue.lorenz-machine", "attractor"), ("quantum.rydberg-mis", "schedule"),
    ("living.repressilator", "trajectory"), ("learning.spring", "cost"), ("geophysical.seismic-coda", "trace"),
    ("plasma.tearing-mode", "width"), ("infrastructure.grid-droop", "frequency"), ("language.social-tipping", "adoption"),
]


def trajectories() -> dict:
    out = []
    for exp, sid in GALLERY:
        res = pc.run(exp).get("result") or {}
        s = next(x for x in res.get("series") or [] if x["id"] == sid)
        out.append({"experiment": exp, "family": exp.split(".")[0], "series": s})
    print(f"  trajectories: {len(out)} series", flush=True)
    return {"gallery": out}


def matched_accuracy() -> dict:
    rows = []
    exp = "memristive.crossbar"
    for n in XB_SIZES:
        for bits in XB_BITS:
            r = pc.run_account(exp, params={"n": n, "adc_bits": bits}, overrides={"adc_bits": bits})
            res, acc = r["result"], r["energy"]["account"]
            prof = pinned(pc.profile(CATALOGUE[exp]["profile"]), {"adc_bits": bits})
            c = compare(prof, ONE_BASELINE, real_product(res["workload"], n), rule=acc["rule"])
            rows.append({"size": n, "bits": bits, "error": _values({"result": res})["error"], "ratio": c["ratio"],
                         "verdict": c["verdict"], "standing": c["standing"], "total": c["total"],
                         "baseline_total": c["baseline_total"]})
        print(f"  matched accuracy: crossbar N={n}", flush=True)
    return {"experiment": exp, "baseline": ONE_BASELINE, "rows": rows}


def main() -> int:
    t0 = time.time()
    pc.build()
    out: dict = {"compared": len(COMPARED), "u_grid": U_GRID, "factors": FACTORS, "seeds": SEEDS, "hardwired": HARDWIRED,
                 "reservoirs": RESERVOIRS, "sizes_run": {k: list(v) for k, v in SIZES.items()}}
    studies = (("reproduced", reproduced), ("baseline", baseline_anatomy), ("precision", precision), ("improved", improved),
               ("hardwired_comparisons", hardwired), ("utilisation", utilisation), ("midpoints", midpoints),
               ("measurement", measurement), ("algorithm", algorithm), ("sizes", sizes), ("seed_runs", seeds),
               ("one_task", one_task), ("errors_on", errors_on), ("reservoir_sizes", reservoir_sizes),
               ("reservoir_noise", reservoir_noise), ("trajectories", trajectories),
               ("matched_accuracy", matched_accuracy))
    if "--only" in sys.argv:
        names = sys.argv[sys.argv.index("--only") + 1].split(",")
        old = json.loads((RESULTS / "further.json").read_text(encoding="utf-8"))
        for name, f in studies:
            if name in names:
                t = time.time()
                old[name] = f()
                print(f"{name:22s} {time.time() - t:7.1f} s", flush=True)
        (RESULTS / "further.json").write_text(json.dumps(old, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
        print(f"merged {names} into {RESULTS / 'further.json'}")
        return 0
    for name, f in studies:
        t = time.time()
        out[name] = f()
        print(f"{name:22s} {time.time() - t:7.1f} s", flush=True)
        (RESULTS / "further.partial.json").write_text(json.dumps(out, ensure_ascii=False) + "\n", encoding="utf-8")
    out["seconds"] = round(time.time() - t0, 1)
    (RESULTS / "further.json").write_text(json.dumps(out, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    (RESULTS / "further.partial.json").unlink(missing_ok=True)
    print(f"written: {RESULTS / 'further.json'} ({out['seconds']} s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
