"""Compare delivery bounds with explicit sparse parcel allocations in HiGHS.

Use the five-second series cached by inundation/examples/street.py --save.
"""
import argparse
import io
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import linprog
from scipy.sparse import bmat, csr_matrix, diags, eye


def solve(x, y, lag, cap, step):
    n = len(x)
    # One variable per possible source/destination pair, including
    # delivery beyond the record. Extra variables hold inventory and radius.
    orig, dest = np.where((np.arange(n+1)[None, :] >= np.arange(n)[:, None])
                          & (np.arange(n+1)[None, :] <= np.arange(n)[:, None]+lag))
    m = len(orig)
    leave = csr_matrix((np.ones(m), (orig, np.arange(m))), shape=(n, m))
    enter = csr_matrix((np.ones(m), (dest, np.arange(m))), shape=(n+1, m))[:-1]
    z = csr_matrix((n, 1))
    stock = eye(n)-diags(np.ones(n-1), -1, shape=(n, n))
    equality = bmat([[leave, None, z], [enter, stock, z]], format="csr")
    width = csr_matrix(np.full((n, 1), -step))
    inequality = bmat([[enter, csr_matrix((n, n)), width],
                       [-enter, csr_matrix((n, n)), width]], format="csr")
    bounds = [(0, None)]*m+[(0, cap)]*n+[(0, None)]

    def optimize(c):
        sol = linprog(c, A_ub=inequality, b_ub=np.r_[y, -y], A_eq=equality,
                      b_eq=np.r_[x, x], bounds=bounds, method="highs",
                      options={"primal_feasibility_tolerance": 1.e-9,
                               "dual_feasibility_tolerance": 1.e-9})
        if not sol.success:
            raise RuntimeError(sol.message)
        return sol.x

    radius = optimize(np.r_[np.zeros(m+n), 1.])[-1]
    bounds[-1] = (radius, radius)
    cost = np.r_[np.zeros(m), np.ones(n), 0.]
    return radius, optimize(cost)[m:m+n], optimize(-cost)[m:m+n]


def run(cache, binary, spacing):
    jobs, buf = [], io.StringIO()
    for intensity in (30, 50, 80):
        data = np.loadtxt(cache / f"series-{intensity}-{spacing}-0.016-1.0.tsv")
        np.testing.assert_array_equal(data[:, 0], np.arange(5, 601, 5))
        x = 1000*data[:, 3:6].sum(axis=1)
        y = 5*data[:, 15]
        for lag, cap in ((12, 1000), (24, 1000), (48, 1000), (120, 1000), (120, 10), (120, 30)):
            jobs.append((intensity, lag, cap, x, y))
            print(len(x), lag, cap, file=buf)
            np.savetxt(buf, np.column_stack((x, y, np.full(len(x), 5.))), fmt="%.17g")
    text = subprocess.check_output([binary.resolve()], input=buf.getvalue(), text=True)
    out = np.loadtxt(io.StringIO(text))
    print("rain max_lag_s cap_L radius_Ls minimum_peak_L achieved_lag_s end_L_range first_bin end_bin cause")
    errors = []
    for (intensity, lag, cap, x, y), row in zip(jobs, out, strict=True):
        radius, peak, wait, low, high, i, j, cause = row[:8]
        early, late = row[8:].reshape(2, -1)
        expected, a, b = solve(x, y, lag, cap, 5.)
        residual = np.r_[expected-radius, np.cumsum(x-early)-a, np.cumsum(x-late)-b,
                         peak-a.max(), low-a[-1], high-b[-1]]
        errors.append(np.max(np.abs(residual)))
        np.testing.assert_allclose(residual, 0., atol=5.e-7)
        if np.any(early < 0) or np.any(late < 0) or not 0 <= wait <= lag:
            raise AssertionError("Invalid schedule")
        for deliveries in (early, late):
            if np.max(np.abs(deliveries-y)) > 5*radius+1.e-10:
                raise ArithmeticError("Measurement threshold exceeded")
        print(intensity, 5*lag, cap, round(radius, 7), round(peak, 4), int(5*wait),
              round(low, 4), round(high, 4), int(i), int(j),
              ["negative", "early", "late"][int(cause)])
    print("Maximum absolute discrepancy", max(errors))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path)
    parser.add_argument("exe", type=Path)
    parser.add_argument("--spacing", type=float, choices=(.1, .05), default=.1)
    args = parser.parse_args()
    run(args.cache, args.exe, args.spacing)
