"""Historical stress test with a full, unpruned policy enumeration and SciPy HiGHS."""
import argparse
from functools import lru_cache
from hashlib import sha256
from itertools import product
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import linprog


def histories(path, exclude_partial):
    years = {}
    for row in path.read_text().splitlines():
        year, value, missing, flag = [x.strip() for x in row.split(";")]
        if int(year) in years:
            raise ValueError("duplicate RLR year")
        if missing not in ("N", "Y"):
            raise ValueError("unrecognized annual coverage flag")
        use = int(value) != -99999 and flag == "000" and (missing == "N" or not exclude_partial)
        years[int(year)] = int(value) if use else None
    scenarios = []
    for start in range(1906, 2026, 20):
        block = [years.get(i) for i in range(start, start+20)]
        if None in block:
            print("omitted", start, start+19)
            continue
        sums = np.array(block).reshape(4, 5).sum(axis=1)
        scenarios.append((sums[1:]-sums[0])/5)
    levels = np.array(scenarios)
    if levels.shape != (4 if exclude_partial else 5, 3):
        raise ValueError("unexpected number of usable 20-year windows")
    return levels


@lru_cache(None)
def risk(ref, loss, mix):
    # Optimize directly over a local law u, tail weights q and TV slacks.
    # Every signal and scenario has positive mass in this experiment.
    n = len(ref)
    if n == 1 or min(loss) == max(loss):
        return loss[0]
    p, y = np.array(ref), np.array(loss)
    e, z = np.eye(n), np.zeros((n, n))
    a = np.block([[e, z, -e], [-e, z, -e], [-e, .25*e, z]])
    a = np.vstack([a, np.r_[np.zeros(2*n), np.ones(n)]])
    b = np.r_[p, -p, np.zeros(n), .05]
    equal = np.repeat(np.eye(3)[:2], n, axis=1)
    opt = linprog(-np.r_[(1-mix)*y, mix*y, np.zeros(n)], A_ub=a, b_ub=b,
                  A_eq=equal, b_eq=[1, 1], method="highs")
    if not opt.success:
        raise ArithmeticError(opt.message)
    return -opt.fun


def policies(paths, robust, blind=False):
    n = len(paths)
    levels = [20, 55, 105]

    def value(p, x, mix):
        return risk(tuple(p), tuple(x), mix) if robust else p @ x

    def branch(t, mode, budget, p, loss, failure):
        if t == 3:
            yield (value(p, loss, .25), value(p, failure.astype(float), 0.),
                   p @ loss, p @ failure, 13-budget, ())
            return
        current = paths[:, t]
        for height in range(mode, min(2, mode+1)+1):
            for sense in range(2 if t < 2 and not blind else 1):
                spend = 6*(height-mode) + sense
                if spend > budget:
                    continue
                updated = loss + 15*(height-mode) + .4*sense + .45*np.maximum(0., current-levels[height])
                bad = failure | (current > levels[height]+25)
                high = np.where(current > [30, 50, 0][t], .85, .15)
                likelihood = np.vstack([1-high, high]) if sense else np.ones((1, n))
                probs = likelihood @ p
                subplans = [
                    list(branch(t+1, height, budget-spend, row*p/prob, updated, bad))
                    for row, prob in zip(likelihood, probs)
                ]
                for actions in product(*subplans):
                    values = np.array([x[:5] for x in actions]).T
                    yield (value(probs, values[0], .25), value(probs, values[1], 0.),
                           probs @ values[2], probs @ values[3], probs @ values[4],
                           (height, sense, [x[-1] for x in actions]))

    return list(branch(0, 0, 13, np.full(n, 1/n), np.zeros(n), np.zeros(n, dtype=bool)))


def best(rows, limit=1):
    return min((r for r in rows if r[1] <= limit + 1e-12), key=lambda r: r[:2])


def action_indices(plan, mode=0, t=0):
    # Replay traverses branches in signal order. The builder lists hold then
    # upgrade for each starting level, without then with the optional test.
    if not plan:
        return []
    end, sense, children = plan
    stride = 2 if t < 2 else 1
    indices = [stride * (2*mode + end-mode) + sense]
    for child in children:
        indices.extend(action_indices(child, end, t+1))
    return indices


def reference(paths):
    fixed = best(policies(paths, False, True))[0]
    adaptive = best(policies(paths, False))[0]
    perfect = np.mean([best(policies(row[None, :], False, True))[0] for row in paths])
    result = {"information": [fixed, adaptive, perfect]}
    print("nominal blind, adaptive, perfect", result["information"])
    for robust in [False, True]:
        plans = policies(paths, robust)
        print("complete policies", len(plans))
        prefix = "nested" if robust else "nominal"
        for label, cap in [("free", 1), ("limited", .065), ("reliable", 0)]:
            x = best(plans, cap)
            result[prefix+"_"+label] = x[:5]
            result[prefix+"_"+label+"_actions"] = action_indices(x[5])
            print(prefix, label, np.array(x[:5]), x[5])
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("record", type=Path)
    parser.add_argument("executable", type=Path, nargs="?")
    args = parser.parse_args()
    print("SHA-256", sha256(args.record.read_bytes()).hexdigest())
    for exclude_partial in (False, True):
        print("exclude partial years", exclude_partial)
        paths = histories(args.record, exclude_partial)
        expected = reference(paths)
        if not args.executable:
            continue
        rows = "".join(" ".join(map(str, row))+"\n" for row in paths)
        output = subprocess.check_output([args.executable.resolve()], text=True, input=rows)
        print(output, end="")
        values = {key: list(map(float, tail)) for key, *tail in (r.split() for r in output.splitlines())}
        for key, result in expected.items():
            np.testing.assert_allclose(values[key], result, atol=1e-8, rtol=0, err_msg=key)


if __name__ == "__main__":
    main()
