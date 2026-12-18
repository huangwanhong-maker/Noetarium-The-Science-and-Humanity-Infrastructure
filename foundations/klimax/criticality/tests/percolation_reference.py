"""Recompute the winding estimator with SciPy binomial tails and Brent's method."""

import argparse
from collections import defaultdict
import subprocess

import numpy as np
from scipy.optimize import brentq
from scipy.stats import binom


def compare(side, orders, actual):
    first, second = np.array(orders).T - 1
    n = side * side

    def score(p):
        return binom.sf(second, n, p) - binom.cdf(first, n, p)

    p = brentq(lambda x: score(x).mean(), 0., 1., xtol=1e-15)
    # Use a direct derivative of the full occupation-count law at the root.
    k = np.arange(n + 1)
    m0 = np.bincount(first, minlength=n+1)[::-1].cumsum()[::-1]
    m2 = len(first) - np.bincount(second, minlength=n+1)[::-1].cumsum()[::-1]
    prob = binom.pmf(k, n, p)
    grad = prob * (k / p - (n-k) / (1-p))
    slope = grad @ (m2-m0) / len(first)
    se = score(p).std(ddof=1) / np.sqrt(len(first)) / slope
    r0 = prob @ m0 / len(first)
    r2 = prob @ m2 / len(first)
    np.testing.assert_allclose(actual, [p, se, r0, 1-r0-r2, r2, slope], rtol=2e-11, atol=1e-13)
    print(f"{side:2d}  {len(first)}  {p:.7f}  {se:.7f}  {r0:.6f}  {1-r0-r2:.6f}  {r2:.6f}  {slope:.5f}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("program")
    args = parser.parse_args()
    output = subprocess.check_output([args.program, "--reference"], text=True)
    trials = defaultdict(list)
    roots = {}
    for line in output.splitlines():
        kind, side, *values = line.split()
        if kind == "trial":
            trials[int(side)].append(tuple(map(int, values)))
        elif kind == "root":
            roots[int(side)] = list(map(float, values))
        else:
            raise ValueError(kind)
    if set(roots) != {3, 6, 12, 24, 48} or trials.keys() != roots.keys():
        raise ValueError("incomplete reference output")
    print(" L  draws  root       MC error   zero      one       two       slope")
    for side, result in roots.items():
        if len(trials[side]) != 4096:
            raise ValueError("unexpected number of realizations")
        compare(side, trials[side], result)


if __name__ == "__main__":
    main()
