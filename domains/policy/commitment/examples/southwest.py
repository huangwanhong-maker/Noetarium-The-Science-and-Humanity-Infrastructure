"""Historical climate stresses for a hypothetical preparedness decision.

Reference solution by complete strategy enumeration and a discrete
optimal-transport dual. See ../README.md for sources, scope and units.
"""
import argparse
import hashlib
from itertools import product
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import Bounds, LinearConstraint, linprog, milp

DIGESTS = {1: "5582e0217f1895a82b77768544262f1ec55742ddd40b87da7bf3bf20cf0ab608",
           27: "8e22e4e7cc79b89c9e7357b5b34a0c31558f4960129c167bef228a77f93a3886"}


def observations(filename, element, revised):
    raw = filename.read_bytes()
    digest = hashlib.sha256(raw).hexdigest()
    if not revised and digest != DIGESTS[element]:
        raise ValueError(f"Unexpected state release {filename}, sha256 {digest}")
    print("NOAA file", filename.name, digest)
    records = {}
    for line in raw.decode("ascii").splitlines():
        if not line.startswith(("0050", "0290")):
            continue
        state, year = int(line[:3]), int(line[6:10])
        if year < 1951 or year > 2025:
            continue
        if int(line[4:6]) != element or (state, year) in records:
            raise ValueError("unexpected element or duplicate state-year")
        row = [float(line[i:i+7]) for i in range(10, 94, 7)]
        lo, hi = (0., 99.) if element == 1 else (-50., 140.)
        if not all(lo <= x <= hi for x in row):
            raise ValueError(f"missing or invalid value in state {state} year {year}")
        records[state, year] = row
    return np.array([[records[s, y] for s in (5, 29)] for y in range(1951, 2026)])


def frequencies(files, revised):
    rain = observations(files[0], 1, revised)[:, :, :5].sum(axis=2)
    tmax = observations(files[1], 27, revised)[:, :, 5:8] @ np.array([30., 31., 31.]) / 92.
    dry_cut = .8 * rain[:30].mean(axis=0)
    hot_cut = 2. + tmax[:30].mean(axis=0)
    dry, hot = rain < dry_cut, tmax > hot_cut
    codes = np.column_stack([dry, hot]) @ np.array([8, 4, 2, 1])
    print("dry cut (in)", dry_cut, "hot cut (deg F)", hot_cut)
    return [np.bincount(part, minlength=16) for part in (codes[30:65], codes[65:])]


# In lexicographic order, dry A, dry B, hot A, hot B.
STATES = np.array(list(product((0, 1), repeat=4)))
JOINT = STATES[:, 2] * STATES[:, 3]
BOOK = [(0, 0, 0.), (1, 1, .1), (2, 1, .1), (3, 1, .2)]
OPTIONS = np.array([(0, 0, 0., 0), (1, 0, 1.35, 1), (0, 1, 1.35, 1),
                    (2, 0, 1.8, 2), (0, 2, 1.8, 2), (1, 1, 2.6, 3)])


def policies(adaptive):
    """Every affordable mapping from a reporting system to response actions."""
    data, index = [], {}
    signals = (np.zeros(16, int), STATES[:, 0], STATES[:, 1], 2*STATES[:, 0]+STATES[:, 1])
    for monitor, charge, fee in BOOK if adaptive else BOOK[:1]:
        possible = np.flatnonzero(OPTIONS[:, 3]+charge <= 3)
        y = signals[monitor]
        for response in product(possible, repeat=int(y.max())+1):
            allocated = OPTIONS[np.array(response)[y]]
            short = np.maximum(STATES[:, :2]+STATES[:, 2:]-allocated[:, :2], 0)
            loss = 4*short.sum(axis=1)+allocated[:, 2]+fee
            index[monitor, response] = len(data)
            data.append(np.column_stack([loss, short > 0]).T)
    return np.array(data), index


def optimum(data, prior, radius, cap, lottery):
    """HiGHS solves the full policy simplex with one transport dual per measure.

    z is the robust loss. The policy weights are binary for deterministic
    solutions. For each robust row k, a_i are free source potentials, with
    three nonnegative prices for transport and two joint-frequency limits.
    """
    count, metrics, states = data.shape
    n = count+1+metrics*(states+3)
    c = np.zeros(n)
    c[count] = 1.
    lower = np.zeros(n)
    lower[count] = -np.inf
    rows, caps = [], []
    # Only sources with nonzero mass need potentials. A zero-mass source
    # can also be kept because its unconstrained potential costs nothing.
    for k in range(metrics):
        offset = count+1+k*(states+3)
        lower[offset:offset+states] = -np.inf
        for i, j in product(range(states), repeat=2):
            row = np.zeros(n)
            row[:count] = data[:, k, j]
            row[offset+i] = -1.
            row[offset+states:offset+states+3] = [-int(i != j), -JOINT[j], JOINT[j]]
            rows.append(row)
            caps.append(0.)
        row = np.zeros(n)
        row[offset:offset+states] = prior
        row[offset+states:offset+states+3] = [radius, prior@JOINT+.035, -prior@JOINT+.035]
        if k == 0:
            row[count] = -1.
        rows.append(row)
        caps.append(cap if k else 0.)
    unit = np.zeros(n)
    unit[:count] = 1.
    integrality = np.zeros(n)
    if not lottery:
        integrality[:count] = 1
    result = milp(c, integrality=integrality, bounds=Bounds(lower, np.inf),
                  constraints=[LinearConstraint(rows, ub=caps), LinearConstraint(unit, 1., 1.)],
                  options={"mip_rel_gap": 0., "time_limit": 120.})
    if not result.success:
        raise RuntimeError(result.message)
    return result.fun


def stress(values, prior, radius):
    """Check each returned plan using primal transport, including its guard witnesses."""
    cost = np.ones((16, 16))-np.eye(16)
    event = np.tile(JOINT, 16)
    answer = linprog(-np.tile(values, 16), A_eq=np.kron(np.eye(16), np.ones(16)), b_eq=prior,
                     A_ub=[cost.ravel(), event, -event],
                     b_ub=[radius, prior@JOINT+.035, -prior@JOINT+.035])
    if not answer.success:
        raise RuntimeError(answer.message)
    return -answer.fun


def validate(exe, counts):
    for c, total in zip(counts, [35, 10]):
        if len(c) != 16 or sum(c) != total or min(c) < 0:
            raise ValueError("Expected sixteen nonnegative counts covering every year")
        print("counts", *c)
    prior, held = [row/row.sum() for row in counts]
    print("holdout variation distance", abs(prior-held).sum()/2)
    print("joint hot frequencies", prior@JOINT, held@JOINT)
    text = " ".join(map(str, prior))+"\n"
    results = subprocess.check_output([exe.resolve()], text=True, input=text)
    pending = set(product([0., .08], [.25, .35], [0, 1], [0, 1]))
    comparisons = {}
    cache = {flag: policies(flag) for flag in (0, 1)}
    for line in results.splitlines():
        words = iter(line.split())
        radius, cap = float(next(words)), float(next(words))
        adaptive, lottery = int(next(words)), int(next(words))
        pending.remove((radius, cap, adaptive, lottery))
        score, lower, nominal, a, b = (float(next(words)) for _ in range(5))
        peak, cuts, branches, size = (int(next(words)) for _ in range(4))
        data, policy_ids = cache[adaptive]
        reference = optimum(data, prior, radius, cap, lottery)
        np.testing.assert_allclose([score, lower], reference, rtol=0., atol=2.e-7)
        if not lottery and size != 1:
            raise ValueError("non-deterministic strategy")
        weights = np.zeros(len(data))
        plan = []
        units = 0
        for _ in range(size):
            w = float(next(words))
            monitor = int(next(words))
            response = tuple(int(next(words)) for _ in range([1, 2, 2, 4][monitor]))
            if not w > 0.:
                raise ValueError("invalid lottery mass")
            weights[policy_ids[monitor, response]] += w
            plan.append((round(w, 5), monitor, response))
            units = max(units, BOOK[monitor][1]+max(OPTIONS[i, 3] for i in response))
        if next(words, None) is not None or units != peak or peak > 3 or max(a, b) > cap+1.e-8:
            raise ValueError("malformed plan or breached guard")
        np.testing.assert_allclose(weights.sum(), 1., rtol=0., atol=1.e-9)
        by_state = np.tensordot(weights, data, axes=1)
        np.testing.assert_allclose(by_state[0]@prior, nominal, rtol=0., atol=1.e-8)
        adverse = [stress(v, prior, radius) for v in by_state]
        np.testing.assert_allclose(adverse, [score, a, b], rtol=0., atol=1.e-8)
        comparisons[radius, cap, adaptive, lottery] = (nominal, score, (by_state@held)[0])
        print(radius, cap, "adaptive" if adaptive else "blind", "lottery" if lottery else "pure",
              "robust", np.round(adverse, 5), "nominal", round(nominal, 5),
              "held", np.round(by_state@held, 5), "cuts", cuts, "branches", branches, plan)
    if pending:
        raise ValueError(f"Missing comparisons {pending}")
    print("all 16 policy comparisons and 48 independent robustness audits passed")
    return comparisons


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe", type=Path, help="example_policy_southwest")
    inputs = parser.add_mutually_exclusive_group(required=True)
    inputs.add_argument("--files", nargs=2, type=Path, metavar=("PCPN", "TMAX"))
    inputs.add_argument("--counts", nargs=2, metavar=("DESIGN", "HOLDOUT"),
                        help="two comma-separated frequency tables from the guide")
    parser.add_argument("--accept-revisions", action="store_true",
                        help="allow updated NOAA records for a sensitivity analysis")
    args = parser.parse_args()
    rows = (frequencies(args.files, args.accept_revisions) if args.files
            else [np.array(list(map(int, s.split(",")))) for s in args.counts])
    validate(args.exe, rows)
