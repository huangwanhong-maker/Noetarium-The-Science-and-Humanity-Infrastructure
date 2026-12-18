"""Reproduce the Berlin CSO experiment and check independent Python references."""

import argparse
import csv
import hashlib
import itertools
from datetime import datetime, timedelta
from pathlib import Path
import subprocess

import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import brentq, linprog
from scipy.sparse import diags, eye, hstack, vstack

FILENAME = "KWB_STA_CAL_Export_V2.csv"
URL = f"https://zenodo.org/api/records/8305312/files/{FILENAME}/content"
SHA256 = "4ef2e6533fab61a75432153bce94203b9adb05b5f285ffdde561b20ceb78b13d"
SCENARIOS = ("training", "holdout", "flow x1.25", "5 min lag", "no pump", "reading x0.8", "half full",
             "fit at ±20%")


def load(cache, download):
    local = cache / FILENAME
    if local.is_file():
        raw = local.read_bytes()
    elif download:
        raw = subprocess.run(["curl", "-fsSL", "--max-time", "60", "--retry", "2", URL],
                             check=True, stdout=subprocess.PIPE).stdout
    else:
        raise FileNotFoundError(f"provide {local} or rerun with --download")
    if hashlib.sha256(raw).hexdigest() != SHA256:
        raise ValueError("Berlin archive has unexpected digest")
    if not local.is_file():
        local.parent.mkdir(parents=True, exist_ok=True)
        local.write_bytes(raw)
    result = []
    rows = csv.DictReader(raw.decode("ascii").splitlines(), delimiter=";")
    for key, block in itertools.groupby(rows, key=lambda r: int(r["evtID"])):
        group = list(block)
        times = [datetime.strptime(r["myDateTime"], "%d.%m.%Y %H:%M") for r in group]
        if any(y-x != timedelta(minutes=1) for x, y in zip(times, times[1:])):
            raise ValueError("a window has gaps")
        if key != len(result)+1 or any((t.year < 2012) != (key <= 12) for t in times):
            raise ValueError("unexpected chronological split")
        series = np.array([[float(row[k].replace(",", ".")) for row in group] for k in ("Q", "COD")])
        if not (np.isfinite(series) & (series >= 0)).all():
            raise ValueError("invalid flow or COD")
        result.append(series)
    if len(result) != 22 or sum(len(x[0]) for x in result) != 1210:
        raise ValueError("unexpected sample count")
    return result


def launch(executable, events):
    payload = "".join(f"{len(q)}\n"+"".join(f"{a} {b}\n" for a, b in zip(q, c)) for q, c in events)
    run = subprocess.run([str(executable.resolve())], input=payload, check=True,
                         stdout=subprocess.PIPE, text=True)
    data = {}
    for line in run.stdout.splitlines():
        kind, *fields = line.split()
        nkeys = dict(event=2, size=2, admit=2, ready=2, fit=0, omit=1, robust=1, bounds=1)[kind]
        key = (kind, *map(int, fields[:nkeys]))
        values = np.array(fields[nkeys:], dtype=float)
        if key in data or not np.isfinite(values).all():
            raise ValueError(f"duplicate or nonfinite result {key}")
        data[key] = values
    return data


def eligible(q, scenario):
    return 60*np.minimum(1.25, q*(1.25 if scenario == 2 else 1.))


def admissions(q, c, rules, scenario, capacity=1000.):
    # Vectorized over all candidate rules. Track remaining free space.
    n = len(rules)
    available = np.full(n, capacity-(500. if scenario == 6 else 0.))
    threshold, reserve, duration = rules.T
    lag = 5 if scenario == 3 else 1
    observation = .8*c if scenario == 5 else c
    transfer = 0. if scenario == 4 else 6.
    x = []
    for i, limit in enumerate(eligible(q, scenario)):
        held = np.zeros(n)
        if i >= lag:
            held = np.where((60*i < duration) & (observation[i-lag] < threshold),
                            capacity*reserve, 0.)
        x.append(np.minimum(limit, transfer+np.maximum(0., available-held)))
        available = np.minimum(capacity, available+transfer-x[-1])
    return np.stack(x, axis=1)


def calibrate(events, compare, data):
    rules = np.array([(0., 0., 0.)]+[(t, r, 60*h) for r in (.25, .5, .75, 1.)
                                    for t in range(50, 1501, 50) for h in (5, 10, 15, 30, 60, 1440)])
    results = []
    for q, c in events[:12]:
        v = admissions(q, c, rules, 0)
        results.append(np.stack([v.sum(axis=1), v@c/1000, np.abs(v-v[0])@c/1000]))
    for omit in range(13):
        a = np.stack([r for i, r in enumerate(results, 1) if i != omit])
        floor = (a[:, 0]/a[:, 0, :1]).min(axis=0)
        ok = floor >= .95-1e-12
        v, m, change = a.mean(axis=0)
        # Tie handling independent of arithmetic order across records.
        close = ok & (m >= m[ok].max()-1e-10)
        idx = np.flatnonzero(close & (v >= v[close].max()-1e-10))[0]
        if omit:
            compare(data.pop(("omit", omit)), [idx, ok.sum(), m[idx]])
            print(f"Omit event {omit:2d} -> rule {idx}")
        else:
            fit = data.pop(("fit",))
            compare(fit, [idx, ok.sum(), *rules[idx], m[idx], v[idx], floor[idx]])
            for percent in (0, 10, 20, 25, 50):
                score = m-m[0]-(percent/100)*change
                candidates = ok & (score >= score[ok].max()-1e-10)
                sel = np.flatnonzero(candidates & (v >= v[candidates].max()-1e-10))[0]
                if percent == 20:
                    cautious = rules[[0, sel]]
                compare(data.pop(("robust", percent)), [sel, score[sel]])
                print(f"±{percent}% -> rule {sel}, minimum mean advantage {score[sel]:.5f} kg")
            selected = rules[[0, idx]]
            print("Rule index, feasible count, threshold, reserve, duration, mean kg, mean m³, worst ratio")
            print(" ".join(map(str, fit)))
    return selected, cautious


def lp(cost, **kwargs):
    result = linprog(cost, method="highs", options={"primal_feasibility_tolerance": 1e-9,
                                                   "dual_feasibility_tolerance": 1e-9}, **kwargs)
    if not result.success:
        raise ArithmeticError(result.message)
    return result.fun


def flow_program(limits, c, pump, initial, target=None, deadline=1000.):
    # Admissions, end-of-block storage, pumped volumes, total capacity.
    # Allow idling. Earlier pumping only relaxes future constraints.
    n = len(c)
    unit = eye(n)
    shift = diags([-np.ones(n-1), np.ones(n)], [-1, 0], shape=(n, n))
    balance = hstack([-unit, shift, unit, np.zeros((n, 1))])
    cap = hstack([0*unit, unit, 0*unit, -np.ones((n, 1))])
    rhs = np.zeros(n)
    bounds = [*((0., v) for v in limits), *([(0., None)]*(n-1)),
              (0., None if target is not None else deadline), *([(0., pump)]*n)]
    value = np.r_[c/1000, np.zeros(2*n+1)]
    if target is not None:
        cap = vstack([cap, -value[None, :]])
        rhs = np.r_[rhs, -target]
        bounds.append((initial, None))
        obj = np.r_[np.zeros(3*n), 1.]
    else:
        bounds.append((1000., 1000.))
        obj = -value
    optimum = lp(obj, A_eq=balance, b_eq=np.r_[initial, np.zeros(n-1)],
                 A_ub=cap, b_ub=rhs, bounds=bounds)
    return optimum if target is not None else -optimum


def integrate(x, volume, c, pump, initial):
    # Independent numerical integration of the well-mixed mass ODE.
    stored, mass = initial, .2*initial
    for a, concentration in zip(x, c/1000):
        end = max(stored+a-pump, 0.)
        if end > 1000.+1e-8:
            raise ValueError("storage capacity violated")
        if end < 1e-10:
            end, mass = 0., 0.
        elif stored == 0:
            mass = concentration*end
        elif pump == 0:
            mass += concentration*a
        elif a == 0:
            mass *= end/stored
        else:
            def ode(u, y):
                return a*concentration-pump*y/(stored+u*(a-pump))
            sol = solve_ivp(ode, (0., 1.), [mass], method="DOP853", rtol=1e-11, atol=1e-11)
            if not sol.success:
                raise ArithmeticError(sol.message)
            mass = sol.y[0, -1]
        stored = end
    kg = x@c/1000
    return [x.sum(), kg, x.sum()+initial-stored, kg+.2*initial-mass, stored, mass,
            np.max(volume-x)/60]


def size_check(q, c, scenario, answer, compare):
    v = 60*q*(1.25 if scenario == 2 else 1.)
    limit = eligible(q, scenario)
    share = limit@c/(v@c)
    compare(answer[:1], [share])
    if share < .5:
        if len(answer) != 1:
            raise AssertionError("impossible design accepted")
        return
    target = .5*(v@c)/1000
    ideal = flow_program(limit, c, 6., 0., target=target)

    def residual(b):
        x = admissions(q, c, np.zeros((1, 3)), scenario, b)
        return x[0]@c/1000-target
    traditional = brentq(residual, 0., limit.sum()+1.) if residual(0.) < 0 else 0.
    if len(answer) != 5:
        raise AssertionError("missing sizing bracket")
    for lo, hi, expected in [(answer[1], answer[2], ideal), (answer[3], answer[4], traditional)]:
        if not (lo-1e-6 <= expected <= hi+1e-6 and 0 <= hi-lo <= .001):
            raise AssertionError(f"incorrect bracket [{lo}, {hi}] for {expected}")


def assay_bounds(records):
    volume, difference, c = np.concatenate(records, axis=1)
    n = len(c)
    mass, extra = volume*c/1000, difference*c/1000
    # Same concentration multipliers for baseline and alternative.
    kg = [sign*lp(sign*extra, bounds=(.8, 1.2)) for sign in (1., -1.)]
    # Linear-fractional comparison. Scale multipliers by inverse total load.
    a = hstack([vstack([eye(n), -eye(n)]), np.repeat([-1.2, .8], n)[:, None]])
    b = np.zeros(2*n)
    val = np.r_[extra, 0.]
    share = [sign*lp(sign*val, A_ub=a, b_ub=b, A_eq=np.r_[mass, 0.][None, :],
                     b_eq=[1.]) for sign in (1., -1.)]
    return [.8*mass.sum(), 1.2*mass.sum(), *kg, *share]


def verify(events, data):
    count = 0

    def compare(a, b):
        nonlocal count
        if np.shape(a) != np.shape(b):
            raise ValueError("unexpected result length")
        np.testing.assert_allclose(a, b, rtol=1e-9, atol=1e-7)
        count += np.size(b)

    rules, cautious = calibrate(events, compare, data)
    for s, label in enumerate(SCENARIOS):
        pump = 0. if s == 4 else 6.
        prior = 500. if s == 6 else 0.
        summaries, assays, sizing, ready = [], [], [], []
        for j in (range(1, 13) if s == 0 else range(13, 23)):
            q, c = events[j-1]
            limit = eligible(q, s)
            v = 60*q*(1.25 if s == 2 else 1.)
            recorded = data.pop(("event", s, j))
            compare(recorded[:2], [v.sum(), v@c/1000])
            baseline, gated = admissions(q, c, cautious if s == 7 else rules, s)
            ideal = data.pop(("admit", s, j))
            if len(ideal) != len(q) or (ideal < -1e-10).any() or (ideal > limit+1e-9).any():
                raise AssertionError("admission violates inlet constraints")
            compare(ideal@c/1000, flow_program(limit, c, pump, prior))
            for k, x in enumerate([baseline, gated, ideal]):
                compare(recorded[2+k*7:9+k*7], integrate(x, v, c, pump, prior))
            if s <= 1:
                mass, remaining = data.pop(("ready", s, j))
                compare(mass, flow_program(limit, c, pump, prior, deadline=360.))
                if not (0 <= remaining <= 360.00000001):
                    raise AssertionError("missed terminal constraint")
                ready.append(mass)
            if s <= 2:
                bracket = data.pop(("size", s, j))
                size_check(q, c, s, bracket, compare)
                sizing.append((j, bracket))
            assays.append(np.stack([v, gated-baseline, c]))
            summaries.append(recorded)
            if s <= 1:
                print(f"Event {j:2d}   input {recorded[1]:9.3f}   passive {recorded[3]:9.3f}   "
                      f"fitted {recorded[10]:9.3f}   ideal {recorded[17]:9.3f} kg   "
                      f"peak change {recorded[15]-recorded[8]:+.3f} m³/s")
        totals = np.sum(summaries, axis=0)
        bounds = data.pop(("bounds", s))
        compare(bounds, assay_bounds(assays))
        print(f"{label}   inflow {totals[0]:.2f} m³, {totals[1]:.2f} kg")
        peak = np.max(summaries, axis=0)
        for k, rule in enumerate(["passive", "fitted", "ideal"]):
            v, m, t, p, storage, stock, _ = totals[2+k*7:9+k*7]
            print(f"  {rule:7s}  {v:9.2f} m³, {m:8.2f} kg admitted, {p:8.2f} kg transferred, "
                  f"{stock:8.2f} kg stored, peak bypass {peak[8+k*7]:5.2f} m³/s")
        print(f"  Fitted minus passive {totals[10]-totals[3]:.5f} kg, "
              f"assay bounds [{bounds[2]:.5f}, {bounds[3]:.5f}] kg, "
              f"[{100*bounds[4]:.5f}, {100*bounds[5]:.5f}] percentage points")
        if ready:
            print(f"  With terminal limit 360 m³, ideal admitted {sum(ready):.4f} kg")
        if sizing:
            for j, x in sizing:
                left = f"  Event {j:2d}   inlet ceiling {100*x[0]:5.2f}%"
                if len(x) == 5:
                    print(left+f"   50% goal   ideal {x[2]:8.3f}, passive {x[4]:8.3f} m³")
                else:
                    print(left+"   50% goal infeasible")
            print("  Inlet ceiling below 70%", [j for j, x in sizing if x[0] < .7])
            blocked = [j for j, x in sizing if len(x) == 1]
            if blocked:
                print("  Inlet ceiling below 50%", blocked)
            else:
                print("  Capacity brackets for 50% of every event, ideal then passive (m³)",
                      np.max([x[1:] for _, x in sizing], axis=0))
    if data:
        raise ValueError(f"unconsumed results {list(data)}")
    print(f"Compared {count} numerical values plus admission limits, sizing brackets and deadlines.")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("executable", type=Path)
    p.add_argument("--cache", type=Path, required=True)
    p.add_argument("--download", action="store_true")
    args = p.parse_args()
    events = load(args.cache, args.download)
    verify(events, launch(args.executable, events))


if __name__ == "__main__":
    main()
