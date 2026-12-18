"""World Bank MPM September 2026. Predict bounds first, introduce the reported rates later."""
import argparse
from hashlib import sha256
from io import BytesIO
from itertools import combinations, permutations
from pathlib import Path
import subprocess

import numpy as np
from openpyxl import load_workbook
from scipy.linalg import block_diag
from scipy.optimize import linprog

BASE = "https://datacatalogfiles.worldbank.org/ddh-published/0037589/"
WORKBOOKS = [
    ("DR0045426/MPM_AM26.xlsx", "bf14d09a3850364cd04e128a4e6cd83e4bb6e7e7cdb68de08b7d770e03acb7cd", 103, 67),
    ("DR0045427/MPM_AM26_All.xlsx", "266ac61c393f50b31c2476ef4dcbacfcf1e7fc7fadf744d94a4cabfbd4add293", 1031, 472)]
FOCUS = {"BEN", "BFA", "ETH", "NGA", "NPL"}


def load(folder, fetch=False, history=False):
    name, digest, count, full = WORKBOOKS[history]
    out = folder/Path(name).name
    if out.is_file():
        raw = out.read_bytes()
    elif fetch:
        raw = subprocess.check_output(["curl", "-fsSL", "--proto", "=https", "--max-time", "60", "--retry", "2",
                                       "--max-filesize", "2000000", BASE+name])
    else:
        raise FileNotFoundError(f"Supply {out} or use --fetch")
    if sha256(raw).hexdigest() != digest:
        raise ValueError("Unexpected MPM edition. Check the source before updating the exercise.")
    if not out.exists():
        folder.mkdir(parents=True, exist_ok=True)
        out.write_bytes(raw)
    book = load_workbook(BytesIO(raw), read_only=True, data_only=True)
    table = list(book.worksheets[0].values)
    book.close()
    fields = ("Monetary", "Educational attainment", "Educational enrollment", "Electricity", "Sanitation", "Drinking water")
    np.testing.assert_equal(table[2][-7:-1], tuple(label+" (%)" for label in fields))
    rows = [v for v in table[3:] if v[1] and len(str(v[1])) == 3]
    data = [(v[1], v[3], np.array(v[-7:-1], dtype=float), float(v[-1]))
            for v in rows if all(isinstance(x, (float, int)) for x in v[-7:])]
    np.testing.assert_equal((len(rows), len(data)), (count, full))
    if not all(0 <= h <= 1 and np.all((v >= 0) & (v <= 1)) for _, _, v, h in data):
        raise ValueError("expect fractions")
    return data


def run(binary, data, reveal=False):
    lines = []
    for i, (iso, _, rates, head) in enumerate(data):
        line = [1+int(iso in FOCUS) if reveal else 0, i, *rates]
        if reveal:
            line.append(head)
        lines.append(" ".join(map(str, line)))
    raw = subprocess.check_output([binary.resolve()], input="\n".join(lines)+"\n", text=True)
    results = {}
    for line in raw.splitlines():
        tag, i, *values = line.split()
        key = (tag, int(i))
        if key in results:
            raise ValueError("repeated output")
        results[key] = np.array(values, dtype=float)
    return results


D = np.array([[(k >> j) & 1 for k in range(64)] for j in range(6)], dtype=float)
U = np.ones(64)
# Classify independently by logical tests in the three dimensions.
def counted(x):
    e = x[1:3].sum(0)
    s = x[3:].sum(0)
    return ((x[0] == 1) | (e == 2) | (s == 3) | ((e == 1) & (s >= 2))).astype(float)


def clear(*indices):
    x = D.copy()
    x[list(indices)] = 0
    return counted(x)


H = counted(D)
ADJUSTED = H*(D[0]+D[1:3].mean(0)+D[3:].mean(0))/3
ACTIONS = H-np.stack([clear(i) for i in range(3, 6)])
GAP = ACTIONS[0]-ACTIONS[2]
INFRA = H-clear(3, 4, 5)
ALLOCATION = np.zeros((3, 64))
for order in permutations([3, 4, 5]):
    for j, index in enumerate(order):
        ALLOCATION[index-3] += (clear(*order[:j])-clear(*order[:j+1]))/6
np.testing.assert_allclose(ALLOCATION.sum(0), INFRA, atol=1e-14)


def solve(c, a, b, g=None, k=None):
    fit = linprog(c, A_eq=a, b_eq=b, A_ub=g, b_ub=k, method="highs",
                  options={"primal_feasibility_tolerance": 1e-9, "dual_feasibility_tolerance": 1e-9})
    if not fit.success:
        raise ArithmeticError(fit.message)
    return fit.fun


def limits(score, a, b):
    return np.array([sign*solve(sign*score, a, b) for sign in (1, -1)])


def close(actual, expected):
    np.testing.assert_allclose(actual, expected, atol=2e-8, rtol=1e-7, equal_nan=False)


def verify_held(data, results):
    a = np.vstack([U, D])
    for i, (_, _, rates, head) in enumerate(data):
        b = np.r_[1., rates]
        p = np.prod(np.where(D, rates[:, None], 1-rates[:, None]), axis=0)
        lo, hi = limits(H, a, b)
        close(results["held", i], np.r_[H @ p, lo, hi, limits(ADJUSTED, a, b), limits(INFRA, a, b)])
        for key, value in [("low", lo), ("high", hi)]:
            mass = results[key, i]
            if mass.min() < -1e-8:
                raise ValueError("negative witness mass")
            close(a @ mass, b)
            close(H @ mass, value)
        if not lo-1e-8 <= head <= hi+1e-8:
            raise ValueError(f"outside bounds at row {i}")
    np.testing.assert_equal(len(results), 3*len(data))
    v = np.stack([results["held", i] for i in range(len(data))])
    actual = np.array([x[-1] for x in data])
    width = v[:, 2]-v[:, 1]
    delta = v[:, 0]-actual
    print("Rows, economies, inside", len(data), len(set(x[0] for x in data)), len(width))
    print("Width, min, median and max", width.min(), np.median(width), width.max(), "widest", data[width.argmax()][:2])
    print("Independence minus report. Min, median, max, MAE", delta.min(), np.median(delta), delta.max(), abs(delta).mean())
    print("Errors above five points", (abs(delta) > .05).sum())


def game(a, b):
    """Adversary mixes three unnormalised populations, one per competing package."""
    moment = a[1:]-b[1:, None]
    rows = np.vstack([np.ones(192), block_diag(moment, moment, moment)])
    rhs = np.r_[1., np.zeros(len(rows)-1)]
    eq = np.column_stack((rows, np.zeros(len(rows))))
    # Maximize the guaranteed advantage of knowing both the world and best action
    # against every fixed alternative. The value equals minimum mixed regret.
    le = np.stack([np.r_[(fixed-ACTIONS).ravel(), 1.] for fixed in ACTIONS])
    return -solve(np.r_[np.zeros(192), -1.], eq, rhs, le, np.zeros(3))


def survey(a, b, error, actual):
    pairs = [D[i]*D[j] for i in range(6) for j in range(i)]
    composites = [H*D[i]*(1-D[0]) for i in [3, 4, 5]]
    eq = block_diag(a, a)
    objective = np.r_[GAP, -GAP]
    widths = {}

    def evaluate(items):
        code = sum(1 << i for i in items)
        extra = np.vstack([(pairs+composites)[i] for i in items])
        contrast = np.column_stack((extra, -extra))
        le = np.vstack((contrast, -contrast))
        widths[code] = -solve(objective, eq, np.r_[b, b], le, np.full(len(le), 2*error))

    widths[0] = np.diff(limits(GAP, a, b))[0]
    for size in (1, 2):
        for indices in combinations(range(15), size):
            evaluate(indices)
    for j in [0, 2]:
        if j:
            for index in range(15, 18):
                evaluate([index])
        best = min(widths.values())
        width, code = actual[j:j+2]
        close([width, code, widths[int(code)]], [best, int(code), best])
    return len(widths)


def verify_revealed(data, results):
    a = np.vstack([U, D, H])
    designs = count = 0
    reduction = []
    for i, (iso, _, rates, head) in enumerate(data):
        b = np.r_[1., rates, head]
        adjusted = limits(ADJUSTED, a, b)
        expected = [adjusted, adjusted/head, limits(INFRA, a, b), limits(GAP, a, b)]
        for action, share in zip(ACTIONS, ALLOCATION):
            expected.extend([limits(action, a, b), limits(share, a, b)])
        close(results["gains", i], np.concatenate(expected))
        plan = results["choice", i]
        mix = plan[5:]
        close(mix.sum(), 1.)
        if mix.min() < -1e-9:
            raise ArithmeticError("negative lottery probability")
        value = game(a, b)

        def regret(v):
            return max(-solve(v-rival, a, b) for rival in ACTIONS)

        worst = np.array([regret(fixed) for fixed in ACTIONS])
        close(plan[:5], np.r_[worst, value, value])
        close(regret(mix @ ACTIONS), value)
        reduction.append(worst.min()-value)
        count += 2
        if iso in FOCUS:
            print(iso, "ranges", results["gains", i].round(6))
            print(iso, "fixed, mixed limits, probabilities", plan.round(6))
            for tag, error in [("exact", 0.), ("rounded", .005)]:
                designs += survey(a, b, error, results[tag, i])
                print(iso, tag, "pair vs enlarged width and mask", results[tag, i].round(7))
                count += 1
    np.testing.assert_equal(len(results), count)
    print("Positive mixed regret improvement", np.sum(np.array(reduction) > 1e-7), "median", np.median(reduction))
    print("Verified survey designs", designs)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("binary", type=Path)
    cli.add_argument("folder", type=Path)
    cli.add_argument("--fetch", action="store_true")
    cli.add_argument("--history", action="store_true", help="Also check the larger historical workbook")
    args = cli.parse_args()
    records = load(args.folder, args.fetch)
    verify_held(records, run(args.binary, records))
    verify_revealed(records, run(args.binary, records, True))
    if args.history:
        history = load(args.folder, args.fetch, True)
        verify_held(history, run(args.binary, history))
